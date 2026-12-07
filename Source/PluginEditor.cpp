#include "PluginEditor.h"
#include <BinaryData.h>
#include <cmath>

namespace
{
constexpr int bandCount = PajakorvaEQAudioProcessor::bandCount;
const juce::Colour ink (0xff101217);
const juce::Colour accent (0xff8ce6d0);
const juce::Colour muted (0xffb7bec7);

juce::Image loadEmbeddedImage (const char* data, int size)
{
    return juce::ImageCache::getFromMemory (data, size);
}
}

void PajakorvaEQAudioProcessorEditor::ArtworkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                                                            float value, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                          static_cast<float> (width), static_cast<float> (height)).reduced (3.0f);
    const float side = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto knobBounds = juce::Rectangle<float> (bounds.getCentreX() - side * 0.5f,
                                                    bounds.getCentreY() - side * 0.5f, side, side);
    const auto centre = knobBounds.getCentre();

    if (knob.isValid())
    {
        // Rotate the supplied ball/knob artwork with the live slider value. The
        // image is embedded in BinaryData, and this transform is display-only;
        // JUCE's rotary slider still handles all mouse and keyboard interaction.
        const float scaleX = side / static_cast<float> (knob.getWidth());
        const float scaleY = side / static_cast<float> (knob.getHeight());
        const float rotation = (startAngle + value * (endAngle - startAngle)) - startAngle;
        const auto transform = juce::AffineTransform::scale (scaleX, scaleY)
                                   .followedBy (juce::AffineTransform::rotation (rotation, centre.x, centre.y));
        g.drawImageTransformed (knob, transform, false);
    }
    else
    {
        g.setColour (juce::Colour (0xff343b43));
        g.fillEllipse (knobBounds);
        g.setColour (accent);
        g.drawEllipse (knobBounds, 1.5f);
    }

    // A crisp position marker preserves rotary readability over busy artwork.
    const float angle = startAngle + value * (endAngle - startAngle);
    const float radius = side * 0.37f;
    juce::Path indicator;
    indicator.startNewSubPath (centre.x, centre.y);
    indicator.lineTo (centre.x + std::sin (angle) * radius, centre.y - std::cos (angle) * radius);
    g.setColour (juce::Colour (0xffecfff9));
    g.strokePath (indicator, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
}

PajakorvaEQAudioProcessorEditor::PajakorvaEQAudioProcessorEditor (PajakorvaEQAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    background = loadEmbeddedImage (BinaryData::plugin_background_jpg, BinaryData::plugin_background_jpgSize);
    logo = loadEmbeddedImage (BinaryData::plugin_logo_jpg, BinaryData::plugin_logo_jpgSize);
    knobImage = loadEmbeddedImage (BinaryData::knob_jpg, BinaryData::knob_jpgSize);
    artworkLookAndFeel = std::make_unique<ArtworkLookAndFeel> (knobImage);
    analyzer = std::make_unique<Analyzer> (processor);
    addAndMakeVisible (*analyzer);

    for (int band = 0; band < bandCount; ++band)
    {
        const auto number = juce::String (band + 1);
        bandLabels[static_cast<size_t> (band)] = std::make_unique<juce::Label>();
        auto& title = *bandLabels[static_cast<size_t> (band)];
        title.setText ("BAND " + number, juce::dontSendNotification);
        title.setJustificationType (juce::Justification::centred);
        title.setColour (juce::Label::textColourId, accent);
        title.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        addAndMakeVisible (title);

        enableButtons[static_cast<size_t> (band)] = std::make_unique<juce::ToggleButton> ("ON");
        auto& button = *enableButtons[static_cast<size_t> (band)];
        button.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        button.setColour (juce::ToggleButton::tickColourId, accent);
        addAndMakeVisible (button);
        buttonAttachments[static_cast<size_t> (band)] =
            std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                processor.parameters, "band" + number + "On", button);

        const std::array<juce::String, 3> ids { "band" + number + "Freq", "band" + number + "Gain", "band" + number + "Q" };
        const std::array<juce::String, 3> labels { "FREQ", "GAIN", "Q" };
        for (int control = 0; control < 3; ++control)
        {
            const int index = band * 3 + control;
            sliders[static_cast<size_t> (index)] = std::make_unique<juce::Slider>();
            auto& slider = *sliders[static_cast<size_t> (index)];
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setLookAndFeel (artworkLookAndFeel.get());
            slider.setName (labels[static_cast<size_t> (control)]);
            slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                        juce::MathConstants<float>::pi * 2.75f, true);
            addAndMakeVisible (slider);
            sliderAttachments[static_cast<size_t> (index)] =
                std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                    processor.parameters, ids[static_cast<size_t> (control)], slider);

            valueLabels[static_cast<size_t> (index)] = std::make_unique<juce::Label>();
            auto& value = *valueLabels[static_cast<size_t> (index)];
            value.setText (labels[static_cast<size_t> (control)], juce::dontSendNotification);
            value.setJustificationType (juce::Justification::centred);
            value.setColour (juce::Label::textColourId, muted);
            value.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
            addAndMakeVisible (value);
        }
    }
    setSize (1320, 820);
    startTimerHz (24);
}

PajakorvaEQAudioProcessorEditor::~PajakorvaEQAudioProcessorEditor()
{
    stopTimer();
    for (auto& slider : sliders)
        if (slider != nullptr)
            slider->setLookAndFeel (nullptr);
}

juce::String PajakorvaEQAudioProcessorEditor::formatFrequency (float frequency)
{
    if (frequency >= 1000.0f)
        return juce::String (frequency / 1000.0f, frequency >= 10000.0f ? 1 : 2) + "k";
    return juce::String (juce::roundToInt (frequency));
}

void PajakorvaEQAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (background.isValid())
    {
        const auto source = background.getBounds().toFloat();
        const auto destination = getLocalBounds().toFloat();
        const float scale = juce::jmax (destination.getWidth() / source.getWidth(),
                                        destination.getHeight() / source.getHeight());
        const float cropWidth = destination.getWidth() / scale;
        const float cropHeight = destination.getHeight() / scale;
        const juce::Rectangle<float> crop (source.getCentreX() - cropWidth * 0.5f,
                                           source.getCentreY() - cropHeight * 0.5f, cropWidth, cropHeight);
        g.drawImage (background, destination, crop);
    }
    else
        g.fillAll (ink);
    g.fillAll (juce::Colour (0xd80b1014));

    g.setColour (juce::Colour (0xe611151a));
    g.fillRoundedRectangle (20.0f, 18.0f, static_cast<float> (getWidth() - 40), 76.0f, 12.0f);
    if (logo.isValid())
        g.drawImageWithin (logo, 36, 24, 230, 64,
                           juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("PAJAKORVA EQ", 285, 28, 330, 30, juce::Justification::centredLeft);
    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("8-BAND PARAMETRIC  /  REALTIME SPECTRUM", 286, 59, 420, 18,
                juce::Justification::centredLeft);
    g.setColour (muted);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("VST3  •  STEREO", getWidth() - 190, 46, 150, 20, juce::Justification::centredRight);

    g.setColour (juce::Colour (0xd912171c));
    g.fillRoundedRectangle (20.0f, 108.0f, static_cast<float> (getWidth() - 40), 382.0f, 12.0f);
    g.setColour (accent.withAlpha (0.65f));
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("SPECTRUM  /  PRE-EQ", 38, 116, 240, 20, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xb90a0e12));
    g.fillRoundedRectangle (20.0f, 506.0f, static_cast<float> (getWidth() - 40), 294.0f, 12.0f);
}

void PajakorvaEQAudioProcessorEditor::resized()
{
    analyzer->setBounds (36, 143, getWidth() - 72, 330);
    const int left = 28;
    const int columnWidth = (getWidth() - left * 2) / bandCount;
    constexpr int knobSize = 64;
    for (int band = 0; band < bandCount; ++band)
    {
        const int x = left + band * columnWidth;
        bandLabels[static_cast<size_t> (band)]->setBounds (x, 520, columnWidth, 22);
        enableButtons[static_cast<size_t> (band)]->setBounds (x + (columnWidth - 60) / 2, 544, 60, 22);
        for (int control = 0; control < 3; ++control)
        {
            const int index = band * 3 + control;
            const int centerX = x + columnWidth / 2;
            const int y = control == 0 ? 572 : (control == 1 ? 657 : 742);
            sliders[static_cast<size_t> (index)]->setBounds (centerX - knobSize / 2, y, knobSize, knobSize);
            valueLabels[static_cast<size_t> (index)]->setBounds (x + 3, y + knobSize - 1, columnWidth - 6, 18);
        }
    }
}

void PajakorvaEQAudioProcessorEditor::timerCallback()
{
    for (int band = 0; band < bandCount; ++band)
    {
        const int index = band * 3;
        valueLabels[static_cast<size_t> (index)]->setText (
            formatFrequency (static_cast<float> (sliders[static_cast<size_t> (index)]->getValue())), juce::dontSendNotification);
        valueLabels[static_cast<size_t> (index + 1)]->setText (
            juce::String (sliders[static_cast<size_t> (index + 1)]->getValue(), 1) + " dB", juce::dontSendNotification);
        valueLabels[static_cast<size_t> (index + 2)]->setText (
            "Q " + juce::String (sliders[static_cast<size_t> (index + 2)]->getValue(), 2), juce::dontSendNotification);
    }
    analyzer->repaint();
}

void PajakorvaEQAudioProcessorEditor::Analyzer::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (2.0f);
    const float left = area.getX() + 42.0f;
    const float right = area.getRight() - 12.0f;
    const float top = area.getY() + 16.0f;
    const float bottom = area.getBottom() - 28.0f;
    const float width = right - left;
    const float height = bottom - top;
    g.setColour (juce::Colour (0x8d070a0d));
    g.fillRoundedRectangle (area, 8.0f);

    for (int db = -18; db <= 18; db += 6)
    {
        const float y = bottom - (static_cast<float> (db + 18) / 36.0f) * height;
        g.setColour (db == 0 ? juce::Colour (0x6cffffff) : juce::Colour (0x28ffffff));
        g.drawHorizontalLine (juce::roundToInt (y), left, right);
        g.setColour (muted.withAlpha (0.75f));
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        g.drawText (juce::String (db), 4, juce::roundToInt (y) - 7, 32, 14,
                    juce::Justification::centredRight);
    }
    const std::array<float, 10> frequencies { 20.0f, 30.0f, 50.0f, 100.0f, 200.0f,
                                               500.0f, 1000.0f, 5000.0f, 10000.0f, 20000.0f };
    for (auto frequency : frequencies)
    {
        const float x = left + std::log (frequency / 20.0f) / std::log (1000.0f) * width;
        g.setColour (juce::Colour (0x26ffffff));
        g.drawVerticalLine (juce::roundToInt (x), top, bottom);
        g.setColour (muted.withAlpha (0.8f));
        g.setFont (juce::Font (juce::FontOptions (9.0f)));
        const auto label = frequency >= 1000.0f ? juce::String (frequency / 1000.0f, 0) + "k"
                                                : juce::String (static_cast<int> (frequency));
        g.drawText (label, juce::roundToInt (x) - 22, juce::roundToInt (bottom + 7.0f), 44, 14,
                    juce::Justification::centred);
    }

    if (processor.copyAnalyzerSamples (samples.data(), fftSize))
    {
        std::fill (fftData.begin(), fftData.end(), 0.0f);
        std::copy (samples.begin(), samples.end(), fftData.begin());
        window.multiplyWithWindowingTable (fftData.data(), fftSize);
        fft.performFrequencyOnlyForwardTransform (fftData.data());
        juce::Path spectrum;
        bool started = false;
        for (int x = 0; x < juce::roundToInt (width); ++x)
        {
            const float normalized = static_cast<float> (x) / juce::jmax (1.0f, width - 1.0f);
            const float frequency = 20.0f * std::pow (1000.0f, normalized);
            const int bin = juce::jlimit (1, fftSize / 2 - 1,
                juce::roundToInt (frequency * fftSize / 44100.0f));
            const float magnitude = fftData[static_cast<size_t> (bin)];
            const float dbValue = juce::jlimit (-72.0f, 0.0f,
                juce::Decibels::gainToDecibels (magnitude / static_cast<float> (fftSize) * 5.0f, -72.0f));
            const float y = bottom - (dbValue + 72.0f) / 72.0f * height;
            if (! started)
            {
                spectrum.startNewSubPath (left + static_cast<float> (x), y);
                started = true;
            }
            else
                spectrum.lineTo (left + static_cast<float> (x), y);
        }
        g.setColour (accent.withAlpha (0.16f));
        auto fill = spectrum;
        fill.lineTo (right, bottom);
        fill.lineTo (left, bottom);
        fill.closeSubPath();
        g.fillPath (fill);
        g.setColour (accent.withAlpha (0.9f));
        g.strokePath (spectrum, juce::PathStrokeType (1.5f));
    }

    juce::Path response;
    for (int x = 0; x <= juce::roundToInt (width); ++x)
    {
        const float normalized = static_cast<float> (x) / juce::jmax (1.0f, width);
        const float frequency = 20.0f * std::pow (1000.0f, normalized);
        float totalDb = 0.0f;
        for (int band = 0; band < bandCount; ++band)
        {
            const auto number = juce::String (band + 1);
            if (processor.parameters.getRawParameterValue ("band" + number + "On")->load() < 0.5f)
                continue;
            const float centre = processor.parameters.getRawParameterValue ("band" + number + "Freq")->load();
            const float gain = processor.parameters.getRawParameterValue ("band" + number + "Gain")->load();
            const float q = processor.parameters.getRawParameterValue ("band" + number + "Q")->load();
            const float distance = std::log (frequency / centre) * q;
            totalDb += gain * std::exp (-0.5f * distance * distance);
        }
        totalDb = juce::jlimit (-18.0f, 18.0f, totalDb);
        const float y = bottom - (totalDb + 18.0f) / 36.0f * height;
        if (x == 0)
            response.startNewSubPath (left, y);
        else
            response.lineTo (left + static_cast<float> (x), y);
    }
    g.setColour (juce::Colour (0xffffbd72));
    g.strokePath (response, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
}
