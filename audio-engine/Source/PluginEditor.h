#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class SONIVEXAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
private:
    struct MixerStrip final : public juce::Component
    {
        MixerStrip(juce::AudioProcessorValueTreeState& state, int channel, const juce::String& channelName);
        void resized() override;
        void setMeterLevel(float level) noexcept;

        struct LevelMeter final : public juce::Component
        {
            void setLevel(float newLevel) noexcept { level = juce::jlimit(0.0f, 1.0f, newLevel); repaint(); }
            void paint(juce::Graphics& g) override;
            float level = 0.0f;
        };
        LevelMeter meter;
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
    void timerCallback() override;
    SONIVEXAudioProcessor& audioProcessor;
    juce::TextButton loadSfzButton { "Load SFZ Instrument" };
    juce::Label statusLabel, mixerHeading, advancedHeading;
    std::array<std::unique_ptr<MixerStrip>, 3> mixerStrips;
    std::unique_ptr<juce::GenericAudioProcessorEditor> parameterEditor;
    juce::Viewport parameterViewport;
    std::unique_ptr<juce::FileChooser> fileChooser;

    void chooseSfzFile();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SONIVEXAudioProcessorEditor)
};
