#if WITH_DEV_AUTOMATION_TESTS

#include "ColorCubeActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Tests/AutomationCommon.h"
#include "UObject/Package.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Tests/AutomationEditorCommon.h"
#endif

namespace
{
	constexpr TCHAR MainLevelPackage[] = TEXT("/Game/AITW_Test/MainLevel");
	const FName CubeColorParameter(TEXT("CubeColor"));

	bool OpenTestMap(FAutomationTestBase& Test)
	{
#if WITH_EDITOR
		if (GIsEditor && GEditor->PlayWorld)
		{
			Test.AddError(TEXT("Stop the existing PIE session before running this map test."));
			return false;
		}
#endif
		return Test.TestTrue(TEXT("MainLevel is available"), FPackageName::DoesPackageExist(MainLevelPackage))
			&& Test.TestTrue(TEXT("MainLevel can be opened for play"), AutomationOpenMap(MainLevelPackage));
	}

	void QueuePIECleanup()
	{
#if WITH_EDITOR
		if (GIsEditor)
		{
			ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
		}
#endif
	}

	UWorld* GetMainLevelWorld(FAutomationTestBase& Test)
	{
		UWorld* World = AutomationCommon::GetAnyGameWorld();
		if (!Test.TestNotNull(TEXT("The game world is available"), World))
		{
			return nullptr;
		}

		const FString MapPackage = UWorld::StripPIEPrefixFromPackageName(World->GetPackage()->GetName(), World->StreamingLevelsPrefix);
		if (!Test.TestEqual(TEXT("The active play map is MainLevel"), MapPackage, FString(MainLevelPackage))
			|| !Test.TestTrue(TEXT("MainLevel has begun play"), World->HasBegunPlay()))
		{
			return nullptr;
		}
		return World;
	}
}

#if WITH_EDITOR
// Let AutomationOpenMap start PIE and wait for startup before checking the local player.
// Possession on the real map covers GameMode and PlayerStart setup, with PIE cleanup queued afterward.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMainLevelSpawnsPlayerTest,
	"AITW_Test.Editor.Map.MainLevelSpawnsPlayer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FMainLevelSpawnsPlayerTest::RunTest(const FString& Parameters)
{
	if (!OpenTestMap(*this))
	{
		return false;
	}

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this]()
	{
		if (const UWorld* World = GetMainLevelWorld(*this))
		{
			if (TestTrue(TEXT("MainLevel is running in PIE"), World->WorldType == EWorldType::PIE))
			{
				const APlayerController* Player = World->GetFirstPlayerController();
				if (TestNotNull(TEXT("The local player has a controller"), Player))
				{
					const APawn* Pawn = Player->GetPawn();
					TestNotNull(TEXT("The controller possesses a pawn"), Pawn);
				}
			}
		}
		return true;
	}));
	QueuePIECleanup();
	return true;
}
#endif

// Observe the placed cube's material while MainLevel ticks normally, in PIE or a cooked game.
// Poll its public material parameter with a deadline so a missing timer fails the test instead of hanging it.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FMainLevelCubeChangesColorTest,
	"AITW_Test.Shared.Map.MainLevelCubeChangesColor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FMainLevelCubeChangesColorTest::RunTest(const FString& Parameters)
{
	if (!OpenTestMap(*this))
	{
		return false;
	}

	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand(
		[this, Material = TWeakObjectPtr<UMaterialInstanceDynamic>(), InitialColor = FLinearColor::Black, Deadline = 0.0]() mutable
	{
		if (Deadline == 0.0)
		{
			UWorld* World = GetMainLevelWorld(*this);
			if (!World)
			{
				return true;
			}

			TActorIterator<AColorCubeActor> Cube(World);
			if (!TestTrue(TEXT("MainLevel contains a ColorCube actor"), static_cast<bool>(Cube)))
			{
				return true;
			}

			const UStaticMeshComponent* Mesh = Cube->FindComponentByClass<UStaticMeshComponent>();
			Material = Mesh ? Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0)) : nullptr;
			if (!TestNotNull(TEXT("The placed cube has a dynamic material"), Material.Get())
				|| !TestTrue(TEXT("The material exposes CubeColor"), Material->GetVectorParameterValue(CubeColorParameter, InitialColor)))
			{
				return true;
			}

			Deadline = FPlatformTime::Seconds() + 10.0;
			return false;
		}

		FLinearColor CurrentColor;
		if (!TestTrue(TEXT("The cube material is still readable"), Material.IsValid()
			&& Material->GetVectorParameterValue(CubeColorParameter, CurrentColor)))
		{
			return true;
		}
		if (!CurrentColor.Equals(InitialColor))
		{
			return true;
		}
		if (FPlatformTime::Seconds() >= Deadline)
		{
			AddError(TEXT("The placed cube did not change CubeColor within 10 seconds."));
			return true;
		}
		return false;
	}));
	QueuePIECleanup();
	return true;
}

#endif
