# ÉVASION CONVOVERB — v0.3 PROFESSIONAL IR LOADER
Liberty Music Software — Beyond Space. Beyond Reality.

v0.2 macOS ARM64 and Windows x64 build workflow passed (run 46137556158). v0.3 requires native CI validation.

New: WAV/AIFF import and drop on the surface; user IR browser (session/project file references), per-engine SIZE and DECAY, start/end, early/late balance, reverse, normalize, fades, source peak display and draggable markers. Four-channel order LL, LR, RL, RR (input->output); stereo uses diagonal paths; mono is applied to both diagonal paths. Windowed-sinc resampling. 45 host parameters including existing MIDI Learn. Source file paths and library saved in host state. Missing files reported and can be relinked via import. On restore before prepare, missing files fall back to procedural IR; during playback errors retain previous engine.
Background worker prepares transformed FFT kernels; audio thread adopts via atomic pointer exchange, 128 sample warm-up, 50 ms linear crossfade and deferred destruction. No IR decoding or kernel allocation in processBlock. Async IR edit automation is block/poll/coalesced, not sample-accurate; offline render determinism under automated IR transforms is not qualified. Crossfade does not preserve the entire old tail and CPU headroom during transitions remains unmeasured. Initial preparation is synchronous.
Limits: source <= 8 seconds, edited IR <= 4 seconds, source 8–384 kHz, host up to 192 kHz. Long dense IR real-time performance is not qualified. Linked assets are not embedded; A/B comparison and saved session preset remain parameter-only. No full IR catalog metadata, batch import, export, search or favorites yet.
UI maintains existing structure and activates the reference's six knobs and IR EDIT layout. User browser is a popup in the space panel, not a verified pixel-identical match. Original screenshots and native screenshot comparison remain outstanding. Full EQ and 100 factory presets pending.
CI builds unsigned AU/VST3 macOS ARM64 and VST3 Windows x64, runs DSP core tests including IR transforms and uploads bundles when successful.

CPU optimization: exact-zero IR partitions and inactive true-stereo paths skip spectral multiply/accumulate and kernel FFT work; measured CPU savings and regression listening tests still pending. The reference default 10% fade-out is now applied, unlike v0.2.
