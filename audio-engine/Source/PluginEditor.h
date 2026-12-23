#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class SONIVEXAudioProcessorEditor final : public juce::AudioProcessorEditor
{
private:
    struct MixerStrip final : public juce::Component
    {
        MixerStrip(juce::AudioProcessorValueTreeState& state, int channel, const juce::String& channelName);
        void resized() override;

        juce::Label title;
        juce::Slider gain, pan;
        juce::ToggleButton mute, solo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment, panAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAttachment, soloAttachment;
    };

public:
    explicit SONIVEXAudioProcessorEditor(SONIVEXAudioProcessor& processor);
    ~SONIVEXAudioProcessorEditor() override = default;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    SONIVEXAudioProcessor& audioProcessor;
    juce::TextButton loadSfzButton { "Load SFZ Instrument" };
    juce::Label statusLabel, mixerHeading, advancedHeading;
    std::array<std::unique_ptr<MixerStrip>, 3> mixerStrips;
    juce::Viewport parameterViewport;
    std::unique_ptr<juce::GenericAudioProcessorEditor> parameterEditor;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void chooseSfzFile();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SONIVEXAudioProcessorEditor)
};
