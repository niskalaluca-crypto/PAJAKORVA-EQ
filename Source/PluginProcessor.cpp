#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
constexpr float minFrequency = 20.0f;
constexpr float maxFrequency = 20000.0f;
}

juce::String PajakorvaEQAudioProcessor::frequencyID (int band) { return "band" + juce::String (band + 1) + "Freq"; }
juce::String PajakorvaEQAudioProcessor::gainID (int band) { return "band" + juce::String (band + 1) + "Gain"; }
juce::String PajakorvaEQAudioProcessor::qID (int band) { return "band" + juce::String (band + 1) + "Q"; }
juce::String PajakorvaEQAudioProcessor::enabledID (int band) { return "band" + juce::String (band + 1) + "On"; }

juce::AudioProcessorValueTreeState::ParameterLayout PajakorvaEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int band = 0; band < bandCount; ++band)
    {
        const auto number = juce::String (band + 1);
        layout.add (std::make_unique<juce::AudioParameterFloat> (frequencyID (band), "Band " + number + " Frequency",
            juce::NormalisableRange<float> (minFrequency, maxFrequency, 1.0f, 0.25f),
            juce::jlimit (minFrequency, maxFrequency, 45.0f * std::pow (3.15f, static_cast<float> (band)))));
        layout.add (std::make_unique<juce::AudioParameterFloat> (gainID (band), "Band " + number + " Gain",
            juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f));
        layout.add (std::make_unique<juce::AudioParameterFloat> (qID (band), "Band " + number + " Q",
            juce::NormalisableRange<float> (0.1f, 10.0f, 0.01f, 0.35f), 0.707f));
        layout.add (std::make_unique<juce::AudioParameterBool> (enabledID (band), "Band " + number + " On", true));
    }
    return layout;
}

PajakorvaEQAudioProcessor::PajakorvaEQAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

void PajakorvaEQAudioProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = juce::jmax (sampleRate, 1.0);
    for (auto& channel : filters)
        for (auto& filter : channel)
            filter.clear();
    for (int band = 0; band < bandCount; ++band)
        updateBandCoefficients (band);
    analyzerWriteIndex.store (0, std::memory_order_relaxed);
}

void PajakorvaEQAudioProcessor::releaseResources() {}

bool PajakorvaEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;
    return output == layouts.getMainInputChannelSet();
}

void PajakorvaEQAudioProcessor::updateBandCoefficients (int band) noexcept
{
    const auto* frequency = parameters.getRawParameterValue (frequencyID (band));
    const auto* gain = parameters.getRawParameterValue (gainID (band));
    const auto* q = parameters.getRawParameterValue (qID (band));
    const float f = juce::jlimit (minFrequency, static_cast<float> (currentSampleRate * 0.49), frequency->load());
    const float quality = juce::jmax (0.1f, q->load());
    const float amplitude = std::pow (10.0f, gain->load() / 40.0f);
    const float omega = juce::MathConstants<float>::twoPi * f / static_cast<float> (currentSampleRate);
    const float cosine = std::cos (omega);
    const float alpha = std::sin (omega) / (2.0f * quality);
    const float normalizer = 1.0f / (1.0f + alpha / amplitude);

    Biquad coefficients;
    coefficients.b0 = (1.0f + alpha * amplitude) * normalizer;
    coefficients.b1 = -2.0f * cosine * normalizer;
    coefficients.b2 = (1.0f - alpha * amplitude) * normalizer;
    coefficients.a1 = -2.0f * cosine * normalizer;
    coefficients.a2 = (1.0f - alpha / amplitude) * normalizer;
    for (int channel = 0; channel < 2; ++channel)
    {
        auto& current = filters[static_cast<size_t> (channel)][static_cast<size_t> (band)];
        current.b0 = coefficients.b0; current.b1 = coefficients.b1; current.b2 = coefficients.b2;
        current.a1 = coefficients.a1; current.a2 = coefficients.a2;
    }
}

void PajakorvaEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    for (int band = 0; band < bandCount; ++band)
        updateBandCoefficients (band);

    const auto writeStart = analyzerWriteIndex.load (std::memory_order_relaxed);
    for (int sample = 0; sample < samples; ++sample)
    {
        const float left = buffer.getReadPointer (0)[sample];
        const float right = channels > 1 ? buffer.getReadPointer (1)[sample] : left;
        const auto writePosition = (writeStart + static_cast<uint64_t> (sample)) & (analyzerSize - 1);
        analyzerFifo[static_cast<size_t> (writePosition)].store (0.5f * (left + right), std::memory_order_relaxed);

        for (int band = 0; band < bandCount; ++band)
        {
            const bool enabled = parameters.getRawParameterValue (enabledID (band))->load() > 0.5f;
            if (! enabled)
                continue;
            for (int channel = 0; channel < channels; ++channel)
                buffer.getWritePointer (channel)[sample] = filters[static_cast<size_t> (channel)][static_cast<size_t> (band)].process (buffer.getWritePointer (channel)[sample]);
        }
    }
    analyzerWriteIndex.store (writeStart + static_cast<uint64_t> (samples), std::memory_order_release);
}

bool PajakorvaEQAudioProcessor::copyAnalyzerSamples (float* destination, int count) const noexcept
{
    if (destination == nullptr || count <= 0 || count > analyzerSize)
        return false;
    const auto writeIndex = analyzerWriteIndex.load (std::memory_order_acquire);
    const auto available = juce::jmin<uint64_t> (static_cast<uint64_t> (count), writeIndex);
    const auto padding = static_cast<uint64_t> (count) - available;
    for (int i = 0; i < count; ++i)
    {
        if (static_cast<uint64_t> (i) < padding)
            destination[i] = 0.0f;
        else
        {
            const auto absolute = writeIndex - static_cast<uint64_t> (count) + static_cast<uint64_t> (i);
            destination[i] = analyzerFifo[static_cast<size_t> (absolute & (analyzerSize - 1))].load (std::memory_order_relaxed);
        }
    }
    return available == static_cast<uint64_t> (count);
}

juce::AudioProcessorEditor* PajakorvaEQAudioProcessor::createEditor() { return new PajakorvaEQAudioProcessorEditor (*this); }

void PajakorvaEQAudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void PajakorvaEQAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PajakorvaEQAudioProcessor(); }
