#include "PluginEditor.h"

SONIVEXAudioProcessorEditor::SONIVEXAudioProcessorEditor(SONIVEXAudioProcessor& processor)
    : AudioProcessorEditor(&processor), audioProcessor(processor)
{
    setSize(720, 760);
    setResizable(true, true);
    setResizeLimits(560, 520, 1100, 1100);

    loadSfzButton.onClick = [this] { chooseSfzFile(); };
    addAndMakeVisible(loadSfzButton);

    const auto loadedPath = audioProcessor.getLoadedSfzPath();
    statusLabel.setText(loadedPath.isNotEmpty() ? "Loaded: " + juce::File(loadedPath).getFileName() : "No SFZ instrument loaded", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(statusLabel);

    parameterEditor = std::make_unique<juce::GenericAudioProcessorEditor>(audioProcessor);
    addAndMakeVisible(*parameterEditor);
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
}

void SONIVEXAudioProcessorEditor::resized()
{
    const int margin = 16;
    loadSfzButton.setBounds(margin, 42, 190, 34);
    statusLabel.setBounds(220, 42, getWidth() - 220 - margin, 34);
    if (parameterEditor != nullptr)
        parameterEditor->setBounds(margin, 88, getWidth() - margin * 2, getHeight() - 104);
}
