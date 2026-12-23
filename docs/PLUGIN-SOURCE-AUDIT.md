# Plugin source audit — integration gate

## Repositories discovered

- SONIVEX Virtual Studio: Godot 4 companion.
- MIXAURA_AT007_DRAGON_EYE_v3.3.2: repository currently contains ZIP archives; source has not yet been extracted and audited in this branch.
- MixAura-Vocal-Studio-2027: contains an extracted JUCE VST3 source tree under `auditoria-extraida/Codigo-Fonte/MixAura-VST3`.
- AUTO_TUNE-S: repository currently contains only a README; no source code was visible in its Git tree.

## Source findings

The extracted MixAura Vocal Studio project uses JUCE 7.0.12, C++17, CMake 3.22+, and VST3. Its processor exposes an AudioProcessorValueTreeState with stable parameter IDs including `clean`, `clarity`, `warmth`, `air`, `presence`, `comp`, `deess`, `width`, `delay`, `time`, `reverb`, `size`, `bright`, `intensity`, `output`, six EQ bands, legacy EQ7 IDs, and additional dynamics/quality controls.

## Integration restrictions

- Do not rename, delete, reorder, or repurpose existing parameter IDs.
- Do not alter DSP behavior, presets, state serialization, host automation, or licensing while integrating.
- Do not copy source or redistribute binaries until a clear source licence / ownership and redistribution decision is recorded.
- Keep the original plugin buildable and testable independently.
- Prefer a reusable processor module compiled into SONIVEX only after a clean source-level extraction and regression comparison.
- If only a VST3 binary is available, evaluate optional plugin hosting separately; do not assume nested plugin hosting works in every DAW.

## Next audit tasks

1. Inspect the AT007 ZIP source archive and identify its actual project layout and licence files.
2. Inspect the complete MixAura source, especially processBlock, state serialization, parameter layout, assets, and tests.
3. Establish whether the vocal MixAura source and AT007 source are separate products or overlapping codebases.
4. Run the original plugin's test suite before any extraction.
5. Build a source adapter with unchanged parameter IDs and compare output / state behavior against the original.
