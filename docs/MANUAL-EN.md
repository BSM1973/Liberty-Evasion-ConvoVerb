# EVASION CONVOVERB — User manual (v0.9.2)
Liberty Music Software — Beyond Space. Beyond Reality.

## Installation
macOS Apple Silicon: install the signed/notarized PKG when available; AU and VST3 are placed under /Library/Audio/Plug-Ins/Components and /Library/Audio/Plug-Ins/VST3. Windows x64: close the DAW, run the EXE and rescan the standard Common Files/VST3 folder. The EXE is not Authenticode-signed. This is an audio effect; no standalone build. Insert Evasion ConvoVerb on a track or an aux return (Mix 100% on a return).

## Getting started
Choose one of 70 original procedural acoustic spaces or 100 Factory presets. These are not measured real venues. Select A/B to edit the engine. PRE-DELAY delays the wet path; DECAY shapes the IR envelope; SIZE changes duration; DAMPING attenuates high frequencies; WIDTH sets stereo width; MIX blends wet/dry. MORPH A/B blends the engines. Reported host latency is 256 samples.

## Impulse responses
Import or drag WAV/AIFF onto the plugin. Mono, stereo or four channels LL, LR, RL, RR (input to output). Source limit 8 seconds; edited limit 4 seconds. SOURCE/EDITED switches views; drag trim markers in SOURCE mode. IR EDIT: start/end, fades, early/late balance, reverse and normalize. Export creates a 24-bit four-channel WAV; use a new filename, normalize if required. Personal IRs are linked by path, not embedded. Keep originals and relink moved files. Preview requires an active host audio engine.

## TONE and DYNAMICS
Independent engine EQ: low shelf, bell frequency/gain/Q, high shelf, damping shelf. Drag EQ GRAPH bands; Q remains in TONE. Global Low Cut filters wet audio. Ducking controls depth, threshold, ratio, attack/release; enable the external sidechain bus in your DAW or internal detection is used. Gate controls threshold, attack, hold and release; internal detector.

## DUAL ENGINE
Parallel: A and B independently. Serial: B receives A; morph blends A and B(A). Stereo Split: left/right. Mid/Side: center/sides. Frequency Split: complementary low/high bands, adjustable split. Split modes have unity weights at morph center. Solo/mute, polarity, gain, pan, width. Phase-aware morph compensates some level changes, not all phase cancellation. Routing changes do not preserve the complete previous tails.

## CREATIVE
SPACE: Freeze sustains the algorithmic FDN energy (not an exact convolution-tail snapshot), Hybrid Mix, algorithmic decay/damping, Shimmer -24 to +24 semitones, feedback, reverse grains with window/curve. MOTION: depth, rate, stereo phase, sine/triangle/saw/square, host sync and straight/dotted/triplet divisions, pre-delay A/B sync. Synced pre-delay capped at 4 seconds; 120 BPM fallback. ENVELOPE: positive amount opens wet response with input level, negative reduces it; threshold/attack/release. Creative defaults are neutral.

## ANALYZER and presets
Stereo 4096-sample FFT, vectorscope and correlation. Propagation visuals are artistic. Search/category/favorites, import/export .evpreset. Presets store parameter state and IR paths, not the actual files. Right-click a parameter for MIDI Learn, move a CC, clear assignment or reset from menu. Parameters are automatable; asynchronous IR transforms are not sample-accurate. Save the DAW project and export presets to transfer settings.

## Settings and troubleshooting
Reduced animation lowers UI update rate; Lighter space view brightens artwork. For silence, check Mix, bypass, mute, gain, bus routing, IR source and loading status. Dense long IRs, transitions and low buffers may increase CPU load; shorten IRs or increase buffer if needed. This manual documents v0.9.2; final DAW and installer qualification is separate. Support: https://libertymusicsoftware.com/

## Interface language
Use the Français / English selector in the upper bar. French is the initial language; the selection is saved locally for future instances. Preset names and automation identifiers remain unchanged. The SOURCE / EDITED button is below the waveform; enlarged handles are accessible at both ends.
