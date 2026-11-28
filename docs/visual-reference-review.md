# v0.7 visual reference review
Source: six user screenshots, 2048 x 1361, timestamp 2026-11-28 11:42:04 / 15 / 22 / 28 / 44 / 11:43:00. Inspected directly at development time. Original images are not committed to the public repository.

- Main pages: reference header 0–106, strip 106–142, left library approx x25–304, central architecture x322–1117, right knobs x1135–1464, lower tabs y680+, footer y949+, normalized to current 1492×991 canvas. Existing panels retained. Reference library has searchable rows, restored in native form with paging instead of a scrollbar.
- IR EDIT: same source graph and draggable trim handles; edited graph toggle added to show actual transformed coefficients. New normalization retained. 
- TONE: reference uses two rows; v0.7 retains expanded per-engine EQ controls from v0.5 plus separate editable graph. The exact reference grid is not restored because it has fewer controls than current DSP.
- DYNAMICS: original input-only detector superseded by external sidechain support and gate attack/hold; existing enlarged grid retained.
- DUAL ENGINE: original reference includes sync controls; expanded routing controls retained and sync remains in CREATIVE/MOTION. 
- Preset browser: reference title restored, categories/search/pagination and existing import/export/favorite features retained. Row placement and typography still differ.
- Settings: retained native reduced animation and lighter space toggles; explanatory text reflects native implementation rather than obsolete prototype limits.
- Architecture: artwork remains stylized procedural vector geometry, not a physical room simulation. Each ID uses family and variant, not 70 independently modeled buildings.
- Pending: native renders at 895×595, 1119×743 and Retina, pixel comparison, text clipping inspection, audible regression and CPU measurement. No assertion of zero overlap or exact fidelity until verified.
