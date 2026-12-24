#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "ColorCubeMath.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FColorCubeHueWrapsTest,
	"AITW_Test.ColorCube.Hue.WrapsIntoRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FColorCubeHueWrapsTest::RunTest(const FString& Parameters)
{
	// Every allowed offset crosses 360 degrees from this starting hue.
	const float NextHue = ColorCubeMath::PickNextHue(359.0f);
	return TestTrue(
		FString::Printf(TEXT("Wrapped hue is in [0, 360) (got %.4f)"), NextHue),
		NextHue >= 0.0f && NextHue < 360.0f);
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FColorCubeHueDistanceTest,
	"AITW_Test.ColorCube.Hue.MovesAtLeast60Degrees",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FColorCubeHueDistanceTest::RunTest(const FString& Parameters)
{
	for (float CurrentHue = 0.0f; CurrentHue < 360.0f; CurrentHue += 30.0f)
	{
		const float NextHue = ColorCubeMath::PickNextHue(CurrentHue);
		const float Distance = FMath::Abs(FMath::FindDeltaAngleDegrees(CurrentHue, NextHue));
		if (!TestTrue(
			FString::Printf(TEXT("Hue %.4f to %.4f is at least 60 degrees apart (got %.4f)"), CurrentHue, NextHue, Distance),
			Distance >= 60.0f - UE_KINDA_SMALL_NUMBER))
		{
			return false;
		}
	}

	return true;
}

#endif
