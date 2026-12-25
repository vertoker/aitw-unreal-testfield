#pragma once

#include "Async/Future.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "AsyncDemoStation.generated.h"

class UTextRenderComponent;
struct FAsyncDemoCancellation;

UENUM()
enum class EAsyncDemoMode : uint8
{
	TaskChain,
	ThreadPoolFuture,
	PacedChunks
};

UCLASS()
class AITW_TEST_API AAsyncDemoStation : public AActor
{
	GENERATED_BODY()

public:
	AAsyncDemoStation();

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FWorkerResult
	{
		int32 Value = 0;
		uint32 ThreadId = 0;
	};

	void StartTaskChain();
	void StartFuture();
	void PollFuture();
	void DispatchChunk();
	void ApplyChunk(const FWorkerResult& Chunk);
	bool CanApply(const FAsyncDemoCancellation& Run) const;
	void ApplyResult(const FString& Result, uint32 WorkerThreadId);
	void SetStatus(const FString& Status, FColor Color);

	UPROPERTY(EditAnywhere, Category = "Async Demo")
	EAsyncDemoMode Mode = EAsyncDemoMode::TaskChain;

	UPROPERTY(VisibleAnywhere, Category = "Async Demo")
	TObjectPtr<UTextRenderComponent> Title;

	UPROPERTY(VisibleAnywhere, Category = "Async Demo")
	TObjectPtr<UTextRenderComponent> Description;

	UPROPERTY(VisibleAnywhere, Category = "Async Demo")
	TObjectPtr<UTextRenderComponent> Readout;

	// Эти поля принадлежат Game Thread. Worker получает свою копию указателя на токен.
	TSharedPtr<FAsyncDemoCancellation, ESPMode::ThreadSafe> ActiveRun;
	TFuture<FWorkerResult> PendingFuture;
	FTimerHandle StepTimer;
	int32 ChunksApplied = 0;
	int32 SamplesAboveThreshold = 0;
};
