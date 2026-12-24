#include "FlyOrbActor.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Math/UnrealMathUtility.h"

namespace
{
	constexpr float OrbRadius = 12.5f;
	constexpr float ArrivalDistance = 2.0f;
	constexpr float MinimumLegDistance = 70.0f;
	constexpr int32 MaxTargetAttempts = 8;
}

AFlyOrbActor::AFlyOrbActor()
{
	PrimaryActorTick.bCanEverTick = true;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->InitSphereRadius(OrbRadius);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CollisionSphere->SetGenerateOverlapEvents(false);
	CollisionSphere->SetCanEverAffectNavigation(false);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionSphere);
	MeshComponent->SetRelativeScale3D(FVector(0.25));
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetCanEverAffectNavigation(false);
}

void AFlyOrbActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	MeshComponent->SetStaticMesh(OrbMesh.Get());
}

void AFlyOrbActor::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetActorLocation();
	HoverTimeRemaining = FMath::FRandRange(0.05f, 0.25f);
}

void AFlyOrbActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HoverTimeRemaining > 0.0f)
	{
		HoverTimeRemaining -= DeltaSeconds;
		return;
	}

	if (!bHasFlightTarget)
	{
		bHasFlightTarget = ChooseFlightTarget();
		if (!bHasFlightTarget)
		{
			HoverTimeRemaining = 0.15f;
			return;
		}
	}

	const FVector ToTarget = FlightTarget - GetActorLocation();
	const double Distance = ToTarget.Size();
	if (Distance <= ArrivalDistance)
	{
		bHasFlightTarget = false;
		if (FMath::FRand() < 0.3f)
		{
			CurrentSpeed = 0.0f;
			HoverTimeRemaining = FMath::FRandRange(0.12f, 0.38f);
		}
		return;
	}

	const float SpeedScale = FMath::Clamp(static_cast<float>(Distance) / 85.0f, 0.35f, 1.0f);
	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, FlightSpeed * SpeedScale, DeltaSeconds, 8.0f);
	const double Step = FMath::Min(Distance, static_cast<double>(CurrentSpeed * DeltaSeconds));

	FHitResult Hit;
	AddActorWorldOffset(ToTarget * (Step / Distance), true, &Hit);
	if (Hit.bBlockingHit)
	{
		CurrentSpeed = 0.0f;
		bHasFlightTarget = false;
	}
}

bool AFlyOrbActor::ChooseFlightTarget()
{
	const FVector Start = GetActorLocation();
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FlyOrbFlight), false, this);
	const FCollisionResponseParams ResponseParams(CollisionSphere->GetCollisionResponseToChannels());
	// Leave room for contact tolerances when planning away from a surface.
	// Actual movement always sweeps the full collision sphere.
	const float PlanningRadius = FMath::Max(1.0f, CollisionSphere->GetScaledSphereRadius() - 1.0f);
	const FCollisionShape Shape = FCollisionShape::MakeSphere(PlanningRadius);

	for (int32 Attempt = 0; Attempt < MaxTargetAttempts; ++Attempt)
	{
		const float Angle = FMath::FRandRange(0.0f, 2.0f * UE_PI);
		const float Length = FMath::FRandRange(100.0f, 320.0f);
		const FVector Step(FMath::Cos(Angle) * Length, FMath::Sin(Angle) * Length, FMath::FRandRange(-95.0f, 95.0f));
		FVector Offset = (Start - HomeLocation + Step).GetClampedToMaxSize2D(FlightRadius);
		Offset.Z = FMath::Clamp(Offset.Z, -static_cast<double>(VerticalRange), static_cast<double>(VerticalRange));
		const FVector Candidate = HomeLocation + Offset;

		if (FVector::DistSquared(Start, Candidate) < FMath::Square(MinimumLegDistance))
		{
			continue;
		}

		if (!GetWorld()->SweepTestByChannel(Start, Candidate, FQuat::Identity, CollisionSphere->GetCollisionObjectType(), Shape, QueryParams, ResponseParams))
		{
			FlightTarget = Candidate;
			return true;
		}
	}

	return false;
}
