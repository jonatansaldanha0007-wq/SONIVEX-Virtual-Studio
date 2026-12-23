#include "SonivexInstrumentRackProcessor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double twoPi = 6.28318530717958647692;
}

SonivexInstrumentRackProcessor::SonivexInstrumentRackProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SonivexInstrumentRackProcessor::prepareToPlay(double newSampleRate, int)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    samplePlayer.prepareToPlay(sampleRate);
    attackCoefficient = 1.0f - std::exp(-1.0f / (0.012f * static_cast<float>(sampleRate)));
    releaseCoefficient = 1.0f - std::exp(-1.0f / (0.18f * static_cast<float>(sampleRate)));
    for (auto& voice : voices) voice = {};
    for (auto& drum : drums) drum = {};
}

void SonivexInstrumentRackProcessor::releaseResources()
{
    for (auto& voice : voices) voice = {};
    for (auto& drum : drums) drum = {};
    samplePlayer.releaseResources();
}

bool SonivexInstrumentRackProcessor::loadSfzInstrument(const juce::File& sfzFile, juce::String& error)
{
    // The caller must suspend host processing before replacing decoded sample storage.
    const bool loaded = samplePlayer.loadSfzFile(sfzFile, error);
    if (loaded) samplePlayer.prepareToPlay(sampleRate);
    return loaded;
}

bool SonivexInstrumentRackProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

const juce::String SonivexInstrumentRackProcessor::getProgramName(int index)
{
    static const char* names[] = { "Piano Synth", "Electric Keys", "Synth Bass", "Warm Pad", "Lead Synth" };
    return names[juce::jlimit(0, 4, index)];
}

void SonivexInstrumentRackProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    int cursor = 0;
    for (const auto metadata : midi)
    {
        const int position = juce::jlimit(cursor, buffer.getNumSamples(), metadata.samplePosition);
        render(buffer, cursor, position - cursor);
        handleMidi(metadata.getMessage());
        cursor = position;
    }
    render(buffer, cursor, buffer.getNumSamples() - cursor);
    if (samplePlayer.getNumRegions() > 0)
        samplePlayer.processBlock(buffer, midi, false);
}

void SonivexInstrumentRackProcessor::handleMidi(const juce::MidiMessage& message) noexcept
{
    if (message.isProgramChange())
        currentProgram = juce::jlimit(0, 4, message.getProgramChangeNumber());
    else if (message.isNoteOn())
    {
        const int channel = message.getChannel();
        if (channel == 10) drumOn(message.getNoteNumber(), message.getFloatVelocity());
        else noteOn(channel, message.getNoteNumber(), message.getFloatVelocity());
    }
    else if (message.isNoteOff())
    {
        if (message.getChannel() != 10) noteOff(message.getChannel(), message.getNoteNumber());
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        for (auto& voice : voices) voice.releasing = true;
        for (auto& drum : drums) drum.active = false;
    }
}

void SonivexInstrumentRackProcessor::noteOn(int channel, int note, float velocity) noexcept
{
    auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.active; });
    if (it == voices.end())
        it = std::min_element(voices.begin(), voices.end(), [](const Voice& a, const Voice& b) { return a.envelope < b.envelope; });
    auto& v = *it;
    v = {};
    v.note = note;
    v.channel = channel;
    v.increment = twoPi * juce::MidiMessage::getMidiNoteInHertz(note) / sampleRate;
    v.velocity = juce::jlimit(0.0f, 1.0f, velocity);
    v.active = true;
}

void SonivexInstrumentRackProcessor::noteOff(int channel, int note) noexcept
{
    for (auto& v : voices)
        if (v.active && v.channel == channel && v.note == note) v.releasing = true;
}

void SonivexInstrumentRackProcessor::drumOn(int note, float velocity) noexcept
{
    auto it = std::find_if(drums.begin(), drums.end(), [](const DrumVoice& d) { return !d.active; });
    if (it == drums.end()) it = drums.begin();
    auto& d = *it;
    d = {};
    d.note = note;
    d.envelope = juce::jlimit(0.0f, 1.0f, velocity);
    d.frequency = note == 36 ? 95.0 : (note == 38 || note == 40 ? 185.0 : 6500.0);
    const double decaySeconds = note == 36 ? 0.42 : ((note == 38 || note == 40) ? 0.19 : 0.075);
    d.decayCoefficient = static_cast<float>(std::exp(-1.0 / (decaySeconds * sampleRate)));
    d.active = true;
}

float SonivexInstrumentRackProcessor::nextNoise() noexcept
{
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return static_cast<float>(static_cast<int32_t>(noiseState)) / 2147483648.0f;
}

float SonivexInstrumentRackProcessor::polyBlep(float phase, float increment) noexcept
{
    if (increment <= 0.0f) return 0.0f;
    if (phase < increment)
    {
        const float t = phase / increment;
        return t + t - t * t - 1.0f;
    }
    if (phase > 1.0f - increment)
    {
        const float t = (phase - 1.0f) / increment;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

float SonivexInstrumentRackProcessor::oscillator(double phase, Patch patch, double phaseIncrement) const noexcept
{
    const float p = static_cast<float>(phase / twoPi);
    const float dt = static_cast<float>(juce::jlimit(0.0, 0.49, phaseIncrement / twoPi));
    switch (patch)
    {
        case Patch::PianoLike:
            return 0.78f * std::sin(static_cast<float>(phase)) + 0.16f * std::sin(static_cast<float>(phase * 2.01)) + 0.06f * std::sin(static_cast<float>(phase * 3.9));
        case Patch::ElectricKeys:
            return std::tanh(1.6f * (std::sin(static_cast<float>(phase)) + 0.22f * std::sin(static_cast<float>(phase * 2.0))));
        case Patch::Bass:
            return 0.82f * std::sin(static_cast<float>(phase)) + 0.18f * std::sin(static_cast<float>(phase * 2.0));
        case Patch::WarmPad:
            return 0.65f * std::sin(static_cast<float>(phase)) + 0.2f * std::sin(static_cast<float>(phase + 0.018)) + 0.15f * std::sin(static_cast<float>(phase * 2.0));
        case Patch::Lead:
        {
            const float bandLimitedSaw = (2.0f * p - 1.0f) - polyBlep(p, dt);
            return 0.55f * std::sin(static_cast<float>(phase)) + 0.45f * bandLimitedSaw;
        }
    }
    return 0.0f;
}

void SonivexInstrumentRackProcessor::render(juce::AudioBuffer<float>& buffer, int start, int count) noexcept
{
    const int channels = buffer.getNumChannels();
    const auto patch = static_cast<Patch>(currentProgram);
    for (int i = start; i < start + count; ++i)
    {
        float mix = 0.0f;
        for (auto& v : voices)
        {
            if (!v.active) continue;
            if (v.releasing) v.envelope += (0.0f - v.envelope) * releaseCoefficient;
            else v.envelope += (1.0f - v.envelope) * attackCoefficient;
            mix += oscillator(v.phase, patch, v.increment) * v.envelope * v.velocity * 0.13f;
            v.phase += v.increment;
            if (v.phase >= twoPi) v.phase -= twoPi;
            if (v.releasing && v.envelope < 0.00004f) v = {};
        }
        for (auto& d : drums)
        {
            if (!d.active) continue;
            d.envelope *= d.decayCoefficient;
            float sample = 0.0f;
            if (d.note == 36)
            {
                const double falling = d.frequency * (0.35 + 0.65 * d.envelope);
                sample = static_cast<float>(std::sin(d.phase)) * d.envelope;
                d.phase += twoPi * falling / sampleRate;
            }
            else if (d.note == 38 || d.note == 40)
            {
                sample = (nextNoise() * 0.72f + static_cast<float>(std::sin(d.phase)) * 0.28f) * d.envelope;
                d.phase += twoPi * d.frequency / sampleRate;
            }
            else
            {
                sample = nextNoise() * d.envelope * 0.7f;
            }
            mix += sample * 0.22f;
            if (d.envelope < 0.0005f) d.active = false;
        }
        for (int ch = 0; ch < channels; ++ch) buffer.addSample(ch, i, mix);
    }
}
