#pragma once

#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "ColorCubeActor.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class COLORCUBE_API AColorCubeActor : public AActor
{
	GENERATED_BODY()

public:
	AColorCubeActor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ChangeColor();

	UPROPERTY(VisibleAnywhere, Category = "Color Cube")
	TObjectPtr<UStaticMeshComponent> CubeMesh;

	UPROPERTY(EditAnywhere, Category = "Color Cube", meta = (ClampMin = "0.01", Units = "s"))
	float ColorChangeInterval = 1.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CubeMaterial;

	FTimerHandle ColorChangeTimer;
	float CurrentHue = 0.0f;
};
