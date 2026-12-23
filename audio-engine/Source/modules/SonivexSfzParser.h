#pragma once

#include <JuceHeader.h>
#include <vector>

namespace sonivex
{
struct SfzRegion
{
    juce::File sampleFile;
    int lowKey = 0;
    int highKey = 127;
    int rootKey = 60;
    int lowVelocity = 1;
    int highVelocity = 127;
    int loopStart = 0;
    int loopEnd = 0;
    float volumeDb = 0.0f;
    float pan = 0.0f;
    float attackSeconds = 0.005f;
    float releaseSeconds = 0.12f;
    bool loopEnabled = false;
};

struct SfzParseResult
{
    std::vector<SfzRegion> regions;
    juce::StringArray warnings;
    juce::String error;

    bool wasSuccessful() const noexcept { return error.isEmpty() && !regions.empty(); }
};

class SonivexSfzParser final
{
public:
    // Parses a documented SFZ subset. This runs off the audio thread.
    static SfzParseResult parseText(const juce::String& source, const juce::File& sfzFile);
};
}
