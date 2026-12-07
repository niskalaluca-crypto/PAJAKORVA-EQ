#pragma once

#include "PluginProcessor.h"

class PajakorvaEQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PajakorvaEQAudioProcessorEditor (PajakorvaEQAudioProcessor&);
    ~PajakorvaEQAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class ArtworkLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        explicit ArtworkLookAndFeel (juce::Image image) : knob (std::move (image)) {}
        void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                               float sliderPosProportional, float rotaryStartAngle,
                               float rotaryEndAngle, juce::Slider&) override;
    private:
        juce::Image knob;
    };

    class Analyzer final : public juce::Component
    {
    public:
        explicit Analyzer (PajakorvaEQAudioProcessor& p) : processor (p), fft (fftOrder), window (fftSize, juce::dsp::WindowingFunction<float>:: hann) {}
        void paint (juce::Graphics&) override;
    private:
        PajakorvaEQAudioProcessor& processor;
        static constexpr int fftOrder = 11;
        static constexpr int fftSize = 1 << fftOrder;
        juce::dsp::FFT fft;
        juce::dsp::WindowingFunction<float> window;
        std::array<float, fftSize * 2> fftData {};
        std::array<float, fftSize> samples {};
    };

    void timerCallback() override;
    static juce::String formatFrequency (float);
    PajakorvaEQAudioProcessor& processor;
    juce::Image background, logo, knobImage;
    std::unique_ptr<ArtworkLookAndFeel> artworkLookAndFeel;
    std::unique_ptr<Analyzer> analyzer;
    std::array<std::unique_ptr<juce::Slider>, PajakorvaEQAudioProcessor::bandCount * 3> sliders;
    std::array<std::unique_ptr<juce::Label>, PajakorvaEQAudioProcessor::bandCount * 3> valueLabels;
    std::array<std::unique_ptr<juce::Label>, PajakorvaEQAudioProcessor::bandCount> bandLabels;
    std::array<std::unique_ptr<juce::ToggleButton>, PajakorvaEQAudioProcessor::bandCount> enableButtons;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, PajakorvaEQAudioProcessor::bandCount * 3> sliderAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, PajakorvaEQAudioProcessor::bandCount> buttonAttachments;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PajakorvaEQAudioProcessorEditor)
};
