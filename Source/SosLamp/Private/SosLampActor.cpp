#include "SosLampActor.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Math/Color.h"
#include "Math/Vector.h"
#include "UObject/ConstructorHelpers.h"

import SosLamp.Pattern;

ASosLampActor::ASosLampActor()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> StandMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> BulbMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));

	USceneComponent* LampRoot = CreateDefaultSubobject<USceneComponent>(TEXT("LampRoot"));
	SetRootComponent(LampRoot);

	LampStand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LampStand"));
	LampStand->SetupAttachment(LampRoot);
	LampStand->SetStaticMesh(StandMesh.Object);
	LampStand->SetRelativeLocation(FVector(0, 0, 40));
	LampStand->SetRelativeScale3D(FVector(0.16, 0.16, 0.8));
	LampStand->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Bulb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bulb"));
	Bulb->SetupAttachment(LampRoot);
	Bulb->SetStaticMesh(BulbMesh.Object);
	Bulb->SetRelativeLocation(FVector(0, 0, 92));
	Bulb->SetRelativeScale3D(FVector(0.26));
	Bulb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bulb->SetCastShadow(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("SignalLight"));
	Light->SetupAttachment(LampRoot);
	Light->SetRelativeLocation(FVector(0, 0, 108));
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetLightColor(FLinearColor(1.0f, 0.55f, 0.18f));
	Light->SetIntensity(4500.0f);
	Light->SetAttenuationRadius(400.0f);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);
}

void ASosLampActor::BeginPlay()
{
	Super::BeginPlay();
	AdvanceSignal();
}

void ASosLampActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SignalTimer);
	Super::EndPlay(EndPlayReason);
}

void ASosLampActor::AdvanceSignal()
{
	constexpr float SecondsPerUnit = 0.2f;
	const SosLampPattern::FPulse Pulse = SosLampPattern::GetPulse(NextPulseIndex);
	NextPulseIndex = (NextPulseIndex + 1) % SosLampPattern::GetPulseCount();

	Light->SetVisibility(Pulse.bLightOn);
	Bulb->SetVisibility(Pulse.bLightOn);
	GetWorldTimerManager().SetTimer(SignalTimer, this, &ASosLampActor::AdvanceSignal, Pulse.Units * SecondsPerUnit, false);
}
