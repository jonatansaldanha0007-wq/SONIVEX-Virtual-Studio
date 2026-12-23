#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class SONIVEXAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit SONIVEXAudioProcessorEditor(SONIVEXAudioProcessor& processor);
    ~SONIVEXAudioProcessorEditor() override = default;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    SONIVEXAudioProcessor& audioProcessor;
    juce::TextButton loadSfzButton { "Load SFZ Instrument" };
    juce::Label statusLabel;
    std::unique_ptr<juce::GenericAudioProcessorEditor> parameterEditor;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void chooseSfzFile();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SONIVEXAudioProcessorEditor)
};
