# ÉVASION CONVOVERB — v0.1 DSP & MIDI CORE
Liberty Music Software — Beyond Space. Beyond Reality.

Portable C++17 DSP development foundation, not yet an installable AU/VST3 plugin.
Real four-path partitioned FFT convolution, independent parallel A/B engines, smoothed morph and wet/dry mix, fixed partition latency, MIDI CC learn with channel, range, inversion and snapshot recall.
IR arrays must already match sample rate. No GUI, IR loader, factory library, DAW wrapper or commercial installer yet. Safe live IR changes and host latency reporting remain to be implemented. Linear morph can cause phase cancellation.

## Build and test
```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
CI tests the DSP core on macOS ARM64 and Windows x64. Artifacts are test binaries and reports, not audio plugins.

## Visual contract
Six original reference screenshots (IR EDIT, TONE, DYNAMICS, DUAL ENGINE, preset browser, settings) remain in the original local archive; not uploaded in this commit. Reproduce them faithfully using live controls, graphite/cyan/violet color scheme, exact panel proportions, logo and typography. No overlap, clipping, corrupted characters or main control panel scrollbars. Add MIDI Learn via context menus; new functions in dedicated tabs/dialogs. Validate Retina and 13-inch displays. Preserve original English labels unless localized mode is selected.

## Roadmap
- v0.2: Native JUCE AU/VST3 wrapper, host parameters, tempo, MIDI input, automation and reference UI.
- v0.3: WAV/AIFF mono/stereo/true-stereo import, resampling, safe switching, custom IR library and editing.
- v0.4: Original or licensed IRs with provenance, exactly 100 unique factory presets plus separate Init (15 vocal; 10 each drums, guitar, piano/keys, orchestral/cinematic, rooms/studios, halls, plates/springs, ambient/experimental; 5 mixing/mastering).
- v0.5: Independent engine controls, routing, EQ and dynamics.
- v0.6: Freeze, shimmer, hybrid tail, modulation, external sidechain, gate and creative effects.
- v0.7: Real waveform, spectrum, correlation, meters and clearly labeled artistic spatial visualization.
- v0.8–v1.0: CPU optimization, tests across 44.1–192 kHz, reliable recall, offline rendering, DAW validation, macOS ARM64 AU/VST3 and Windows x64 VST3, commercial installers and Apple notarization via Liberty Release Center.

No feature is considered complete before actual implementation and validation.
