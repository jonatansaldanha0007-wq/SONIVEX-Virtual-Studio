# MixAura AT 007 DSP source provenance

- Upstream repository: https://github.com/jonatansaldanha0007-wq/s_tune
- Imported branch: \`main\`
- Pinned source commit: \`3037b6e4fe5abe6f1f069544a3f38271053e724f\`
- Import date: 2026-12-22
- Source directory: upstream \`engine/\`
- Local destination: \`audio-engine/Source/modules/mixaura/\`

The seven imported engine files are the exact C++ DSP sources from that commit: \`TuneEngine.cpp/.h\`, \`PitchDetector.h\`, \`KeyDetector.h\`, \`PsolaShifter.h\`, \`Scales.h\` and \`Presets.h\`. The original \`s_tune\` repository was not modified. The combined SONIVEX plugin compiles the DSP as a static library and calls it from its audio processing path.

The separate upstream JUCE VST3 editor, activation/licensing client, Auto-Key presentation/confirmation workflow and preset browser are not imported into this first internal integration. The preset definitions are preserved, but their selector is not yet exposed. Keep the original plugin and source repository independent.

Any future source refresh must explicitly select and record a new upstream commit, compare the DSP and parameter behavior, then rerun the regression and DAW validation suites. Do not silently track a moving branch.
