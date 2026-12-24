#include "ColorCubeActor.h"

#include "ColorCubeMath.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

namespace
{
	const FName CubeColorParameter(TEXT("CubeColor"));
}

AColorCubeActor::AColorCubeActor()
{
	PrimaryActorTick.bCanEverTick = false;

	CubeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CubeMesh"));
	SetRootComponent(CubeMesh);
}

void AColorCubeActor::BeginPlay()
{
	Super::BeginPlay();

	CubeMaterial = CubeMesh->CreateDynamicMaterialInstance(0);
	if (CubeMaterial)
	{
		GetWorldTimerManager().SetTimer(ColorChangeTimer, this, &AColorCubeActor::ChangeColor, ColorChangeInterval, true);
	}
}

void AColorCubeActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ColorChangeTimer);
	Super::EndPlay(EndPlayReason);
}

void AColorCubeActor::ChangeColor()
{
	CurrentHue = ColorCubeMath::PickNextHue(CurrentHue);
	const FLinearColor HueColor(CurrentHue, 0.85f, 0.85f);
	CubeMaterial->SetVectorParameterValue(CubeColorParameter, HueColor.HSVToLinearRGB());
}
