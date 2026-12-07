#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>

class PajakorvaEQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int bandCount = 8;
    static constexpr int analyzerSize = 4096;

    PajakorvaEQAudioProcessor();
    ~PajakorvaEQAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double get tailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    bool copyAnalyzerSamples (float* destination, int count) const noexcept;

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
        void clear() noexcept { z1 = z2 = 0.0f; }
        float process (float x) noexcept
        {
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void updateBandCoefficients (int band) noexcept;
    static juce::String frequencyID (int band);
    static juce::String gainID (int band);
    static juce::String qID (int band);
    static juce::String enabledID (int band);

    double currentSampleRate = 44100.0;
    std::array<std::array<Biquad, bandCount>, 2> filters;
    std::array<std::atomic<float>, analyzerSize> analyzerFifo {};
    std::atomic<uint64_t> analyzerWriteIndex { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PajakorvaEQAudioProcessor)
};
