# ÉVASION CONVOVERB — v0.9 PRE-COMMERCIAL QUALITY CONTROL

# ÉVASION CONVOVERB — contrôle précommercial v0.9
## Evidence v0.8
Source: commit 002d7393cbf0476649177661e6629a21140c731e; GitHub Actions run 46142890653, both jobs passed.
| Metric, 48 kHz / 128 samples / one second | macOS ARM64 | Windows x64 |
|---|---:|---:|
| Scalar uniform ms | 184.529 | 133.863 |
| Nonuniform SIMD ms | 30.510 (NEON) | 26.8427 (AVX2) |
| Worst callback before / after ms | 1.62392 / 1.9315 | 0.7175 / 1.3618 |
| Spectral bytes before / after | 3302400 / 3310752 | 3302400 / 3310752 |
| Max numerical delta | 3.12179e-06 | 3.12179e-06 |
Both platforms: 100 optimized core renders, 42 rate/buffer combinations, 60 seconds processed stress, MIDI Learn/state/automation smoke tests, 18 native screenshots generated. Worst callback increased, not a global DAW CPU measurement; full real-time headroom not certified.
## Visual review
Downloaded macOS artifact 15262123876; compared all 18 native captures (895, 1119, 2048 px widths) to six supplied original reference images. Layout recognizably similar but not pixel-identical. In captured initialization state the waveform was blank and status Preparing response; some control glyphs looked corrupted; routing displayed numeric value. v0.9 initializes waveform data before QA and editor display, replaces vulnerable icon glyphs with plain controls and restores named value conversions after parameter attachment. Windows capture review and new captures remain pending. No major design changes. No unconditional zero-overlap or exact fidelity claim.
## v0.9 gates
Retain source catalog, parameters and DSP; check UTF-8, new full-chain 100 preset render, 70 factory IR integrity at 48 kHz, prior tests, new 18 screenshots, AU validation, VST3 bundle/architecture, Release Center installer signing and verification.
Manual listening, real DAW VST3 scan, automation during offline IR edits, new screenshots, install/uninstall on customer systems, and final commercial acceptance remain pending. Windows installer unsigned Authenticode. No storefront publishing.

Manuals: [FR](docs/MANUEL-FR.md), [EN](docs/MANUAL-EN.md).
