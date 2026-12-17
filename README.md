# ace5pro-Denial

OnePlus Ace 5 Pro (hummer / PKR110 / SM8750) device support for
[Denial Mobile](https://github.com/denialwm/denial) and
[linux-perpetua](https://github.com/denialwm/linux-perpetua).

This repository holds the **device port**, not the Denial compositor and not
a full kernel fork. Denial needs only a working mainline Linux kernel for a
device; the compositor itself is hardware-independent.

## Layout

- `devices/hummer/device`, `devices/hummer/kernel.config` — Perpetua device entry (draft)
- `arch/arm64/boot/dts/qcom/sm8750-oneplus-hummer.dts` — DTS draft with fdt-handoff
- `record.md` — device record: identity, recovery, boot chain, captured data, feature matrix
- `.github/workflows/` — cross-build and validation pipeline

## Device facts

| field | value |
|---|---|
| codename | hummer |
| model | PKR110 |
| SoC | SM8750 (Snapdragon 8 Elite), sun/Pakala |
| bootloader | unlocked, GKI (Android 13+) |
| active slot | _a |
| reference kernel | LineageOS 24.0, 6.6.144, commit `01ee97578159` |

A redacted survey subset lives under `survey/`: partition checksums, the stock
kernel config, and sanitized boot/runtime logs. Partition images and raw,
identifying logs stay local; see `record.md` for their paths and hashes.

## Status

Gate 1 (import) passes in CI: `make Image dtbs modules`, `devices/check` and
`devices/handoff/test` all succeed (latest validation: run `49971959917`,
`✓ validate in 57m27s`). The built Image carries the hummer DTB, the built-in
tree boots with model `OnePlus Ace 5 Pro`, and the AA590 panel plus the hummer
UFF/touch modules compile. Gate 2 (on-device boot) is not started; see
`record.md` for the gate and feature status. The workflow below runs these
checks on every push.

## References

- [Denial](https://github.com/denialwm/denial)
- [linux-perpetua](https://github.com/denialwm/linux-perpetua) — port target (`perpetua/v7.3`)
- [add-device procedure](https://github.com/denialwm/linux-perpetua/blob/perpetua/v7.3/.claude/skills/add-device/SKILL.md)

Upstream OnePlus/LineageOS source used as the reference for this port (pinned
commits and per-feature source locations are in `record.md`):

- [GKI kernel](https://github.com/LineageOS/android_kernel_oneplus_sm8750) (`lineage-24.0`) — in-tree vendor drivers (e.g. `qcom-hv-haptics.c`)
- [device trees](https://github.com/LineageOS/android_kernel_oneplus_sm8750-devicetrees) — all hummer / 24811 board nodes with symbolic names
- [out-of-tree modules](https://github.com/LineageOS/android_kernel_oneplus_sm8750-modules) — fingerprint (`oplus,fp_spi`) and VOOC charging/gauge driver sources

