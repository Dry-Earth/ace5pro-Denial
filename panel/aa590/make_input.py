#!/usr/bin/env python3
"""Build a self-contained DTS from the vendor AA590 panel DTSI for lmdpdg.

lmdpdg (linux-mdss-dsi-panel-driver-generator) reads a compiled DTB and
expects the panel node under an `mdp` node with compatible qcom,mdss_mdp.
The vendor file splits the panel across an initial &mdss_mdp block, several
C-preprocessor includes, and later &dsi_panel_... overlays. This script:

1. recursively expands #include "..." within the source tree,
2. extracts the first (&mdss_mdp) panel node with its four timing modes,
3. copies only the flat DCS backlight properties from the later overlays.

The remaining overlay properties are Vendor MDSS/OPLUS-specific, reference
undeclared phandles, or repeat timing nodes; they are not consumed by lmdpdg
and would make the flattened tree invalid.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

INCLUDE_RE = re.compile(r'^[ \t]*#include[ \t]+"([^"]+)"[ \t]*$', re.MULTILINE)


def expand_includes(text: str, base: Path, stack: tuple[Path, ...] = ()) -> str:
    def replace(match: re.Match[str]) -> str:
        path = (base / match.group(1)).resolve()
        if path in stack:
            raise RuntimeError(f"recursive #include: {path}")
        return expand_includes(path.read_text(), path.parent, stack + (path,))

    return INCLUDE_RE.sub(replace, text)


def block_after_marker(text: str, marker: str) -> str:
    start = text.index(marker)
    open_brace = text.index('{', start)
    depth = 0
    for i in range(open_brace, len(text)):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                return text[open_brace + 1:i]
    raise RuntimeError(f"unbalanced braces after {marker!r}")


def overlay_bodies(text: str, label: str) -> list[str]:
    out: list[str] = []
    for match in re.finditer(re.escape(label) + r'\s*\{', text):
        open_brace = match.end() - 1
        depth = 0
        for i in range(open_brace, len(text)):
            if text[i] == '{':
                depth += 1
            elif text[i] == '}':
                depth -= 1
                if depth == 0:
                    out.append(text[open_brace + 1:i])
                    break
    return out


src_path = Path(sys.argv[1]).resolve()
src = expand_includes(src_path.read_text(), src_path.parent)

panel_body = block_after_marker(src, '&mdss_mdp {')
overlays = '\n'.join(overlay_bodies(src, '&dsi_panel_AA590_P_3_A0020_dsc_cmd'))

# lmdpdg needs DCS backlight mode and the maximum brightness level to emit
# brightness helpers. These are defined only in the first overlay.
backlight_props = [
    'qcom,mdss-dsi-bl-pmic-control-type',
    'qcom,mdss-dsi-bl-min-level',
    'qcom,mdss-dsi-bl-max-level',
]
props: list[str] = []
for name in backlight_props:
    match = re.search(r'^[ \t]*' + re.escape(name) + r'[ \t]*=.*?;', overlays, re.MULTILINE)
    if match:
        props.append(match.group(0).strip())
    else:
        print(f"warning: overlay property not found: {name}", file=sys.stderr)

# Defensive cleanup: the initial panel block has no phandles today, but keep
# the input compilable if a later sync adds vendor power/GPIO references.
drop = [
    r'qcom,panel-supply-entries\s*=\s*<[^>]*>\s*;',
    r'qcom,platform-te-gpio\s*=\s*<[^>]*>\s*;',
    r'qcom,platform-reset-gpio\s*=\s*<[^>]*>\s*;',
    r'oplus,panel-gpio1\s*=\s*<[^>]*>\s*;',
    r'oplus,adfr-test-te-gpio\s*=\s*<[^>]*>\s*;',
]
for pattern in drop:
    panel_body = re.sub(pattern, '', panel_body)

props_block = ''.join(f'\t\t\t{prop}\n' for prop in props)

# DTS requires properties before child nodes. Insert the overlay properties
# before the panel's first subnode (qcom,mdss-dsi-display-timings), not after
# the whole panel body.
panel_open = panel_body.index('{')
subnode = re.search(r'^[ \t]*[A-Za-z0-9,._+@-]+[ \t]*\{', panel_body[panel_open + 1:], re.MULTILINE)
if subnode:
    insert_at = panel_open + 1 + subnode.start()
    panel_body = panel_body[:insert_at] + props_block + panel_body[insert_at:]
else:
    panel_body += '\n' + props_block

out = f'''/dts-v1/;

/ {{
\tmdp {{
\t\tcompatible = "qcom,mdss_mdp";
{panel_body}\t}};
}};
'''
Path(sys.argv[2]).write_text(out)
print(f'wrote {sys.argv[2]} ({len(out)} bytes, {len(props)} backlight props)')
