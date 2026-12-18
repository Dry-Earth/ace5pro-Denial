// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal ASoC driver for the SI-IN SIA91XX smart PA found on the
 * OnePlus Ace 5 Pro (hummer).  The register tables come from the vendor
 * odm/firmware/sipa.bin blob; no vendor board checks are imported.
 */

#include <linux/bits.h>
#include <linux/delay.h>
#include <linux/firmware.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>
#include <linux/slab.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>

#define SIA91XX_MAX_REG			0xff
#define SIA91XX_FW_HEADER		188
#define SIA91XX_SCENES			6
#define SIA91XX_CHIP_ID_REG		0x06

struct sia_list {
	u32 offset;
	u32 num;
	u32 node_size;
} __packed;

struct sia_val_range {
	u32 begin;
	u32 end;
} __packed;

struct sia_reg {
	u32 addr;
	u32 mask;
	u32 val;
} __packed;

struct sia_reg_common {
	u32 addr;
	u32 visible;
	u32 val[SIA91XX_SCENES];
} __packed;

struct sia_reg_proc {
	u32 addr;
	u32 mask;
	u32 action;
	u32 visible;
	u32 delay;
	u32 val[SIA91XX_SCENES];
} __packed;

struct sia_func0 {
	struct sia_val_range range;
	u32 bit_offset;
	struct sia_reg reg;
} __packed;

struct sia_sram {
	u32 cfg_addr;
	u32 data_addr;
	struct sia_list sram;
} __packed;

struct sia_chip_cfg {
	u32 chip_type;
	u32 reg_addr_width;
	u32 reg_val_width;
	u32 chip_id_addr;
	struct sia_list chip_id_ranges;
	u32 owi_mode[SIA91XX_SCENES];
	struct sia_reg chip_en;
	struct sia_list init;
	struct sia_list startup;
	struct sia_list shutdown;
	u32 crc_width;
	struct sia_list efuse;
	struct sia_list crc;
	struct sia_list default_set;
	struct sia_func0 pvdd_limit;
	struct sia_sram sram_ops;
	u32 en_dyn_ud_vdd;
	u32 en_dyn_ud_pvdd;
} __packed;

enum sia_reg_action {
	SIA_REG_READ,
	SIA_REG_WRITE,
	SIA_REG_CHECK,
	SIA_REG_PAD,
};

struct sia91xx {
	struct device *dev;
	struct regmap *regmap;
	const struct firmware *fw;
	const struct sia_chip_cfg *cfg;
	const struct sia_reg_common *init;
	unsigned int init_num;
	const struct sia_reg_proc *startup;
	unsigned int startup_num;
	const struct sia_reg_proc *shutdown;
	unsigned int shutdown_num;
	unsigned int channel;
	struct snd_soc_dai_driver *dai;
};

static const struct regmap_config sia91xx_regmap_config = {
	.name = "sia91xx",
	.reg_bits = 8,
	.val_bits = 16,
	.max_register = SIA91XX_MAX_REG,
};

static void sia91xx_release_fw(void *data)
{
	struct sia91xx *sia = data;

	release_firmware(sia->fw);
}

static bool sia91xx_list_valid(const struct sia91xx *sia,
			       const struct sia_list *list, size_t node_size)
{
	size_t data_size, offset;

	if (sia->fw->size <= SIA91XX_FW_HEADER || !node_size)
		return false;

	data_size = sia->fw->size - SIA91XX_FW_HEADER;
	offset = list->offset;
	if (offset > data_size)
		return false;

	return list->num <= (data_size - offset) / node_size;
}

static const struct sia_chip_cfg *sia91xx_select_cfg(struct sia91xx *sia,
						      const u8 *data)
{
	const struct sia_list *list;
	const struct sia_chip_cfg *cfg;
	unsigned int chip_id = 0;
	unsigned int i, j;

	list = (const struct sia_list *)(sia->fw->data + 24 + sia->channel * 12);
	if (!sia91xx_list_valid(sia, list, sizeof(*cfg)) ||
	    list->node_size != sizeof(*cfg))
		return NULL;

	/* The SIA9177 ID lives at 0x06 even though the firmware says 0. */
	if (regmap_read(sia->regmap, SIA91XX_CHIP_ID_REG, &chip_id))
		chip_id = 0;

	for (i = 0; i < list->num; i++) {
		cfg = (const struct sia_chip_cfg *)(data + list->offset +
						    i * list->node_size);
		if (!sia91xx_list_valid(sia, &cfg->chip_id_ranges,
					sizeof(struct sia_val_range)))
			continue;
		for (j = 0; j < cfg->chip_id_ranges.num; j++) {
			const struct sia_val_range *r =
				(const struct sia_val_range *)(data +
					cfg->chip_id_ranges.offset + j * 8);
			if (chip_id >= r->begin && chip_id <= r->end)
				return cfg;
		}
	}

	return (const struct sia_chip_cfg *)(data + list->offset);
}

static int sia91xx_load_firmware(struct sia91xx *sia)
{
	const char *name = "sipa.bin";
	const u8 *data;
	int ret;

	of_property_read_string(sia->dev->of_node, "firmware-name", &name);
	ret = request_firmware(&sia->fw, name, sia->dev);
	if (ret)
		return dev_err_probe(sia->dev, ret, "failed to load %s\n", name);

	ret = devm_add_action_or_reset(sia->dev, sia91xx_release_fw, sia);
	if (ret)
		return ret;

	if (sia->fw->size < SIA91XX_FW_HEADER + sizeof(struct sia_chip_cfg))
		return -EINVAL;

	data = sia->fw->data + SIA91XX_FW_HEADER;
	sia->cfg = sia91xx_select_cfg(sia, data);
	if (!sia->cfg)
		return -ENODEV;

	if (sia->cfg->init.node_size != sizeof(struct sia_reg_common) ||
	    sia->cfg->startup.node_size != sizeof(struct sia_reg_proc) ||
	    sia->cfg->shutdown.node_size != sizeof(struct sia_reg_proc))
		return -EINVAL;

	if (!sia91xx_list_valid(sia, &sia->cfg->init, sizeof(struct sia_reg_common)) ||
	    !sia91xx_list_valid(sia, &sia->cfg->startup, sizeof(struct sia_reg_proc)) ||
	    !sia91xx_list_valid(sia, &sia->cfg->shutdown, sizeof(struct sia_reg_proc)))
		return -EINVAL;

	sia->init = (const struct sia_reg_common *)(data + sia->cfg->init.offset);
	sia->init_num = sia->cfg->init.num;
	sia->startup = (const struct sia_reg_proc *)(data + sia->cfg->startup.offset);
	sia->startup_num = sia->cfg->startup.num;
	sia->shutdown = (const struct sia_reg_proc *)(data + sia->cfg->shutdown.offset);
	sia->shutdown_num = sia->cfg->shutdown.num;

	return 0;
}

static int sia91xx_apply_init(struct sia91xx *sia)
{
	unsigned int i;
	int ret;

	for (i = 0; i < sia->init_num; i++) {
		ret = regmap_write(sia->regmap, sia->init[i].addr,
				   sia->init[i].val[0]);
		if (ret)
			return ret;
	}

	return 0;
}

static int sia91xx_apply_proc(struct sia91xx *sia,
			      const struct sia_reg_proc *regs,
			      unsigned int num)
{
	unsigned int i, val, expected;
	int ret;

	for (i = 0; i < num; i++) {
		const struct sia_reg_proc *p = &regs[i];

		if (p->addr > SIA91XX_MAX_REG)
			return -EINVAL;

		switch (p->action) {
		case SIA_REG_READ:
			break;
		case SIA_REG_WRITE:
			if (p->mask != GENMASK(15, 0)) {
				ret = regmap_read(sia->regmap, p->addr, &val);
				if (ret)
					return ret;
				val = (val & ~p->mask) | (p->val[0] & p->mask);
			} else {
				val = p->val[0];
			}
			ret = regmap_write(sia->regmap, p->addr, val);
			if (ret)
				return ret;
			break;
		case SIA_REG_CHECK:
			ret = regmap_read(sia->regmap, p->addr, &val);
			if (ret)
				return ret;
			expected = p->val[0] & p->mask;
			if ((val & p->mask) != expected)
				return -EIO;
			break;
		case SIA_REG_PAD:
			break;
		default:
			return -EINVAL;
		}

		if (p->delay)
			usleep_range(p->delay, p->delay + 10);
	}

	return 0;
}

static int sia91xx_prepare(struct snd_pcm_substream *substream,
			   struct snd_soc_dai *dai)
{
	struct sia91xx *sia = snd_soc_component_get_drvdata(dai->component);

	return sia91xx_apply_proc(sia, sia->startup, sia->startup_num);
}

static void sia91xx_shutdown(struct snd_pcm_substream *substream,
			     struct snd_soc_dai *dai)
{
	struct sia91xx *sia = snd_soc_component_get_drvdata(dai->component);
	int ret;

	ret = sia91xx_apply_proc(sia, sia->shutdown, sia->shutdown_num);
	if (ret)
		dev_warn(sia->dev, "failed to apply shutdown table: %d\n", ret);
}

static const struct snd_soc_dai_ops sia91xx_dai_ops = {
	.prepare = sia91xx_prepare,
	.shutdown = sia91xx_shutdown,
};

static const struct snd_soc_dai_driver sia91xx_dai_template = {
	.name = "sia91xx-aif",
	.playback = {
		.stream_name = "Speaker Playback",
		.channels_min = 1,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_48000,
		.formats = SNDRV_PCM_FMTBIT_S16_LE | SNDRV_PCM_FMTBIT_S24_LE,
	},
	.ops = &sia91xx_dai_ops,
};

static int sia91xx_component_probe(struct snd_soc_component *component)
{
	snd_soc_component_set_drvdata(component, dev_get_drvdata(component->dev));
	return 0;
}

static const struct snd_soc_component_driver sia91xx_component = {
	.name = "sia91xx",
	.probe = sia91xx_component_probe,
};

static int sia91xx_i2c_probe(struct i2c_client *i2c)
{
	struct gpio_desc *reset;
	struct sia91xx *sia;
	int ret;

	if (!i2c_check_functionality(i2c->adapter, I2C_FUNC_I2C))
		return dev_err_probe(&i2c->dev, -ENXIO, "I2C not supported\n");

	sia = devm_kzalloc(&i2c->dev, sizeof(*sia), GFP_KERNEL);
	if (!sia)
		return -ENOMEM;

	sia->dev = &i2c->dev;
	of_property_read_u32(i2c->dev.of_node, "channel-index", &sia->channel);
	if (sia->channel > 3)
		return dev_err_probe(&i2c->dev, -EINVAL, "invalid channel-index\n");

	sia->regmap = devm_regmap_init_i2c(i2c, &sia91xx_regmap_config);
	if (IS_ERR(sia->regmap))
		return dev_err_probe(&i2c->dev, PTR_ERR(sia->regmap),
				     "failed to init regmap\n");

	reset = devm_gpiod_get_optional(&i2c->dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(reset))
		return dev_err_probe(&i2c->dev, PTR_ERR(reset), "reset GPIO\n");
	if (reset) {
		usleep_range(100, 200);
		gpiod_set_value_cansleep(reset, 0);
	}

	ret = sia91xx_load_firmware(sia);
	if (ret)
		return ret;

	ret = sia91xx_apply_init(sia);
	if (ret)
		return dev_err_probe(&i2c->dev, ret, "failed to apply init table\n");

	sia->dai = devm_kmemdup(&i2c->dev, &sia91xx_dai_template,
				sizeof(*sia->dai), GFP_KERNEL);
	if (!sia->dai)
		return -ENOMEM;

	sia->dai->name = devm_kasprintf(&i2c->dev, GFP_KERNEL,
					"sia91xx-aif-%u", sia->channel);
	if (!sia->dai->name)
		return -ENOMEM;

	i2c_set_clientdata(i2c, sia);

	return devm_snd_soc_register_component(&i2c->dev, &sia91xx_component,
					       sia->dai, 1);
}

static const struct of_device_id sia91xx_of_match[] = {
	{ .compatible = "si,sia91xx" },
	{ }
};
MODULE_DEVICE_TABLE(of, sia91xx_of_match);

static const struct i2c_device_id sia91xx_i2c_id[] = {
	{ .name = "sia91xx" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, sia91xx_i2c_id);

static struct i2c_driver sia91xx_i2c_driver = {
	.driver = {
		.name = "sia91xx",
		.of_match_table = sia91xx_of_match,
	},
	.probe = sia91xx_i2c_probe,
	.id_table = sia91xx_i2c_id,
};
module_i2c_driver(sia91xx_i2c_driver);

MODULE_DESCRIPTION("ASoC SI-IN SIA91XX smart PA driver");
MODULE_LICENSE("GPL v2");
MODULE_FIRMWARE("sipa.bin");
