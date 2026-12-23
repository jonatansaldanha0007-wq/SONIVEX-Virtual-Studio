#include "SonivexSynthProcessor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double twoPi = 6.28318530717958647692;
}

SonivexSynthProcessor::SonivexSynthProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SonivexSynthProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    attackCoefficient = 1.0f - std::exp(-1.0f / (0.008f * static_cast<float>(currentSampleRate)));
    releaseCoefficient = 1.0f - std::exp(-1.0f / (0.12f * static_cast<float>(currentSampleRate)));
    for (auto& voice : voices)
        voice = {};
}

void SonivexSynthProcessor::releaseResources()
{
    for (auto& voice : voices)
        voice = {};
}

bool SonivexSynthProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SonivexSynthProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    int cursor = 0;
    for (const auto metadata : midi)
    {
        const int eventPosition = juce::jlimit(cursor, buffer.getNumSamples(), metadata.samplePosition);
        render(buffer, cursor, eventPosition - cursor);
        handleMidi(metadata.getMessage());
        cursor = eventPosition;
    }
    render(buffer, cursor, buffer.getNumSamples() - cursor);
}

void SonivexSynthProcessor::handleMidi(const juce::MidiMessage& message) noexcept
{
    if (message.isNoteOn())
        noteOn(message.getNoteNumber(), message.getFloatVelocity());
    else if (message.isNoteOff())
        noteOff(message.getNoteNumber());
    else if (message.isAllNotesOff() || message.isAllSoundOff())
        for (auto& voice : voices)
            voice.target = 0.0f;
}

void SonivexSynthProcessor::noteOn(int note, float velocity) noexcept
{
    auto freeVoice = std::find_if(voices.begin(), voices.end(), [](const Voice& voice) { return !voice.active; });
    if (freeVoice == voices.end())
        freeVoice = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b) { return a.envelope < b.envelope; });

    auto& voice = *freeVoice;
    voice.note = note;
    voice.phase = 0.0;
    const double frequency = juce::MidiMessage::getMidiNoteInHertz(note);
    voice.phaseIncrement = twoPi * frequency / currentSampleRate;
    voice.envelope = 0.0f;
    voice.target = juce::jlimit(0.0f, 1.0f, velocity) * 0.16f;
    voice.active = true;
}

void SonivexSynthProcessor::noteOff(int note) noexcept
{
    for (auto& voice : voices)
        if (voice.active && voice.note == note)
            voice.target = 0.0f;
}

void SonivexSynthProcessor::render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept
{
    if (numSamples <= 0)
        return;

    const int channels = buffer.getNumChannels();
    for (int sample = startSample; sample < startSample + numSamples; ++sample)
    {
        float mixed = 0.0f;
        for (auto& voice : voices)
        {
            if (!voice.active)
                continue;

            const float coefficient = voice.target > voice.envelope ? attackCoefficient : releaseCoefficient;
            voice.envelope += (voice.target - voice.envelope) * coefficient;
            mixed += static_cast<float>(std::sin(voice.phase)) * voice.envelope;
            voice.phase += voice.phaseIncrement;
            if (voice.phase >= twoPi)
                voice.phase -= twoPi;

            if (voice.target == 0.0f && voice.envelope < 0.00005f)
            {
                voice = {};
            }
        }

        mixed *= 0.22f;
        for (int channel = 0; channel < channels; ++channel)
            buffer.addSample(channel, sample, mixed);
    }
}
