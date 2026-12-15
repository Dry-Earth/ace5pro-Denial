# Device record: hummer (OnePlus Ace 5 Pro)

Companion record for adding `hummer` to linux-perpetua. Per add-device SKILL,
this record is kept in the device workspace, not in the kernel tree. It holds
identifiers, addresses and backups.

## Step 0 - survey (read-only)

### Identity

| field | value |
|---|---|
| codename | hummer |
| product | OnePlus Ace 5 Pro |
| model | PKR110 |
| SoC | Qualcomm SM8750 (Snapdragon 8 Elite), codename sun / Pakala |
| upstream dtsi | sm8750.dtsi |
| SoC vendor | qcom |
| serial | REDACTED |

### Recovery

| field | value |
|---|---|
| bootloader | unlocked, fastboot available |
| root | KernelSU (`u:r:ksu:s0`) |
| active slot | `_a` |
| slot policy | keep the non-active slot stock; never change active slot |
| stock firmware backup | `D:/一加/408字库备份/Rannki/` (ColorOS 408, full partitions, md5.txt) |
| current firmware | LineageOS 24.0 nightly 2026-12-11, `CP2A.260605.016`, Android 16 |
| current kernel | 6.6.144-4k-g01ee97578159 (custom boot: `boot-20261211-sukisu-susfs.img`) |
| reference boot | official `boot.img`, sha256 `fca8ce8b1c5ef865c1d8850e2852b02fb793eb07de82aeb5178da58b3d37939e` |

Before any write: state partition, image, slot, why, and how to recover.
Write one partition at a time. Never touch vbmeta, dtbo, vendor_boot,
bootloader or firmware partitions after the port kernel is in place.

### Boot chain

Described from the stock images and the device backup:

| partition | carries | source |
|---|---|---|
| boot | kernel (uncompressed, header v4, page 4096) | official LineageOS 24.0 |
| init_boot | ramdisk | official LineageOS 24.0 |
| vendor_boot | vendor ramdisk + board data | official LineageOS 24.0 |
| dtbo | DTB overlays, bootloader picks `dtbo_idx=0` | official LineageOS 24.0 |
| vbmeta | AVB, orange state on this device | device (modified by unlock) |

Adapter: `devices/boot/android-gki` (Android 13+ GKI layout).

Hashes verified against the LineageOS build API (`20261211` nightly):

| partition | device hash prefix | official hash prefix | match |
|---|---|---|---|
| dtbo_a | 5e24a318 | 5e24a318 | yes |
| init_boot_a | e9b94002 | e9b94002 | yes |
| vendor_boot_a | 381716f0 | 381716f0 | yes |
| boot_a | 7212fb93 | fca8ce8b | no (custom build) |
| vbmeta_a | dff8ba24 | e45df301 | no (unlocked) |

Full backup: `hummer-survey/partitions/` with `SHA256SUMS`, verified OK.

### Bootloader tree

Captured from a running LineageOS boot with root. The local, unredacted survey
stays outside this repository. The small, useful subset committed here is:

- `survey/partitions/SHA256SUMS` — hashes of the 10 local partition images (no image data)
- `survey/reference/stock.config` — reference kernel configuration (7073 lines)
- `survey/runtime/uname.txt` — release string
- `survey/runtime/iomem.txt` — reserved-memory and device ranges
- `survey/runtime/lsmod.txt` — stock module list
- `survey/runtime/cmdline.sanitized.txt` — boot args with serial, chip ID, panel ID/SN and AVB key hash redacted
- `survey/runtime/bootconfig.sanitized.txt` — bootconfig with serial and chip ID redacted
- `survey/runtime/dmesg.sanitized.txt` — boot log with serial, chip ID, panel ID/SN, AVB key hash, Wi-Fi MACs and AP identifiers redacted

The raw `fdt-stock.dtb`, `cmdline.txt`, `bootconfig.txt`, `dmesg.txt` and all
partition images are intentionally not committed. `fixtures/hummer-stock.dtb`
is the redacted DTB fixture used by the handoff test.

Root node:

- model: `Qualcomm Technologies, Inc. Sun MTP,hummer`
- compatible: `qcom,sun-mtp`, `qcom,sun`, `qcom,sunp-mtp`, `qcom,sunp`
- boot words: `oplusboot.prjname=24811`, `dtb_idx=2`, `dtbo_idx=0`
- panel: `qcom,mdss_dsi_panel_AA590_P_3_A0020_dsc_cmd`
- touch: `synaptics-s3910`
- kernel physical range: `a8010000-a9e2ffff` .. `aa260000-aa77ffff`

Validity: dmesg shows the kernel parsing bootloader-populated reserved-memory
nodes (demura, q6_mpss_dtb, cma), so this is the bootloader's tree, not an
appended/built-in tree from the LineageOS kernel.

### Reference kernel

| field | value |
|---|---|
| repository | `LineageOS/android_kernel_oneplus_sm8750` |
| branch | `lineage-24.0` |
| pinned commit | `01ee97578159bc9cb2a60f559d20510ce33add6a` (2026-11-07) |
| Makefile | VERSION=6 PATCHLEVEL=6 SUBLEVEL=144 |
| release string | 6.6.144-4k-g01ee97578159 |
| compiler | Android Clang 22.0.2, r596125 |
| config | `hummer-survey/reference/stock.config` (7073 lines) |

Related repos from the LineageOS device API:
`android_kernel_oneplus_sm8750-devicetrees`,
`android_kernel_oneplus_sm8750-modules`,
`android_device_oneplus_hummer`,
`android_device_oneplus_sm8750-common`,
`android_hardware_oplus`.

### Feature matrix (reference kernel, observed)

| feature | status | note |
|---|---|---|
| display | works | AA590 165 Hz DSC cmd panel |
| touch | works | synaptics-s3910 |
| storage | works | UFS |
| USB | untested in survey | |
| Wi-Fi | unknown | describe Wi-Fi/BT addresses from bootloader tree if needed |
| Bluetooth | unknown | |
| audio | unknown | WCD939x expected |
| charging | works | device charged while running LineageOS |
| battery | works | |
| sensors | unknown | |
| suspend | unknown | |
| modem | works | LineageOS phone |
| camera | unknown | |
| fingerprint | works | under-display, KernelSU build |
| haptics | works | |

### Gates

- Gate 1 (import): **PASS** in CI. Initial pass: run 49215278077. Latest
  validation after history rewrite and survey redaction: run 49501293322
  (`make Image dtbs`, `devices/check`, `devices/handoff/test` all green).
  - `devices/config` builds; `make Image dtbs` succeeds.
  - `devices/check` passes all checks (identity differs from every other
    device, Image carries the DTB, no board checks / textual includes /
    hardware-enabling module parameters).
  - `devices/handoff/test` prints `ready: the kernel boots its built-in tree`,
    model `OnePlus Ace 5 Pro`, bootargs from the built-in tree, 15 memory
    ranges, 47 reservations, initrd `0xb6ce0000-0xb7ffe8a4`.
  - CI: https://github.com/Dry-Earth/ace5pro-Denial/actions
- Gate 2 (boot as is): not started - requires flashing the built Image to the
  device and reaching userspace with the handoff marker present.
- Gate 3 (fix): in progress.
  - **touch (synaptics-s3910): PORTED** (commit 90d0ec4). Node in
    `sm8750-oneplus-hummer.dts` uses the mainline `syna,s3910` binding;
    driver `synaptics_tcm_spi.c` and `syna,s3910.yaml` already exist in
    Perpetua, enabled with `CONFIG_TOUCHSCREEN_SYNAPTICS_TCM_SPI=m`.
    Parameters from stock `oplus/tp/hummer-oplus-tp-24811.dtsi`: SPI4 on
    `&qupv3_1`, IRQ TLMM 162 (falling edge), reset TLMM 161 (active low),
    avdd=L16B 2.8 V, vdd=L4B 1.8 V. `panel = <&aa590_panel>` links it to
    the AA590 drm_panel for gesture-sleep entry/exit. CI validation passed
    in run `49226581905`; the panel link is revalidated with the display
    rail build below.
  - **display (AA590 DSC): DRIVER PORTED (static), hardware untested.** The
    vendor `qcom,mdss_dsi_panel_AA590_P_3_A0020_dsc_cmd` node cannot be
    imported, so a mainline `drm_panel` driver was generated from the
    LineageOS DTSI with `linux-mdss-dsi-panel-driver-generator --dumb-dcs`
    and installed as `panel-oneplus-hummer-aa590.c`, compatible
    `oneplus,hummer-boe-aa590`. The generated tree covers 1264x2780@120,
    4 lanes, command mode, DSC 1.2 (slice 632x20, 10 bpc, 8 bpp),
    DCS backlight 0..4094 and the full vendor on/off sequences.
    `panel/aa590/make_input.py` recursively expands the vendor `#include`s
    and carries over only the DCS backlight properties from the overlays.
    Generator runs: `49225593007` (default) and `49225819342` (`--dumb-dcs`),
    both successful; artifact `aa590-panel-driver-draft`. The dumb-DCS
    variant was chosen because it keeps vendor registers as raw bytes
    instead of misreading them as `MIPI_DCS_READ_*` commands.
    Power is wired from the captured stock tree: panel vddio = L4B 1.8 V,
    vci = L13B 3.0 V, enable = PM8550VE-F GPIO 7; DSI vdda = L3G 1.2 V,
    DSI PHY = L3I 0.88 V. The driver now enables vddio, enable, vci in the
    stock order and reverses it on power-off. The panel driver is built in
    (`CONFIG_DRM_PANEL_ONEPLUS_HUMMER_AA590=y`), so CI actually compiles it.
    CI build validation: **PASS** in run `49238670170` — `CC
    panel-oneplus-hummer-aa590.o`, `make Image dtbs`, `devices/check`
    (dt-schema clean beyond the known findings), and the handoff test all
    passed; the built Image carries the new DTB.
    Remaining: on-device panel bring-up and brightness/ESD checks. No
    flashing has been authorized.

### Feature-port assessment (survey + Perpetua v7.3 source, no hardware)

Method: inspect the captured stock DTB (`runtime/fdt-stock.dtb`, kept local)
for each hardware block, then check `denialwm/linux-perpetua` `perpetua/v7.3`
for a mainline controller driver. Done without a device; on-device behavior
is still unverified. Verified against Perpetua HEAD `f5ece4d2` (2026-12-14).

| block | stock DTB node | Perpetua v7.3 support | port path | hardware test? |
|---|---|---|---|---|
| display DPU | `qcom,mdss_mdp@ae00000` (SDE, vendor) | `dpu_12_0_sm8750` catalog in `drm/msm/disp/dpu1` | mainline DPU already present; enable `&mdss`/`&dpu` in the hummer DTS | yes |
| GPU | Adreno (SM8750) | `drm/msm` SM8750 GPU support present | enable GPU node | yes |
| camera ISP | `qcom,q6isp`/`csid0..2` at `ad26000..` | `qcom,sm8750-camss` in `media/platform/qcom/camss` (CSID + icc resources) | mainline CAMSS present; needs sensor/CSID endpoints from stock | yes |
| audio codec | `wcd939x` reset pinctrl, LPASS NOCs | `sound/soc/codecs/wcd939x.c` + `wcd939x-sdw.c`, USB SS mux present | mainline codec present; needs sound card + codec nodes | yes |
| fingerprint | `oplus,fp_spi` on `spi@a90000` (goodix-berlin node is `status="disabled"`), reset gpio78 | no `oplus,fp_spi` driver; only `oneplus,aston-fingerprint` binding (different device) | needs a new mainline fingerprint driver | yes |
| haptics | `qcom,hv-haptics@f000` on `qcom,pmih010x@7` (3 reg: f000/f100/f200, irq, many `qcom,*` props) | `qcom-spmi-haptics` matches only `qcom,spmi-haptics` / `qcom,pm8550b-haptics` / `qcom,pmih0108-haptics`, 2 reg (cfg/ptn) | vendor PMIHI010x HV block not covered; needs driver work | yes |
| charging / fuel gauge | vendor PMIC battery/charger nodes | no matching mainline charger/gauge driver for the vendor PMIC | needs new driver work | yes |

Conclusion: none of these blocks can be switched on by adding a DTS node
alone and calling it ported. The SoC-level controllers (DPU, GPU, CAMSS,
WCD939x codec) are already mainlined in Perpetua and only need correctly
described board-level nodes plus on-device validation. The vendor-only blocks
(fingerprint, PMIHI010x haptics, VOOC charging/fuel gauge) have no matching
mainline driver and would need driver development, which cannot be validated
without flashing. Gate 2 stays paused, so all of the above remain unstarted
rather than silently marked as done.

AA590 driver TODOs (`msleep(28)`, DCS `get_brightness`, `slice_per_pkt = 2`,
`hdisplay` from selected mode) are generator artifacts shared with other
mainline panel drivers (`panel-novatek-nt37705.c`, `panel-raydium-rm692e5.c`,
`panel-raydium-rm692h5.c`, etc.); this kernel's `drm_dsc_config` has no
`slice_per_pkt` field at all. They are left unchanged pending on-device
validation — changing them speculatively would only risk the passing build.

Note: dt-schema findings from the shared SM8750 dtsi are recorded verbatim in
`devices/hummer/dt-schema.known` (generated by `devices/check --record-dt-schema`).
