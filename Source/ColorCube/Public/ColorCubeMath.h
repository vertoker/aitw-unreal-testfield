#pragma once

#include "CoreTypes.h"

namespace ColorCubeMath
{
	// Given a hue in [0, 360), returns another hue at least 60 degrees away on the color wheel.
	COLORCUBE_API float PickNextHue(float CurrentHue);
}
