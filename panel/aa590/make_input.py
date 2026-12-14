#!/usr/bin/env python3
"""Build a self-contained DTS from the vendor AA590 panel DTSI for lmdpdg.

lmdpdg (linux-mdss-dsi-panel-driver-generator) reads a compiled DTB and
expects the panel node under an `mdp` node with compatible qcom,mdss_mdp.
The vendor file uses overlays (&mdss_mdp, &soc, &dsi_panel_...). We flatten
those into one / { mdp { panel {...}; }; }; and drop properties that only
point at other nodes (supplies/GPIOs), which lmdpdg does not consume.
"""
import re
import sys
from pathlib import Path

src = Path(sys.argv[1]).read_text()

# The panel definition itself is the body of the first &mdss_mdp { ... }; block.
start = src.index('&mdss_mdp {')
open_brace = src.index('{', start)
# Find the matching close of &mdss_mdp by brace counting.
depth = 0
end = None
for i in range(open_brace, len(src)):
    if src[i] == '{':
        depth += 1
    elif src[i] == '}':
        depth -= 1
        if depth == 0:
            end = i
            break
assert end, 'cannot find end of &mdss_mdp block'
panel_body = src[open_brace + 1:end]  # includes the label + qcom,mdss_dsi_panel node

# Collect the three &dsi_panel_... overlay bodies and merge their properties
# into the panel node (lmdpdg wants one node with all properties).
def overlay_bodies(text):
    out = []
    for m in re.finditer(r'&dsi_panel_AA590_P_3_A0020_dsc_cmd\s*\{', text):
        b = m.end() - 1
        d = 0
        e = None
        for i in range(b, len(text)):
            if text[i] == '{':
                d += 1
            elif text[i] == '}':
                d -= 1
                if d == 0:
                    e = i
                    break
        if e:
            out.append(text[b + 1:e])
    return out

extra = '\n'.join(overlay_bodies(src))

# Properties that reference other nodes/phandles: lmdpdg ignores them and
# dtc would fail without those labels. Strip them (with their values).
drop = [
    r'qcom,panel-supply-entries\s*=\s*<[^>]*>\s*;',
    r'qcom,platform-te-gpio\s*=\s*<[^>]*>\s*;',
    r'qcom,platform-reset-gpio\s*=\s*<[^>]*>\s*;',
    r'oplus,panel-gpio1\s*=\s*<[^>]*>\s*;',
    r'oplus,adfr-test-te-gpio\s*=\s*<[^>]*>\s*;',
]
for pat in drop:
    panel_body = re.sub(pat, '', panel_body)
    extra = re.sub(pat, '', extra)

# Copy the include files next to the output CWD so dtc resolves them.
out = f'''/dts-v1/;

/ {{
\tmdp {{
\t\tcompatible = "qcom,mdss_mdp";
{panel_body}
{extra}
\t}};
}};
'''
Path(sys.argv[2]).write_text(out)
print(f'wrote {sys.argv[2]} ({len(out)} bytes)')
