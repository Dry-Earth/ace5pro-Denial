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

### Source repositories (upstream reference material)

All OnePlus/LineageOS source needed for the port is public. Local clones are in
the workspace; commit hashes below pin what was actually inspected (2026-12-15).

| repo | URL | branch / pinned commit | local clone | holds |
|---|---|---|---|---|
| GKI kernel | `https://github.com/LineageOS/android_kernel_oneplus_sm8750` | `lineage-24.0` / `2d6daf0b052473a3967e57b2ac3de170656fefe9` (2026-12-13; merges `sm8750/lineage-22.2`) | `lineage-hummer-kernel/` | core + in-tree vendor drivers (haptics, etc.) |
| device trees | `https://github.com/LineageOS/android_kernel_oneplus_sm8750-devicetrees` / `d77b6851f0db0d2dcf8cae500489316353ee51d6` (2026-11-22) | `tools/lineage-dt/` | all hummer board nodes (with symbolic names) |
| out-of-tree modules | `https://github.com/LineageOS/android_kernel_oneplus_sm8750-modules` / `95464088e045bdbe2c81d2f8e27dcfc8698a0df1` (2026-11-22) | `hummer-kernel-modules/` | fingerprint, charging, display/panel, other GKI vendor `.ko` sources |
| target kernel | `https://github.com/denialwm/linux-perpetua` | `perpetua/v7.3` / `f5ece4d2cb837a652958237e3c547c28bac0ee2f` (2026-12-14; CI clones branch head) | `perpetua-kernel/` | mainline device port target |
| panel generator | `https://github.com/zhaodongh/linux-msm-dsi-panel-driver-generator` (tool `lmdpdg`) | local | `tools/lmdpdg/` | generates `drm_panel` driver from vendor panel DTSI |
| hummer device | `https://github.com/LineageOS/android_device_oneplus_hummer` | `lineage-24.0` / `f51764c810b88b88ff886861cae0caeb89daa7ab` (2026-12-09) | `device-hummer/` | proprietary firmware list, `extract-files.py`, board config |

Other device-API repos (`https://github.com/LineageOS/...`) are reachable but
not cloned: `android_device_oneplus_sm8750-common` (branches `lineage-22.2`
through `23.x`), `android_hardware_oplus` (up to `lineage-21`). They hold
vendor HALs/blobs, not kernel sources; pull them only if HAL work is needed.

Note on HTTPS: `git clone https://github.com/...` fails in this environment
with `schannel: failed to receive handshake`. Use SSH
(`git@github.com:LineageOS/...`) for local clones; CI runs on GitHub's network
and uses HTTPS successfully.

### Feature-port assessment (stock DTB + OnePlus source + Perpetua v7.3, no hardware)

Method: for each hardware block, (1) locate the node in the captured stock DTB
(`runtime/fdt-stock.dtb`, kept local), (2) find the named source node in
`android_kernel_oneplus_sm8750-devicetrees`, (3) find the driver in the kernel
or modules repo, (4) check `denialwm/linux-perpetua` `perpetua/v7.3` for an
equivalent mainline controller. No device was connected; on-device behavior
remains unverified. Source facts below are pinned to the commits above.

**Hummer board nodes in the device-tree repo** (all hummer / product 24811):

- `oplus/oplus_fp/oplus_fp_24811.dtsi` — fingerprint (`oplus,fp_spi`, L14B supply, gpio78 reset, pinctrl)
- `oplus/oplus_chg/oplus-chg-24811.dtsi`, `oplus-chg-24811-pps.dtsi` — VOOC charging/gauge
- `oplus/tp/hummer-oplus-tp-24811.dtsi` — synaptics-s3910 touch (already used for the ported touch node)
- `qcom/audio/oplus/hummer-24811-audio-sun-overlay.dts{,i}` — WCD939x sound card
- `qcom/camera/oplus/hummer-camera-overlay-T0.dts`, `hummer-camera-overlay-evb.dts`, `hummer_camera_overlay_common_{T0,evb}.dtsi` — cameras
- `qcom/display/oplus/hummer-24811-display-sun-overlay.dts{,i}` — display/AA590 panel
- `qcom/fingerprint/sun-fingerprint.dts{,i}` — fingerprint SoC wiring
- `oplus/sensor/hummer-sensor-24811.dtsi`, `oplus/oplus_nfc/hummer_nfc.dtsi`, `oplus/oplus_misc/oplus-misc-24811.dtsi`
- `qcom/wlan/oplus/hummer_sun-peach-cnss-v8-overlay.dts{,i}` — Wi-Fi
- `oplus/hummer-24811-sun-overlay.dts`, `oplus/hummer_overlay_common.dtsi` — board top-level

These DTS files are vendor-authored: they use `#ifdef OPLUS_FEATURE_*`, include
chains and `oplus,*` bindings. They cannot be imported verbatim into Perpetua;
they are the authoritative source for register values, supplies, GPIOs and
timings when writing upstream-binding nodes.

**Per block: stock node / vendor source / Perpetua support / port path**

| block | stock DTB node | vendor source (kernel / modules / dts) | Perpetua v7.3 | port path |
|---|---|---|---|---|
| display DPU | `qcom,mdss_mdp@ae00000` (SDE) | `qcom/display/oplus/hummer-24811-display-sun-overlay.dtsi` | `dpu_12_0_sm8750` catalog in `drm/msm/disp/dpu1` | mainline DPU present; enable board nodes — HW test needed |
| GPU | Adreno (SM8750) | `qcom/...` generic | `drm/msm` SM8750 GPU present | `&gpu { status="okay" }` added (zap shader firmware not set, driver falls back) — HW test needed |
| camera ISP | `qcom,q6isp`, `csid0..2 @ ad26/ad29/ad2c000`, `csid-lite0/1` | `qcom/camera/oplus/hummer-camera-overlay-*` | `qcom,sm8750-camss` in `media/platform/qcom/camss` (CSID + icc resources) | `&camss { status="okay" }` added; no sensor sub-nodes (stock `qcom,camera` nodes have no mainline compatible identified) — HW test needed |
| audio codec | `wcd939x` reset pinctrl, LPASS NOCs; speaker amp is **SIA91XX** (`si,sia91xx` on I2C, stock `sipa.bin`) | `qcom/audio/oplus/hummer-24811-audio-sun-overlay.dtsi` | `sound/soc/codecs/wcd939x.c`, `wcd939x-sdw.c`, `wcd939x-usbss.c` present; **no `si,sia91xx` driver in Perpetua** (erhai uses `awinic,aw88261` instead) | blocked for speaker: the stock amp has no mainline driver; a sound card cannot be completed without it (or a new SIA91XX driver). WCD939x codec alone could serve headset/mic but needs a DAI-link topology — HW test needed |
| fingerprint | `oplus,fp_spi` on `spi@a90000` (the `goodix-berlin@0` node is `status="disabled"`), reset gpio78, irq, L14B | DTS `oplus_fp_24811.dtsi`, `sun-fingerprint.dtsi`; driver in modules `oplus/secure/biometrics/fingerprints/bsp/uff/driver/` (`fp_driver.c` 1292 lines, `fp_platform.c`, `oplus_fp_common.c`, `fp_netlink.c`, `ree_spi/`) — `obj-m` module | no `oplus,fp_spi` driver; only `oneplus,aston-fingerprint` binding (different device) | new mainline driver needed; vendor driver is a GKI `.ko` depending on `mtk_disp_notify.h`, `oplus_fp_common.h`, TEE/binder-side TA — HW test needed |
| haptics | `qcom,hv-haptics@f000` on `qcom,pmih010x@7`, reg `f000/f100/f200`, irq `fifo-empty`, many `qcom,*` props + `oplus,livetap_support` | kernel `drivers/input/misc/qcom-hv-haptics.c` + `-debugfs.c`; vendor driver defines `HAP530_HV = 0x5 /* PMIH010X */` and uses only cfg/ptn bases (reg[0]/reg[1]) | `qcom-spmi-haptics.c` has `hap530_hv` and matches `qcom,pmih0108-haptics`; mainline `pmih0108-kaanapali.dtsi` uses reg `<0xf000>, <0xf100>`, irq `<0x7 0xf0 0x1>` — same block | **ported as DTS node**: `&pmih0108 { haptics@f000 }` with mainline compatible, cfg/ptn regs, `qcom,vmax-microvolt`/`qcom,lra-period-us` (stock 0x4ec/0x16fa rounded to schema multiples 1250000/5900), `CONFIG_INPUT_QCOM_SPMI_HAPTICS=y`. The stock 3rd reg and vendor props are unused — HW test needed |
| charging / fuel gauge | vendor PMIC charger/gauge nodes | DTS `oplus-chg-24811.dtsi`/`-pps.dtsi`; driver in modules `oplus/kernel/charger/v2/` (143 `.c`, 132 `.h`, 12 MB: `charger_ic/`, `gauge_ic/` incl. bq27541/bq27z561, `voocphy/`, `mms/`, `ufcs/`) — built as `.ko`, depends on `oplus_chg_ic` framework + `-DOPLUS_CHG_KO_BUILD` | no matching mainline charger/gauge for the vendor PMIC | new mainline driver work; vendor stack is a self-contained subsystem — HW test needed |

**Why the vendor drivers are not drop-in for Perpetua**

1. Out-of-tree GKI modules: fingerprint Makefile uses `obj-m +=
   oplus_bsp_uff_fp_driver.o`; charging uses `DEVICE_MODULES_PATH`, `-DOPLUS_CHG_KO_BUILD`
   and `$(srctree)` relative include paths (e.g. `../../../../../../kernel/touchpanel/...`).
   Perpetua's in-tree Kbuild would need these rewritten.
2. Vendor/private dependencies: fingerprint includes `mtk_disp_notify.h`,
   `oplus_fp_common.h` and needs a TEE/TA on the vendor side (the DTS node is
   only the REE endpoint); charging depends on the `oplus_chg_ic` HAL framework,
   UFCS and a dynamic-config subsystem — none exist in Perpetua.
3. Different mainline driver families: e.g. audio — OnePlus uses `si,sia91xx`
   speaker amps (no driver in Perpetua), while Perpetua boards use
   `awinic,aw88261`; fingerprint (`oplus,fp_spi`) and charging (`oplus_chg_v2`)
   have no mainline counterpart at all. Haptics was the exception: the stock
   `qcom,hv-haptics` block is HAP530/PMIHI0108, which the mainline
   `qcom-spmi-haptics.c` already drives, so it was ported as a DTS node only.

### Porting round 2 — what was actually added (2026-12-15)

Done and validated in CI (run `49553627825`, `✓ validate in 22m48s`):

- **GPU**: `&gpu { status = "okay" }`. No `firmware-name` for the zap shader
  (`gen80000_zap.mbn` is in vendor firmware); the Adreno driver falls back.
- **CAMSS**: `&camss { status = "okay" }`. Controller probes; no camera sensor
  sub-nodes yet (stock sensors are vendor `qcom,camera` nodes with no identified
  mainline `compatible`). Image/capture hardware remains unverified.
- **Haptics**: fully ported as a DTS node. The stock `qcom,hv-haptics@f000` is
  HAP530_HV; the vendor driver itself defines `HAP530_HV = 0x5 /* PMIH010X */`
  and uses only two register bases (cfg/ptn), so it matches the mainline
  `qcom-spmi-haptics.c` `hap530_hv` support. Added
  `&pmih0108 { haptics@f000 }` with compatible
  `qcom,pmih0108-haptics`/`qcom,spmi-haptics`, reg `<0xf000>, <0xf100>`, irq
  `<0x7 0xf0 0x1 IRQ_TYPE_EDGE_RISING>`, `qcom,vmax-microvolt=<1250000>` and
  `qcom,lra-period-us=<5900>` (stock 0x4ec mV / 0x16fa us rounded to the
  binding's 50000 uV / 5 us multiples), plus `CONFIG_INPUT_QCOM_SPMI_HAPTICS=y`.
  CI log confirms `CC drivers/input/misc/qcom-spmi-haptics.o` and a clean
  `devices/check`. The stock 3rd register and `qcom,*`/`oplus,*` tuning
  properties are dropped. Motor feel/ESD is still hardware-unverified.

Remainder of round 2 — investigated, **not** added, with exact blockers:

- **Audio**: hummer's speaker amps are SIA91XX (`si,sia91xx`, I2C, firmware
  `sipa.bin`); Perpetua has **no** `si,sia91xx` driver (other OnePlus boards use
  `awinic,aw88261`). WCD939x codec + SDW + USBSS drivers do exist. A sound card
  cannot be completed without the amp driver — a node referencing a missing
  codec would make the card fail to probe, so none was added. Path: port/write a
  mainline `si,sia91xx` amplifier driver, then mirror the WCD939x DAI-link
  topology from `sm8750-oneplus-erhai.dts`/`sm8750-mtp.dts`.
- **Fingerprint (round-2 finding, superseded by round 3)**: Perpetua's
  `drivers/misc/oplus-uff-fp.c` (`CONFIG_OPLUS_UFF_FP`) only matched
  `oneplus,aston-fingerprint` / `oneplus,infiniti-fingerprint` and required
  reset GPIO, interrupt GPIO and vdd-supply. Hummer's stock `oplus,fp_spi` has
  reset GPIO 78 and L14B `ldo-config` 3.008 V, **but no interrupt GPIO** —
  dmesg showed `touchpanel_event_register_notifier`. That blocker is addressed
  in round 3 below. The matching TA (`uff_face/jv/spi.b00..mdt`) is proprietary
  and stays in vendor firmware.
- **VOOC charging / fuel gauge**: no mainline counterpart; the vendor stack is
  a self-contained 12 MB subsystem (`oplus_chg_ic` HAL, UFCS, voocphy) built as
  GKI modules. Path: write a mainline charger/gauge driver against
  `Documentation/devicetree/bindings/power/supply/` using the stock
  `oplus-chg-24811.dtsi` values; large effort, hardware-unverifiable here.

Conclusion after round 2: DPU (already present), GPU and CAMSS controllers are
on; haptics is fully mainlined as a node. Audio, fingerprint and VOOC charging
were still blocked on missing mainline drivers (SIA91XX amp, fingerprint
IRQ/TA, oplus_chg stack) and needed driver-development work. All hardware
remains unvalidated on-device: Gate 2 (flashing) is paused and no on-device
verification is possible under the current authorization.

### Porting round 3 — fingerprint via touch FOD events (2026-12-16)

The round-2 fingerprint blocker was the absent AP-facing sensor IRQ. The vendor
fingerprint driver got its presentation events from the touch panel instead, so
the port adds a small in-kernel bridge rather than importing that vendor stack:

- `fingerprint/hummer-uff-touch.patch` adds `include/linux/uff_fp_notify.h`
  (atomic notifier + `struct uff_fp_touch_event`) and patches two Perpetua
  drivers. `drivers/misc/oplus-uff-fp.c` gains a `oneplus,hummer-fingerprint`
  match: no `interrupt-gpios`, reset from TLMM 78, `vdd` fixed to the stock
  3.008 V / 150 mA, and a notifier keyed by the `touchscreen` phandle.
  `UFF_FP_IOC_RD_IRQ_VALUE` reports the touch state when there is no IRQ; the
  existing `/dev/fingerprint_dev` read/poll sequence ABI is unchanged.
- `drivers/input/touchscreen/synaptics_tcm_spi.c` forwards only firmware FOD
  down/up (`0x80`/`0x81`, and the no-FOD-up lift path) to that notifier. Wake
  keys and ordinary MT contacts are not treated as fingerprint captures.
- `fingerprint/oneplus,hummer-fingerprint.yaml` is the new binding. The DTS
  node supplies L14B via a new fixed 3.008 V regulator and points
  `touchscreen = <&ts>` at the Synaptics node. `CONFIG_OPLUS_UFF_FP=m` enables
  the platform driver; the workflow installs the binding and applies the patch
  before `devices/config`.

This is a kernel-side control path only. The proprietary TA
(`uff_face`/`uff_jv`/`uff_spi` firmware) is still required for biometric
capture, and no fingerprint functionality has been validated on hardware.

CI run `49703979043` (`✓ validate in 18m21s`) was green for `make Image dtbs`,
`devices/check` and the handoff test. Its log showed no `oplus-uff-fp.o` or
`synaptics_tcm_spi.o` compile line: both are tristate `=m`, and that target
does not build modules. The workflow was therefore extended to `make ... Image
dtbs modules`. Follow-up run `49971959917` (`✓ validate in 57m27s`) is green
and its log confirms `CC [M] drivers/misc/oplus-uff-fp.o`,
`CC [M] drivers/input/touchscreen/synaptics_tcm_spi.o` and both `.ko` links,
plus a clean `devices/check` and handoff test.

Comparison with `https://github.com/renhiyama/pagani-linux` (Linux 7.1 fork for
OnePlus 13s/13T `pagani`, also SM8750; only three commits):

- It adds an AA594-P-7-A0020 DSC command-mode panel, DSI/DPU DSC 1.2 fixes, a
  large Synaptics TCM-HBP driver stack, ath12k WCN7880 WiFi and a volume-key
  fix. It contains **no** SIA91XX audio, fingerprint, or VOOC/charger driver,
  so it does not unblock hummer's remaining three blockers.
- Perpetua v7.3 already has the equivalent DSC 1.2 4:4:4 RC setup and
  `first_line_bpg_offset` handling in `drivers/gpu/drm/msm/dsi/dsi_host.c`, so
  the pagani display-core patch is not needed here. Its panel and touch are
  different hardware/bringups (AA594 vs AA590; TCM-HBP vs our compact TCM-SPI
  driver), so copying those stacks would add vendor-style code without a
  concrete gain.
- One directly useful detail: the pagani driver starts at the stock brightness
  instead of the panel ceiling. The AA590 stock DTSI sets
  `oplus,dsi-brightness-default-level = <1638>` and `max = 4094`; the generated
  AA590 driver previously used 4094 for both. It now starts at 1638, matching
  the vendor configuration while keeping the hardware ceiling as max.
- Re-checked the SIA91XX audio blocker from source. The vendor `sipa_i2c_probe`
  needs a separate `si,sipa-dev` platform node, reads the SIA9177 ID at register
  `0x06`, and gets its actual register init tables from `sipa.bin`
  (`SIPA_PARAM_FW` / per-channel `SIPA_CHIP_CFG`). That firmware is proprietary
  and only listed in `survey/vendor/firmware-manifest.txt`; a codec without it
  could probe but would be silent. No speculative amp driver or sound card was
  added.

AA590 driver TODOs (`msleep(28)`, DCS `get_brightness`, `slice_per_pkt = 2`,
`hdisplay` from selected mode) are generator artifacts shared with other
mainline panel drivers (`panel-novatek-nt37705.c`, `panel-raydium-rm692e5.c`,
`panel-raydium-rm692h5.c`, etc.); this kernel's `drm_dsc_config` has no
`slice_per_pkt` field at all. They are left unchanged pending on-device
validation — changing them speculatively would only risk the passing build.

### Firmware and vendor resources (extracted 2026-12-15)

The mainline drivers that talk to hardware need firmware blobs that are **not**
in any kernel source tree — they ship in the device's vendor/odm partitions.
The authoritative list was extracted from `device-hummer`:

- `proprietary-firmware.txt` — 29 partition images (`abl`, `aop`, `bluetooth`,
  `dsp`, `modem`, `qupfw`, `tz`, `xbl`, ...), all A/B, from ColorOS
  `PKR110_16.0.10.500(CN01)`. These are raw partitions, not `/firmware/*.mbn` files.
- `proprietary-files.txt` — 1545 vendor files total; the firmware-relevant ones
  (full list committed as `survey/vendor/firmware-manifest.txt`):
  - fingerprint TA: `odm/firmware/uff_face.b00..b08 + .mdt`, `uff_jv.*`, `uff_spi.*` (30 files — the missing TEE/TA side of `oplus,fp_spi`)
  - touch (s3910): `odm/firmware/tp/24811/FW_S3910_BOE*.img`, `LIMIT_*.img`, `sys_*_config.xml`, `*.tflite` (19 files)
  - camera: `vendor/firmware/CAMERA_ICP{,_1}*.b00..b20/.mbn/.mdt/.elf`, `evass.*`, `vpu35_4v.mbn`
  - audio: `odm/firmware/sipa.bin`, `odm/etc/oprec_audrec_params/*.bin`
  - GPU: `vendor/firmware/gen80000_{aqe.fw,gmu.bin,sqe.fw,zap.mbn}`
  - NFC: `sn220u.bin` (mapped to `vendor/firmware/sn220u.bin`)
  - charging config: `odm/firmware/fastchg/24811/*`, `bms_heating_config.txt`, etc.

All firmware blobs are proprietary binaries and are intentionally **not**
committed; only the manifest (names + source paths) is. They must be pulled
from a real device/vendor image (via `extract-files.py` or from a vendor dump)
if a given function is to work under a mainline kernel.

**Local full-partition backup**: `D:/一加/408字库备份/Rannki/` — ColorOS 408
full stock dump, `md5.txt` present, ~18 GB, 100+ partitions including
`super.img` (14,077,349,888 bytes), `modem_a` (367 MB), `dsp_a` (67 MB),
`bluetooth_a` (12 MB), `vendor_boot`, `tz`, `xbl`, etc. This is the offline
source for the partition-image firmware above. `super.img` is a raw Android
dynamic-partition image: LP metadata at `0x3000` (geometry magic `gDla` at
`0x1000`, v10.2), 18 logical partitions (`system_a`, `vendor_a`, `product_a`,
`system_ext_a`, `vendor_dlkm_a`, `my_*`...). A parser was started
(`tools/parse-super.js`: partition table at metadata+`0x108`, 18 entries × 52 B,
extent table at +`0x3a8`, 30 entries × 24 B; `start_sector >> 32` × 512 gives
physical byte offset) but was not completed — no `simg2img`/`lpunpack` and no
C++ compiler available locally, WSL is blocked by policy, and no npm package
exists. Filesystem type of the logical partitions was not confirmed (ext4
magic checks were inconclusive; newer OnePlus may use EROFS). To finish
extracting individual firmware binaries from `super.img`, obtain `lpunpack`/
`erofs-utils` in an environment with a compiler, or run extraction on-device.
This does not block anything today: the firmware *manifest* above already
tells us which blobs each function needs.

Note: dt-schema findings from the shared SM8750 dtsi are recorded verbatim in
`devices/hummer/dt-schema.known` (generated by `devices/check --record-dt-schema`).
