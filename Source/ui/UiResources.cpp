#include "UiResources.h"

#include <BinaryData.h>

namespace wavesketch
{

namespace
{
    juce::Image makePaperTexture()
    {
        constexpr int size = 160;
        constexpr float twoPi = juce::MathConstants<float>::twoPi;

        // Image « logicielle » : de simples pixels en mémoire, sans ressource graphique Windows.
        juce::Image image (juce::Image::ARGB, size, size, true, juce::SoftwareImageType());
        juce::Random random (424242);

        {
            juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);

            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x)
                {
                    // Grain : quelques pixels un peu plus sombres ou plus clairs que le papier.
                    const float grain = random.nextFloat();
                    if (grain < 0.18f)
                        data.setPixelColour (x, y, juce::Colour (0x00000000).withAlpha (0.025f + 0.03f * random.nextFloat()));
                    else if (grain > 0.9f)
                        data.setPixelColour (x, y, juce::Colours::white.withAlpha (0.25f * random.nextFloat()));
                }
        }

        // Quelques fibres très discrètes.
        juce::Graphics g (image);
        for (int i = 0; i < 14; ++i)
        {
            const juce::Point<float> start (random.nextFloat() * size, random.nextFloat() * size);
            const float angle = random.nextFloat() * twoPi;
            const float length = 6.0f + random.nextFloat() * 14.0f;
            g.setColour (juce::Colour (0x00000000).withAlpha (0.035f));
            g.drawLine ({ start, start.getPointOnCircumference (length, angle) }, 0.6f);
        }

        return image;
    }
}

UiResources::UiResources()
    : handTypeface (juce::Typeface::createSystemTypefaceFor (
          BinaryData::WaveSketchHandRegular_ttf, static_cast<size_t> (BinaryData::WaveSketchHandRegular_ttfSize))),
      handSymbolsTypeface (juce::Typeface::createSystemTypefaceFor (
          BinaryData::WaveSketchHand2Regular_ttf, static_cast<size_t> (BinaryData::WaveSketchHand2Regular_ttfSize))),
      paperTexture (makePaperTexture())
{
}

} // namespace wavesketch
