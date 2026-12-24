#pragma once

#include "CoreTypes.h"
#include "GameFramework/Actor.h"
#include "Math/Vector.h"
#include "FlyOrbActor.generated.h"

class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class FLYORB_API AFlyOrbActor : public AActor
{
	GENERATED_BODY()

public:
	AFlyOrbActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;

private:
	bool ChooseFlightTarget();

	UPROPERTY(VisibleAnywhere, Category = "Fly Orb")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, Category = "Fly Orb")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	// Use a mesh with a 100 cm diameter. The component displays it at quarter scale.
	UPROPERTY(EditDefaultsOnly, Category = "Fly Orb|Appearance")
	TObjectPtr<UStaticMesh> OrbMesh;

	UPROPERTY(EditAnywhere, Category = "Fly Orb|Flight", meta = (ClampMin = "100", Units = "cm"))
	float FlightRadius = 650.0f;

	UPROPERTY(EditAnywhere, Category = "Fly Orb|Flight", meta = (ClampMin = "0", Units = "cm"))
	float VerticalRange = 140.0f;

	UPROPERTY(EditAnywhere, Category = "Fly Orb|Flight", meta = (ClampMin = "1", Units = "cm/s"))
	float FlightSpeed = 300.0f;

	FVector HomeLocation = FVector::ZeroVector;
	FVector FlightTarget = FVector::ZeroVector;
	float CurrentSpeed = 0.0f;
	float HoverTimeRemaining = 0.0f;
	bool bHasFlightTarget = false;
};
