#pragma once

#include "Wavetable.h"

namespace wavesketch
{

enum class BasicShape
{
    sine,
    triangle,
    saw,
    square
};

// Generates one period of a basic shape. They all start at 0 going up,
// except the square, which starts straight at the top.
WaveformData makeBasicShape (BasicShape shape);

} // namespace wavesketch
