#if WITH_DEV_AUTOMATION_TESTS

#include "ColorCubeMath.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/AutomationTest.h"

#if WITH_EDITOR
// Check the public hue contract directly, without a world or an actor.
// Assert properties of the random result so the test doesn't depend on a particular seed.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FColorCubeHueContractTest,
	"AITW_Test.Editor.Isolated.HueContract",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FColorCubeHueContractTest::RunTest(const FString& Parameters)
{
	// Every allowed offset crosses 360 degrees from this starting hue.
	const float WrappedHue = ColorCubeMath::PickNextHue(359.0f);
	if (!TestTrue(
		FString::Printf(TEXT("Wrapped hue is in [0, 360) (got %.4f)"), WrappedHue),
		WrappedHue >= 0.0f && WrappedHue < 360.0f))
	{
		return false;
	}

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

// Run a pure C++ check in either process. Starting at zero makes the allowed output interval explicit.
// This also checks that the packaged executable registered a test with no editor or map dependencies.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FColorCubeHueFromRedTest,
	"AITW_Test.Shared.Isolated.HueFromRed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FColorCubeHueFromRedTest::RunTest(const FString& Parameters)
{
	const float NextHue = ColorCubeMath::PickNextHue(0.0f);
	return TestTrue(
		FString::Printf(TEXT("Hue from zero is in [60, 300] (got %.4f)"), NextHue),
		NextHue >= 60.0f && NextHue <= 300.0f);
}

#endif
