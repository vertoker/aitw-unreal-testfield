#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "DelegateTimerDemoStation.generated.h"

class UTextRenderComponent;

UCLASS()
class UDelegateTimerDemoSource final : public UActorComponent
{
	GENERATED_BODY()

public:
	DECLARE_EVENT_TwoParams(UDelegateTimerDemoSource, FOnStateChanged, bool /* bPulseActive */, int32 /* EventsSent */);
	FOnStateChanged& OnStateChanged() { return StateChanged; }
	FString DescribeTimers() const;

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void BeginPulse();
	void EndPulse();

	FTimerHandle RepeatTimer;
	FTimerHandle PulseTimer;
	FOnStateChanged StateChanged;
	int32 EventsSent = 0;
};

UCLASS()
class ADelegateTimerDemoStation final : public AActor
{
	GENERATED_BODY()

public:
	ADelegateTimerDemoStation();
	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleStateChanged(bool bPulseActive, int32 EventsSent);
	void SetStateReadout(bool bPulseActive, int32 EventsSent) const;
	void UpdateTimerReadout() const;

	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<UDelegateTimerDemoSource> Source;

	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<UTextRenderComponent> TimerReadout;

	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<UTextRenderComponent> StateReadout;

	FDelegateHandle StateSubscription;
	int32 EventsReceived = 0;
};
