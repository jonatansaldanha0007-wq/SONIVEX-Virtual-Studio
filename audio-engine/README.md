# SONIVEX Audio Engine

JUCE 7.0.12 / C++17 / VST3 engine for SONIVEX Virtual Studio.

## Build prerequisites (Windows)

- Visual Studio 2022 with Desktop development with C++.
- CMake 3.22 or newer.
- Git and internet access for JUCE FetchContent.
- A JUCE 7 licence tier appropriate to the intended distribution; see [../../docs/JUCE-LICENSING.md](../../docs/JUCE-LICENSING.md).

## Build

Run from the repository root:

\`\`\`powershell
cmake -S audio-engine -B build-audio -A x64 -DSONIVEX_BUILD_TESTS=ON
cmake --build build-audio --config Release --parallel 2
ctest --test-dir build-audio -C Release --output-on-failure
\`\`\`

## Implemented

- \`SONIVEX_Studio\`: stereo VST3 shell with stereo audio and MIDI input.
- \`AudioProcessorGraph\`: stereo passthrough plus MIDI-to-synth routing.
- \`SonivexSynthProcessor\`: 16-voice sine test instrument with fixed voice storage. This is not a sampled piano.
- Master gain with smoothing and saved state.
- MixAura AT 007 DSP source vendored from the user's latest \`s_tune\` main commit: \`3037b6e4fe5abe6f1f069544a3f38271053e724f\`.
- The MixAura DSP is compiled as a separate static library and inserted on the incoming stereo audio path before the graph. It is disabled by default, so the existing pass-through/synth behavior is preserved until the user enables it.
- Exposed MixAura controls: enable, bypass, key, scale, 12 individual note switches, retune speed, correction amount, Flex Tune, Humanize, Natural Vibrato, Tracking, Natural/Hard Tune mode and LIVE/STUDIO quality.
- The plugin reports the selected engine latency to the host. LIVE is the default. Switching to STUDIO is deferred until the host reports stopped transport and the input has been quiet for at least 100 ms. The engine performs no dynamic allocation in its per-sample processing path.
- Smoke tests cover synth MIDI output and the vendored MixAura DSP's finite stereo output and latency profiles.

## Still pending

- The current SONIVEX editor is still JUCE's generic parameter editor. The dedicated MixAura artwork/editor, 50 factory preset browser, Auto-Key display/confirmation and the 3D studio station UI have not yet been connected to these parameters.
- The 50-preset source file is preserved in the vendored source tree, but a preset selector is not yet exposed in SONIVEX.
- This integration uses the C++ DSP engine, not the separate MixAura plugin GUI or its licensing client. The standalone MixAura VST3 remains a separate product and repository.
- The sine synth is only a routing test. A sampled piano, licensed sample assets and a MIDI melody/step sequencer remain future work.
- The separate MixAura Vocal Studio source still needs its missing \`RoarPlayer.h/.cpp\` dependency recovered before it can be built and integrated.
- FL Studio runtime validation, CPU profiling on the user's machine, real-voice listening tests, variable block-size tests and final VST3 pluginval validation for the combined SONIVEX build remain release gates.

## Real-time design constraints

- Audio DSP runs only in the host audio callback; UI, file I/O, network, IPC and plugin discovery must stay off that thread.
- The host controls its audio block size. SONIVEX does not add a gratuitous extra audio buffer.
- The MixAura pitch engine has algorithmic latency, which is reported to the host. It is not zero-latency; measured behavior must be verified in the DAW.
