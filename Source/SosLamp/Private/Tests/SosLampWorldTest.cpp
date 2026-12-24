#if WITH_DEV_AUTOMATION_TESTS

#include "SosLampActor.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"

namespace
{
	UPointLightComponent* SpawnTestLamp(FAutomationTestBase& Test, FTestWorldWrapper& World)
	{
		if (!Test.TestTrue(TEXT("A temporary game world can be created"), World.CreateTestWorld(EWorldType::Game)))
		{
			return nullptr;
		}

		ASosLampActor* Lamp = World.GetTestWorld()->SpawnActor<ASosLampActor>();
		if (!Test.TestNotNull(TEXT("The test lamp spawned"), Lamp))
		{
			return nullptr;
		}

		UPointLightComponent* Light = Lamp->FindComponentByClass<UPointLightComponent>();
		Test.TestNotNull(TEXT("The test lamp has a point light"), Light);
		return Light;
	}
}

#if WITH_EDITOR
// Spawn the real actor in an empty game world and check the transition caused by BeginPlay.
// The world wrapper owns teardown, so the test never has to open or save a level.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSosLampBeginPlayTest,
	"AITW_Test.Editor.World.LampBeginsPulse",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSosLampBeginPlayTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	const UPointLightComponent* Light = SpawnTestLamp(*this, World);
	return Light
		&& TestFalse(TEXT("The signal light starts off before BeginPlay"), Light->IsVisible())
		&& TestTrue(TEXT("The test world enters play"), World.BeginPlayInTestWorld())
		&& TestTrue(TEXT("BeginPlay turns on the first pulse"), Light->IsVisible());
}
#endif

// Drive the world's clock directly and observe the component through the first pulse, gap, and next pulse.
// This exercises the real actor and TimerManager with no wall-clock waits, in Editor or Game.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSosLampTimerTest,
	"AITW_Test.Shared.World.LampTimerAdvances",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSosLampTimerTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper World;
	const UPointLightComponent* Light = SpawnTestLamp(*this, World);
	if (!Light || !TestTrue(TEXT("The test world enters play"), World.BeginPlayInTestWorld()))
	{
		return false;
	}

	// The timer registered by BeginPlay is activated on the first world tick.
	World.TickTestWorld(0.01f);
	World.TickTestWorld(0.10f);
	if (!TestTrue(TEXT("The light stays on halfway through the first pulse"), Light->IsVisible()))
	{
		return false;
	}

	World.TickTestWorld(0.12f);
	if (!TestFalse(TEXT("The light goes off in the first gap"), Light->IsVisible()))
	{
		return false;
	}

	// Step past the gap's expiry instead of landing on the exact timer boundary.
	World.TickTestWorld(0.23f);
	return TestTrue(TEXT("The light comes back on for the second pulse"), Light->IsVisible());
}

#endif
