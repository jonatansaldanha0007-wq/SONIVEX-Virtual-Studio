#include "PluginEditor.h"

SONIVEXAudioProcessorEditor::MixerStrip::MixerStrip(
    juce::AudioProcessorValueTreeState& state, int channel, const juce::String& channelName)
{
    const auto suffix = juce::String(channel);
    addAndMakeVisible(meter);
    title.setText(channelName, juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff1f5f9));
    title.setFont(juce::Font(16.0f, juce::Font::bold));
    addAndMakeVisible(title);

    gain.setSliderStyle(juce::Slider::LinearVertical);
    gain.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 22);
    gain.setTextValueSuffix(" %");
    gain.setColour(juce::Slider::trackColourId, juce::Colour(0xff42c7a5));
    gain.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe5f3ef));
    addAndMakeVisible(gain);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        state, "mixer_gain_" + suffix, gain);

    pan.setSliderStyle(juce::Slider::LinearHorizontal);
    pan.setTextBoxStyle(juce::Slider::TextBoxRight, false, 54, 20);
    pan.setTextValueSuffix(" %");
    addAndMakeVisible(pan);
    panAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        state, "mixer_pan_" + suffix, pan);

    mute.setButtonText("MUTE");
    solo.setButtonText("SOLO");
    mute.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffe5a34b));
    solo.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff42c7a5));
    addAndMakeVisible(mute);
    addAndMakeVisible(solo);
    muteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        state, "mixer_mute_" + suffix, mute);
    soloAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        state, "mixer_solo_" + suffix, solo);
}

void SONIVEXAudioProcessorEditor::MixerStrip::setMeterLevel(float level) noexcept
{
    meter.setLevel(level);
}

void SONIVEXAudioProcessorEditor::MixerStrip::LevelMeter::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0a0e12));
    g.fillRoundedRectangle(area, 4.0f);
    auto inner = area.reduced(2.0f);
    const float filled = inner.getHeight() * level;
    g.setColour(juce::Colour(0xff26343d));
    g.fillRoundedRectangle(inner, 2.0f);
    if (filled > 0.0f)
    {
        auto bar = inner.withTop(inner.getBottom() - filled);
        g.setColour(level > 0.92f ? juce::Colour(0xffe05a5a) : (level > 0.70f ? juce::Colour(0xffe5a34b) : juce::Colour(0xff42c7a5)));
        g.fillRoundedRectangle(bar, 2.0f);
    }
}

void SONIVEXAudioProcessorEditor::MixerStrip::resized()
{
    auto area = getLocalBounds().reduced(10);
    title.setBounds(area.removeFromTop(28));
    auto controls = area.removeFromTop(174);
    auto faderArea = controls.removeFromLeft(102);
    gain.setBounds(faderArea.removeFromLeft(76).withSizeKeepingCentre(76, 170));
    faderArea.removeFromLeft(4);
    meter.setBounds(faderArea.withSizeKeepingCentre(14, 132));
    controls.removeFromLeft(4);
    pan.setBounds(controls.removeFromTop(42));
    controls.removeFromTop(8);
    auto buttons = controls.removeFromTop(30);
    mute.setBounds(buttons.removeFromLeft(buttons.getWidth() / 2).reduced(2, 0));
    solo.setBounds(buttons.reduced(2, 0));
}

SONIVEXAudioProcessorEditor::SONIVEXAudioProcessorEditor(SONIVEXAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor)
{
    setResizable(true, true);
    setResizeLimits(680, 650, 1200, 1400);

    loadSfzButton.onClick = [this] { chooseSfzFile(); };
    addAndMakeVisible(loadSfzButton);

    const auto loadedPath = audioProcessor.getLoadedSfzPath();
    statusLabel.setText(loadedPath.isNotEmpty() ? "Loaded: " + juce::File(loadedPath).getFileName() : "No SFZ instrument loaded", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

    mixerHeading.setText("MIXER CHANNELS", juce::dontSendNotification);
    mixerHeading.setColour(juce::Label::textColourId, juce::Colour(0xff42c7a5));
    mixerHeading.setFont(juce::Font(15.0f, juce::Font::bold));
    addAndMakeVisible(mixerHeading);

    const std::array<juce::String, 3> names { "SYNTH", "DRUMS", "SFZ" };
    for (int i = 0; i < 3; ++i)
    {
        mixerStrips[(size_t)i] = std::make_unique<MixerStrip>(audioProcessor.parameters, i, names[(size_t)i]);
        mixerStrips[(size_t)i]->setColour(juce::GroupComponent::outlineColourId, juce::Colour(0xff34404d));
        addAndMakeVisible(*mixerStrips[(size_t)i]);
    }

    advancedHeading.setText("ADVANCED PARAMETERS", juce::dontSendNotification);
    advancedHeading.setColour(juce::Label::textColourId, juce::Colour(0xff9aa8b7));
    advancedHeading.setFont(juce::Font(13.0f, juce::Font::bold));
    addAndMakeVisible(advancedHeading);

    parameterEditor = std::make_unique<juce::GenericAudioProcessorEditor>(audioProcessor);
    parameterViewport.setViewedComponent(parameterEditor.get(), false);
    parameterViewport.setScrollBarsShown(true, false);
    parameterViewport.setColour(juce::ScrollBar::thumbColourId, juce::Colour(0xff536273));
    addAndMakeVisible(parameterViewport);
    startTimerHz(30);
    setSize(900, 900);
}

void SONIVEXAudioProcessorEditor::timerCallback()
{
    for (int i = 0; i < 3; ++i)
        if (mixerStrips[(size_t)i] != nullptr)
            mixerStrips[(size_t)i]->setMeterLevel(audioProcessor.getMixerMeterLevel(i));
}

void SONIVEXAudioProcessorEditor::chooseSfzFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Choose a supported SFZ instrument", juce::File{}, "*.sfz");

    juce::Component::SafePointer<SONIVEXAudioProcessorEditor> safeThis(this);
    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto selected = chooser.getResult();
            if (!selected.existsAsFile())
                return;

            juce::String error;
            if (safeThis->audioProcessor.loadSfzInstrument(selected, error))
                safeThis->statusLabel.setText("Loaded: " + selected.getFileName(), juce::dontSendNotification);
            else
                safeThis->statusLabel.setText("Load failed: " + error, juce::dontSendNotification);
        });
}

void SONIVEXAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(juce::Colour(0xff101318));
    graphics.setColour(juce::Colour(0xffe5e9f0));
    graphics.setFont(juce::Font(19.0f, juce::Font::bold));
    graphics.drawText("SONIVEX VIRTUAL STUDIO", 16, 8, getWidth() - 32, 28, juce::Justification::centredLeft);

    graphics.setColour(juce::Colour(0xff202a35));
    graphics.fillRoundedRectangle(16.0f, 118.0f, (float)getWidth() - 32.0f, 224.0f, 10.0f);
}

void SONIVEXAudioProcessorEditor::resized()
{
    const int margin = 16;
    loadSfzButton.setBounds(margin, 42, 190, 34);
    statusLabel.setBounds(220, 42, getWidth() - 220 - margin, 34);
    mixerHeading.setBounds(margin, 84, getWidth() - margin * 2, 26);

    const int gap = 12;
    const int stripWidth = (getWidth() - margin * 2 - gap * 2) / 3;
    for (int i = 0; i < 3; ++i)
        if (mixerStrips[(size_t)i] != nullptr)
            mixerStrips[(size_t)i]->setBounds(margin + i * (stripWidth + gap), 118, stripWidth, 224);

    advancedHeading.setBounds(margin, 354, getWidth() - margin * 2, 24);
    parameterViewport.setBounds(margin, 380, getWidth() - margin * 2, getHeight() - 396);
    if (parameterEditor != nullptr)
        parameterEditor->setBounds(0, 0, parameterViewport.getWidth() - 18, 1100);
}
