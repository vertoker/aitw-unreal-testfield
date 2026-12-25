#include "AITWQACheats.h"

#include "Engine/StaticMesh.h"

#if UE_BUILD_DEVELOPMENT && UE_WITH_CHEAT_MANAGER
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogAITWQA, Log, All);
#endif

UAITWQACheats::UAITWQACheats()
{
#if UE_BUILD_DEVELOPMENT && UE_WITH_CHEAT_MANAGER
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
#endif
}

void UAITWQACheats::QASpawnCube()
{
#if UE_BUILD_DEVELOPMENT && UE_WITH_CHEAT_MANAGER
	APlayerController* Player = GetPlayerController();
	UWorld* World = GetWorld();
	if (!World || !World->IsGameWorld() || !World->HasBegunPlay() ||
		World->GetNetMode() != NM_Standalone || !Player || !Player->IsLocalPlayerController())
	{
		UE_LOG(LogAITWQA, Warning, TEXT("QASpawnCube requires a local player in a running single-player world."));
		return;
	}

	if (!CubeMesh)
	{
		UE_LOG(LogAITWQA, Warning, TEXT("QASpawnCube could not load the cube mesh."));
		return;
	}

	constexpr double CubeScale = 0.5;
	constexpr double TraceDistance = 5000.0;
	constexpr double AirSpawnDistance = 500.0;
	constexpr double SurfaceGap = 2.0;
	const FName PhysicsProfile(TEXT("PhysicsActor"));

	FVector ViewLocation;
	FRotator ViewRotation;
	Player->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector Direction = ViewRotation.Vector();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(QASpawnCube));
	QueryParams.AddIgnoredActor(Player->GetPawn());
	QueryParams.AddIgnoredActor(Player->GetViewTarget());

	const FCollisionShape Shape = FCollisionShape::MakeBox(CubeMesh->GetBounds().BoxExtent * CubeScale);
	FHitResult Hit;
	const bool bHit = World->SweepSingleByProfile(Hit, ViewLocation, ViewLocation + Direction * TraceDistance,
		FQuat::Identity, PhysicsProfile, Shape, QueryParams);
	if (Hit.bStartPenetrating || (bHit && Hit.Distance <= SurfaceGap))
	{
		UE_LOG(LogAITWQA, Warning, TEXT("QASpawnCube: not enough room near the camera."));
		return;
	}

	const FVector SpawnLocation = bHit ? Hit.Location - Direction * SurfaceGap
		: ViewLocation + Direction * AirSpawnDistance;
	const FTransform SpawnTransform(FQuat::Identity, SpawnLocation, FVector(CubeScale));

	FActorSpawnParameters SpawnParams;
	SpawnParams.Name = TEXT("QAPhysicsCube");
	SpawnParams.NameMode = FActorSpawnParameters::ESpawnActorNameMode::Requested;
	SpawnParams.ObjectFlags |= RF_Transient;
	SpawnParams.bDeferConstruction = true;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;

	AStaticMeshActor* Cube = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), SpawnTransform, SpawnParams);
	if (!Cube)
	{
		UE_LOG(LogAITWQA, Warning, TEXT("QASpawnCube could not spawn an actor in %s."), *World->GetPathName());
		return;
	}

	UStaticMeshComponent* Mesh = Cube->GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(CubeMesh);
	Mesh->SetCollisionProfileName(PhysicsProfile);
	Cube->FinishSpawning(SpawnTransform);
	if (!IsValid(Cube))
	{
		UE_LOG(LogAITWQA, Warning, TEXT("QASpawnCube: the spawn location is blocked."));
		return;
	}

	Mesh->SetSimulatePhysics(true);
	UE_LOG(LogAITWQA, Display, TEXT("QASpawnCube: %s in %s at %s (physics=%s)."),
		*Cube->GetName(), *Cube->GetWorld()->GetPathName(), *Cube->GetActorLocation().ToCompactString(),
		Mesh->IsSimulatingPhysics() ? TEXT("on") : TEXT("off"));
#endif
}
