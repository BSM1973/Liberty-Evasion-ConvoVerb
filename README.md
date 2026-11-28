# ÉVASION CONVOVERB — v0.2 NATIVE INTERFACE
Liberty Music Software — Beyond Space. Beyond Reality.

Native JUCE AU/VST3 development preview. v0.1 core tests passed on macOS and Windows. v0.2 native builds require CI validation.

Implemented in source: two independent fixed original procedural four-path FFT IRs (Modern Room, Glass Hall), parallel morph, independent pre-delay/damping/width/gain/pan/mute, global wet/dry mix, bypass, input/output gain, wet solo, high-pass, input-driven ducking and gate, 27 DAW parameters, right-click MIDI CC Learn and removal, host state including mappings, session preset snapshot, A/B parameter comparison, source waveform and output meters. Host latency is 128 samples. MIDI routing is host-dependent; CC changes currently applied at block start. Live state restore and DAW host compatibility require validation.

UI follows original six references structurally, with four bottom tabs, space panel, waveform, rotary controls, preset and settings overlays. It is not pixel-identical yet. Unsupported controls are explicitly marked pending; original screenshots have not been committed. No claims of measured acoustic spaces, full preset library or full visual fidelity.

Not implemented: custom IR import and transformations (size, decay, trim, reverse, fades), 12+ spaces, 100 factory presets, full EQ, advanced routing, external sidechain, freeze/shimmer, tempo sync, full MIDI mapping range editor/import/export, commercial signing. Native binaries are unsigned development builds, not commercial installers.

Build: cmake -S . -B build; cmake --build build --config Release; ctest --test-dir build -C Release --output-on-failure
Use -DEVASION_BUILD_PLUGIN=OFF for standalone core tests without JUCE.
Roadmap: v0.3 IR loader/editor; v0.4 factory library and 100 presets; v0.5 routing/EQ/dynamics; v0.6 creative effects; v0.7 visual perfection; v0.8 performance; v0.9 quality control; v1.0 commercial release via Liberty Release Center.
