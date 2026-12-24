#include "ColorCubeMath.h"

#include "Math/UnrealMathUtility.h"

float ColorCubeMath::PickNextHue(float CurrentHue)
{
	const float HueOffset = FMath::FRandRange(60.0f, 300.0f);
	return FMath::Fmod(CurrentHue + HueOffset, 360.0f);
}
