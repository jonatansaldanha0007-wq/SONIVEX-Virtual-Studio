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

void SonivexInstrumentRackProcessor::prepareToPlay(double newSampleRate, int samplesPerBlock)
{
    synthBuffer.setSize(2, samplesPerBlock, false, false, true);
    drumBuffer.setSize(2, samplesPerBlock, false, false, true);
    sampleBuffer.setSize(2, samplesPerBlock, false, false, true);
    for (size_t channel = 0; channel < midiChannelCount; ++channel)
    {
        synthChannelBuffers[channel].setSize(2, samplesPerBlock, false, false, true);
        drumChannelBuffers[channel].setSize(2, samplesPerBlock, false, false, true);
        midiChannelMeterLevels[channel].store(0.0f, std::memory_order_relaxed);
    }
    for (auto& gain : smoothedGain) { gain.reset(newSampleRate, 0.02); gain.setCurrentAndTargetValue(1.0f); }
    smoothedMeterPeaks.fill(0.0f);
    for (auto& level : mixerMeterLevels) level.store(0.0f, std::memory_order_relaxed);
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    samplePlayer.prepareToPlay(sampleRate);
    attackCoefficient = 1.0f - std::exp(-1.0f / (0.012f * static_cast<float>(sampleRate)));
    releaseCoefficient = 1.0f - std::exp(-1.0f / (0.18f * static_cast<float>(sampleRate)));
    for (auto& voice : voices) voice = {};
    for (auto& drum : drums) drum = {};
    channelPrograms.fill(0);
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

void SonivexInstrumentRackProcessor::setMixerParameters(
    const std::array<std::atomic<float>*, mixerChannelCount>& gain,
    const std::array<std::atomic<float>*, mixerChannelCount>& pan,
    const std::array<std::atomic<float>*, mixerChannelCount>& mute,
    const std::array<std::atomic<float>*, mixerChannelCount>& solo)
{
    mixerGain = gain; mixerPan = pan; mixerMute = mute; mixerSolo = solo;
}

void SonivexInstrumentRackProcessor::applyMixerAndSum(juce::AudioBuffer<float>& output) noexcept
{
    bool anySolo = false;
    for (size_t ch = 0; ch < mixerChannelCount; ++ch)
        anySolo = anySolo || (mixerSolo[ch] != nullptr && mixerSolo[ch]->load(std::memory_order_relaxed) > 0.5f);
    juce::AudioBuffer<float>* sources[] = { &synthBuffer, &drumBuffer, &sampleBuffer };
    const int sampleCount = juce::jmin(output.getNumSamples(), synthBuffer.getNumSamples());
    for (size_t ch = 0; ch < mixerChannelCount; ++ch)
    {
        const bool muted = mixerMute[ch] != nullptr && mixerMute[ch]->load(std::memory_order_relaxed) > 0.5f;
        const bool solo = mixerSolo[ch] != nullptr && mixerSolo[ch]->load(std::memory_order_relaxed) > 0.5f;
        const float target = (muted || (anySolo && !solo)) ? 0.0f :
            juce::jlimit(0.0f, 1.5f, (mixerGain[ch] != nullptr ? mixerGain[ch]->load(std::memory_order_relaxed) : 100.0f) * 0.01f);
        smoothedGain[ch].setTargetValue(target);
        const float pan = juce::jlimit(-1.0f, 1.0f, (mixerPan[ch] != nullptr ? mixerPan[ch]->load(std::memory_order_relaxed) : 0.0f) * 0.01f);
        const float leftPan = pan > 0.0f ? 1.0f - pan : 1.0f;
        const float rightPan = pan < 0.0f ? 1.0f + pan : 1.0f;
        auto* left = sources[ch]->getWritePointer(0);
        auto* right = sources[ch]->getWritePointer(1);
        auto* outL = output.getWritePointer(0);
        auto* outR = output.getNumChannels() > 1 ? output.getWritePointer(1) : nullptr;
        float blockPeak = 0.0f;
        for (int i = 0; i < sampleCount; ++i)
        {
            const float gain = smoothedGain[ch].getNextValue();
            const float l = left[i] * gain * leftPan;
            const float r = right[i] * gain * rightPan;
            blockPeak = juce::jmax(blockPeak, juce::jmax(std::abs(l), std::abs(r)));
            outL[i] += outR != nullptr ? l : 0.5f * (l + r);
            if (outR != nullptr) outR[i] += r;
        }
        const float release = std::exp(-static_cast<float>(sampleCount) / (0.35f * static_cast<float>(sampleRate)));
        smoothedMeterPeaks[ch] = juce::jmax(blockPeak, smoothedMeterPeaks[ch] * release);
        mixerMeterLevels[ch].store(juce::jlimit(0.0f, 1.0f, smoothedMeterPeaks[ch]), std::memory_order_relaxed);
    }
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
    synthBuffer.clear(); drumBuffer.clear(); sampleBuffer.clear();
    for (size_t channel = 0; channel < midiChannelCount; ++channel)
    { synthChannelBuffers[channel].clear(); drumChannelBuffers[channel].clear(); }
    const int samples = juce::jmin(buffer.getNumSamples(), synthBuffer.getNumSamples());
    int cursor = 0;
    for (const auto metadata : midi)
    {
        const int position = juce::jlimit(cursor, samples, metadata.samplePosition);
        render(synthBuffer, drumBuffer, cursor, position - cursor);
        handleMidi(metadata.getMessage());
        cursor = position;
    }
    render(synthBuffer, drumBuffer, cursor, samples - cursor);
    if (samplePlayer.getNumRegions() > 0)
        samplePlayer.processBlock(sampleBuffer, midi, true);
    for (size_t channel = 0; channel < midiChannelCount; ++channel)
    {
        float peak = 0.0f;
        for (int sample = 0; sample < samples; ++sample)
            peak = juce::jmax(peak, juce::jmax(std::abs(synthChannelBuffers[channel].getSample(0, sample)),
                                               std::abs(drumChannelBuffers[channel].getSample(0, sample))));
        midiChannelMeterLevels[channel].store(juce::jlimit(0.0f, 1.0f, peak), std::memory_order_relaxed);
    }
    applyMixerAndSum(buffer);
}

void SonivexInstrumentRackProcessor::handleMidi(const juce::MidiMessage& message) noexcept
{
    if (message.isProgramChange())
    {
        const int channel = juce::jlimit(1, 16, message.getChannel());
        channelPrograms[(size_t)(channel - 1)] = juce::jlimit(0, 4, message.getProgramChangeNumber());
        if (channel == 1)
            currentProgram = channelPrograms[0];
    }
    else if (message.isNoteOn())
    {
        const int channel = message.getChannel();
        if (channel == 10) drumOn(channel, message.getNoteNumber(), message.getFloatVelocity());
        else noteOn(channel, message.getNoteNumber(), message.getFloatVelocity());
    }
    else if (message.isNoteOff())
    {
        if (message.getChannel() != 10) noteOff(message.getChannel(), message.getNoteNumber());
    }
    else if (message.isAllNotesOff() || message.isAllSoundOff())
    {
        const int channel = message.getChannel();
        for (auto& voice : voices)
            if (channel == 0 || voice.channel == channel)
                voice.releasing = true;
        for (auto& drum : drums)
            if (channel == 0 || drum.channel == channel)
                drum.active = false;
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
    v.patch = static_cast<Patch>(channelPrograms[(size_t)(juce::jlimit(1, 16, channel) - 1)]);
    v.increment = twoPi * juce::MidiMessage::getMidiNoteInHertz(note) / sampleRate;
    v.velocity = juce::jlimit(0.0f, 1.0f, velocity);
    v.active = true;
}

void SonivexInstrumentRackProcessor::noteOff(int channel, int note) noexcept
{
    for (auto& v : voices)
        if (v.active && v.channel == channel && v.note == note) v.releasing = true;
}

void SonivexInstrumentRackProcessor::drumOn(int channel, int note, float velocity) noexcept
{
    auto it = std::find_if(drums.begin(), drums.end(), [](const DrumVoice& d) { return !d.active; });
    if (it == drums.end()) it = drums.begin();
    auto& d = *it;
    d = {};
    d.note = note;
    d.channel = channel;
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

void SonivexInstrumentRackProcessor::render(juce::AudioBuffer<float>& synth, juce::AudioBuffer<float>& drum, int start, int count) noexcept
{
    for (int i = start; i < start + count; ++i)
    {
        std::array<float, midiChannelCount> synthMix {}, drumMix {};
        for (auto& v : voices)
        {
            if (!v.active) continue;
            if (v.releasing) v.envelope += (0.0f - v.envelope) * releaseCoefficient;
            else v.envelope += (1.0f - v.envelope) * attackCoefficient;
            const auto channel = (size_t)(juce::jlimit(1, 16, v.channel) - 1);
            synthMix[channel] += oscillator(v.phase, v.patch, v.increment) * v.envelope * v.velocity * 0.13f;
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
            else sample = nextNoise() * d.envelope * 0.7f;
            const auto channel = (size_t)(juce::jlimit(1, 16, d.channel) - 1);
            drumMix[channel] += sample * 0.22f;
            if (d.envelope < 0.0005f) d.active = false;
        }
        for (size_t channel = 0; channel < midiChannelCount; ++channel)
        {
            synthChannelBuffers[channel].addSample(0, i, synthMix[channel]);
            synthChannelBuffers[channel].addSample(1, i, synthMix[channel]);
            drumChannelBuffers[channel].addSample(0, i, drumMix[channel]);
            drumChannelBuffers[channel].addSample(1, i, drumMix[channel]);
            synth.addSample(0, i, synthMix[channel]);
            synth.addSample(1, i, synthMix[channel]);
            drum.addSample(0, i, drumMix[channel]);
            drum.addSample(1, i, drumMix[channel]);
        }
    }
}
