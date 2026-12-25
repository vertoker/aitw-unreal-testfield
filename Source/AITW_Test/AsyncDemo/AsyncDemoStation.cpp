#include "AsyncDemoStation.h"

#include "Async/Async.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTLS.h"
#include "Materials/Material.h"
#include "Math/RandomStream.h"
#include "Tasks/Task.h"
#include "Templates/Atomic.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogAsyncDemo, Log, All);

struct FAsyncDemoCancellation
{
	// ThreadSafe у shared pointer защищает счётчик ссылок. Для самого флага нужен atomic.
	TAtomic<bool> bRequested{false};
};

namespace
{
	constexpr int32 ChainSampleCount = 2048;
	constexpr int32 MedianSampleCount = 1025;
	constexpr int32 SamplesPerChunk = 256;
	constexpr int32 ChunkCount = 16;
	constexpr float ChunkInterval = 0.5f;
	constexpr FColor ReadyColor(125, 226, 255);
	constexpr FColor RunningColor(255, 213, 107);
	constexpr FColor DoneColor(140, 240, 169);

	TArray<int32> GenerateSamples(int32 Seed, int32 Count, const FAsyncDemoCancellation& Run)
	{
		TArray<int32> Samples;
		if (Run.bRequested.Load())
		{
			return Samples;
		}

		// Отдельный генератор и массив на запуск: ни общего состояния, ни UObject.
		FRandomStream Random(Seed);
		Samples.Reserve(Count);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Samples.Add(Random.RandRange(0, 100));
		}
		return Samples;
	}
}

AAsyncDemoStation::AAsyncDemoStation()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterial> UnlitText(TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));

	UStaticMeshComponent* Stand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stand"));
	Stand->SetupAttachment(GetRootComponent());
	Stand->SetStaticMesh(Cube.Object);
	Stand->SetRelativeLocation(FVector(-22, 0, 58));
	Stand->SetRelativeScale3D(FVector(0.38, 0.52, 1.16));
	Stand->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UStaticMeshComponent* Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(GetRootComponent());
	Board->SetStaticMesh(Cube.Object);
	Board->SetRelativeLocation(FVector(0, 0, 140));
	Board->SetRelativeScale3D(FVector(0.08, 2.32, 1.12));
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Title = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Title"));
	Title->SetupAttachment(GetRootComponent());
	Title->SetRelativeLocation(FVector(5, 0, 187));
	Title->SetHorizontalAlignment(EHTA_Center);
	Title->SetVerticalAlignment(EVRTA_TextTop);
	Title->SetTextMaterial(UnlitText.Object);
	Title->SetWorldSize(19.0f);
	Title->SetTextRenderColor(ReadyColor);

	Description = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Description"));
	Description->SetupAttachment(GetRootComponent());
	Description->SetRelativeLocation(FVector(5, 0, 157));
	Description->SetHorizontalAlignment(EHTA_Center);
	Description->SetVerticalAlignment(EVRTA_TextTop);
	Description->SetTextMaterial(UnlitText.Object);
	Description->SetWorldSize(15.0f);

	Readout = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Readout"));
	Readout->SetupAttachment(GetRootComponent());
	Readout->SetRelativeLocation(FVector(5, 0, 119));
	Readout->SetHorizontalAlignment(EHTA_Center);
	Readout->SetVerticalAlignment(EVRTA_TextTop);
	Readout->SetTextMaterial(UnlitText.Object);
	Readout->SetWorldSize(15.0f);
}

void AAsyncDemoStation::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	switch (Mode)
	{
	case EAsyncDemoMode::TaskChain:
		Title->SetText(INVTEXT("01  UE::Tasks"));
		Description->SetText(INVTEXT("Generate -> Mean\nPrerequisite -> Game Thread"));
		break;
	case EAsyncDemoMode::ThreadPoolFuture:
		Title->SetText(INVTEXT("02  Thread Pool"));
		Description->SetText(INVTEXT("Sort -> Median\nTimer checks the future"));
		break;
	case EAsyncDemoMode::PacedChunks:
		Title->SetText(INVTEXT("03  Paced Chunks"));
		Description->SetText(INVTEXT("Count samples above 75\nStop PIE while running"));
		break;
	}

	SetStatus(TEXT("Press Play"), ReadyColor);
}

void AAsyncDemoStation::BeginPlay()
{
	Super::BeginPlay();

	ActiveRun = MakeShared<FAsyncDemoCancellation, ESPMode::ThreadSafe>();
	ChunksApplied = 0;
	SamplesAboveThreshold = 0;
	SetStatus(TEXT("Running..."), RunningColor);

	switch (Mode)
	{
	case EAsyncDemoMode::TaskChain:
		StartTaskChain();
		break;
	case EAsyncDemoMode::ThreadPoolFuture:
		// Разводим запуски по времени: короткая цепочка стартует сразу, сортировка — позже.
		GetWorldTimerManager().SetTimer(StepTimer, this, &ThisClass::StartFuture, 1.0f, false);
		break;
	case EAsyncDemoMode::PacedChunks:
		GetWorldTimerManager().SetTimer(StepTimer, this, &ThisClass::DispatchChunk, ChunkInterval, false);
		break;
	}
}

void AAsyncDemoStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ActiveRun)
	{
		// EndPlay покрывает уничтожение актора, выгрузку его уровня и остановку PIE.
		// Не ждём worker: он закончит короткую порцию или пропустит её по токену.
		ActiveRun->bRequested.Store(true);
		ActiveRun.Reset();
		UE_LOG(LogAsyncDemo, Display, TEXT("%s: canceled in EndPlay (reason=%d, chunks applied=%d)"),
			*GetName(), static_cast<int32>(EndPlayReason), ChunksApplied);
	}
	GetWorldTimerManager().ClearTimer(StepTimer);
	PendingFuture.Reset();

	Super::EndPlay(EndPlayReason);
}

void AAsyncDemoStation::StartTaskChain()
{
	using namespace UE::Tasks;

	const auto Run = ActiveRun.ToSharedRef();
	const TWeakObjectPtr<AAsyncDemoStation> WeakThis(this);

	auto Generate = Launch(UE_SOURCE_LOCATION, [Run]
	{
		return GenerateSamples(31, ChainSampleCount, *Run);
	}, ETaskPriority::BackgroundNormal);

	// Prerequisites ставит Mean в очередь только после Generate. GetResult здесь уже готов.
	auto Mean = Launch(UE_SOURCE_LOCATION, [Run, Generate]() mutable
	{
		if (Run->bRequested.Load())
		{
			return FWorkerResult{};
		}
		int32 Sum = 0;
		for (const int32 Sample : Generate.GetResult())
		{
			Sum += Sample;
		}
		return FWorkerResult{Sum, FPlatformTLS::GetCurrentThreadId()};
	}, Prerequisites(Generate), ETaskPriority::BackgroundNormal);

	// Именованный поток у последней задачи: только здесь разрешено раскрыть слабую ссылку.
	Launch(UE_SOURCE_LOCATION, [Run, WeakThis, Mean]() mutable
	{
		if (AAsyncDemoStation* Station = WeakThis.Get(); Station && Station->CanApply(*Run))
		{
			const FWorkerResult& Result = Mean.GetResult();
			Station->ApplyResult(FString::Printf(TEXT("Mean: %.2f"),
				static_cast<double>(Result.Value) / ChainSampleCount), Result.ThreadId);
		}
	}, Prerequisites(Mean), ETaskPriority::Normal, EExtendedTaskPriority::GameThreadNormalPri);
}

void AAsyncDemoStation::StartFuture()
{
	const auto Run = ActiveRun.ToSharedRef();

	// Async берёт существующий поток из общего пула и возвращает TFuture с результатом.
	PendingFuture = Async(EAsyncExecution::ThreadPool, [Run]
	{
		TArray<int32> Samples = GenerateSamples(73, MedianSampleCount, *Run);
		if (Samples.IsEmpty() || Run->bRequested.Load())
		{
			return FWorkerResult{};
		}
		Samples.Sort();
		return FWorkerResult{Samples[Samples.Num() / 2], FPlatformTLS::GetCurrentThreadId()};
	});
	GetWorldTimerManager().SetTimer(StepTimer, this, &ThisClass::PollFuture, 0.1f, false);
}

void AAsyncDemoStation::PollFuture()
{
	check(IsInGameThread());

	// Таймер уже выполняется на Game Thread. Без IsReady() вызов Get() мог бы его заблокировать.
	if (!PendingFuture.IsReady())
	{
		GetWorldTimerManager().SetTimer(StepTimer, this, &ThisClass::PollFuture, 0.1f, false);
		return;
	}

	const FWorkerResult Result = PendingFuture.Get();
	PendingFuture.Reset();
	ApplyResult(FString::Printf(TEXT("Median: %d"), Result.Value), Result.ThreadId);
}

void AAsyncDemoStation::DispatchChunk()
{
	const auto Run = ActiveRun.ToSharedRef();
	const TWeakObjectPtr<AAsyncDemoStation> WeakThis(this);
	const int32 Seed = 100 + ChunksApplied;

	UE::Tasks::Launch(UE_SOURCE_LOCATION, [Run, WeakThis, Seed]
	{
		int32 AboveThreshold = 0;
		for (const int32 Sample : GenerateSamples(Seed, SamplesPerChunk, *Run))
		{
			AboveThreshold += Sample > 75 ? 1 : 0;
		}
		const FWorkerResult Chunk{AboveThreshold, FPlatformTLS::GetCurrentThreadId()};

		// EndPlay может случиться даже после постановки callback в очередь.
		// Поэтому проверку токена и ссылки делаем при исполнении callback на Game Thread.
		AsyncTask(ENamedThreads::GameThread, [Run, WeakThis, Chunk]
		{
			if (AAsyncDemoStation* Station = WeakThis.Get(); Station && Station->CanApply(*Run))
			{
				Station->ApplyChunk(Chunk);
			}
		});
	}, UE::Tasks::ETaskPriority::BackgroundNormal);
}

void AAsyncDemoStation::ApplyChunk(const FWorkerResult& Chunk)
{
	check(IsInGameThread());

	SamplesAboveThreshold += Chunk.Value;
	if (++ChunksApplied == ChunkCount)
	{
		ApplyResult(FString::Printf(TEXT("Above 75: %d / %d"), SamplesAboveThreshold, ChunkCount * SamplesPerChunk),
			Chunk.ThreadId);
		return;
	}

	SetStatus(FString::Printf(TEXT("Running: %d / %d chunks"), ChunksApplied, ChunkCount), RunningColor);
	// Следующая порция появляется только после применения текущей. Между порциями
	// ждёт таймер мира, поэтому нет спящих worker-потоков или растущей очереди задач.
	GetWorldTimerManager().SetTimer(StepTimer, this, &ThisClass::DispatchChunk, ChunkInterval, false);
}

bool AAsyncDemoStation::CanApply(const FAsyncDemoCancellation& Run) const
{
	check(IsInGameThread());
	return ActiveRun.Get() == &Run && !Run.bRequested.Load();
}

void AAsyncDemoStation::ApplyResult(const FString& Result, uint32 WorkerThreadId)
{
	check(IsInGameThread());

	ActiveRun.Reset();
	SetStatus(Result + TEXT("\nApplied on Game Thread"), DoneColor);
	UE_LOG(LogAsyncDemo, Display, TEXT("%s: %s (worker=%u, Game Thread=%u)"),
		*GetName(), *Result, WorkerThreadId, FPlatformTLS::GetCurrentThreadId());
}

void AAsyncDemoStation::SetStatus(const FString& Status, FColor Color)
{
	Readout->SetText(FText::FromString(Status));
	Readout->SetTextRenderColor(Color);
}
