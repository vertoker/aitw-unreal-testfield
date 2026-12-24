#pragma once

#include "CoreTypes.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "SosLampActor.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

UCLASS()
class SOSLAMP_API ASosLampActor : public AActor
{
	GENERATED_BODY()

public:
	ASosLampActor();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AdvanceSignal();

	UPROPERTY(VisibleAnywhere, Category = "SOS Lamp")
	TObjectPtr<UStaticMeshComponent> LampStand;

	UPROPERTY(VisibleAnywhere, Category = "SOS Lamp")
	TObjectPtr<UStaticMeshComponent> Bulb;

	UPROPERTY(VisibleAnywhere, Category = "SOS Lamp")
	TObjectPtr<UPointLightComponent> Light;

	FTimerHandle SignalTimer;
	int32 NextPulseIndex = 0;
};
