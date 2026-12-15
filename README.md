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

Draft. `devices/hummer/` and the DTS are generated from captured data but have
not passed `devices/check` or `devices/handoff/test` yet. The workflow below
runs those checks on every push.

## References

- [Denial](https://github.com/denialwm/denial)
- [linux-perpetua](https://github.com/denialwm/linux-perpetua)
- [add-device procedure](https://github.com/denialwm/linux-perpetua/blob/perpetua/v7.3/.claude/skills/add-device/SKILL.md)
- [LineageOS kernel for hummer](https://github.com/LineageOS/android_kernel_oneplus_sm8750)
