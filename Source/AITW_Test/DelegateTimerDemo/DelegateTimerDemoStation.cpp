#include "DelegateTimerDemoStation.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RepeatSeconds = 4.0f;
	constexpr float PulseSeconds = 1.5f;
	constexpr FColor ReadyColor(125, 226, 255);
	constexpr FColor PulseColor(255, 213, 107);
}

void UDelegateTimerDemoSource::BeginPlay()
{
	Super::BeginPlay();
	EventsSent = 0;

	FTimerManagerTimerParameters Params;
	Params.bLoop = true;
	Params.bMaxOncePerFrame = true;
	GetWorld()->GetTimerManager().SetTimer(RepeatTimer, this, &ThisClass::BeginPulse, RepeatSeconds, Params);
}

void UDelegateTimerDemoSource::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(PulseTimer);
	Timers.ClearTimer(RepeatTimer);
	Super::EndPlay(EndPlayReason);
}

void UDelegateTimerDemoSource::BeginPulse()
{
	GetWorld()->GetTimerManager().SetTimer(PulseTimer, this, &ThisClass::EndPulse, PulseSeconds, false);
	StateChanged.Broadcast(true, ++EventsSent);
}

void UDelegateTimerDemoSource::EndPulse()
{
	StateChanged.Broadcast(false, ++EventsSent);
}

FString UDelegateTimerDemoSource::DescribeTimers() const
{
	const FTimerManager& Timers = GetWorld()->GetTimerManager();
	const float RepeatRemaining = Timers.GetTimerRemaining(RepeatTimer);
	const float PulseRemaining = Timers.GetTimerRemaining(PulseTimer);
	const FString PulseStatus = PulseRemaining >= 0.0f
		? FString::Printf(TEXT("%.1fs / %.1fs"), PulseRemaining, PulseSeconds)
		: FString::Printf(TEXT("idle (%.1fs)"), PulseSeconds);
	return FString::Printf(TEXT("Repeating: %.1fs / %.1fs\nOne-shot: %s"),
		FMath::Max(0.0f, RepeatRemaining), RepeatSeconds, *PulseStatus);
}

ADelegateTimerDemoStation::ADelegateTimerDemoStation()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Source = CreateDefaultSubobject<UDelegateTimerDemoSource>(TEXT("StateSource"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	UStaticMeshComponent* Plinth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plinth"));
	Plinth->SetupAttachment(GetRootComponent());
	Plinth->SetStaticMesh(Cube.Object);
	Plinth->SetRelativeLocation(FVector(-20, 0, 47));
	Plinth->SetRelativeScale3D(FVector(0.42, 0.55, 0.94));
	Plinth->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UStaticMeshComponent* Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(GetRootComponent());
	Board->SetStaticMesh(Cube.Object);
	Board->SetRelativeLocation(FVector(0, 0, 127));
	Board->SetRelativeScale3D(FVector(0.08, 2.10, 1.00));
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UTextRenderComponent* Header = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Header"));
	Header->SetupAttachment(GetRootComponent());
	Header->SetRelativeLocation(FVector(4.5, 0, 163));
	Header->SetHorizontalAlignment(EHTA_Center);
	Header->SetVerticalAlignment(EVRTA_TextCenter);
	Header->SetWorldSize(14.0f);
	Header->SetTextRenderColor(ReadyColor);
	Header->SetText(NSLOCTEXT("DelegateTimerDemo", "Title", "Delegates & Timers"));

	TimerReadout = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TimerReadout"));
	TimerReadout->SetupAttachment(GetRootComponent());
	TimerReadout->SetRelativeLocation(FVector(4.5, 0, 147));
	TimerReadout->SetHorizontalAlignment(EHTA_Center);
	TimerReadout->SetVerticalAlignment(EVRTA_TextTop);
	TimerReadout->SetWorldSize(11.0f);
	TimerReadout->SetTextRenderColor(FColor(245, 250, 255));
	TimerReadout->SetText(NSLOCTEXT("DelegateTimerDemo", "Preview", "Repeating + one-shot\nPress Play to start"));

	StateReadout = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StateReadout"));
	StateReadout->SetupAttachment(GetRootComponent());
	StateReadout->SetRelativeLocation(FVector(4.5, 0, 112));
	StateReadout->SetHorizontalAlignment(EHTA_Center);
	StateReadout->SetVerticalAlignment(EVRTA_TextTop);
	StateReadout->SetWorldSize(11.0f);
	StateReadout->SetTextRenderColor(ReadyColor);
	StateReadout->SetText(NSLOCTEXT("DelegateTimerDemo", "Waiting", "Subscriber: waiting"));
}

void ADelegateTimerDemoStation::BeginPlay()
{
	Super::BeginPlay();
	EventsReceived = 0;
	StateSubscription = Source->OnStateChanged().AddUObject(this, &ThisClass::HandleStateChanged);
	SetStateReadout(false, 0);
	UpdateTimerReadout();
}

void ADelegateTimerDemoStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Source->OnStateChanged().Remove(StateSubscription);
	StateSubscription.Reset();
	Super::EndPlay(EndPlayReason);
}

void ADelegateTimerDemoStation::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateTimerReadout();
}

void ADelegateTimerDemoStation::UpdateTimerReadout() const
{
	if (const FString Timers = Source->DescribeTimers(); TimerReadout->Text.ToString() != Timers)
	{
		TimerReadout->SetText(FText::FromString(Timers));
	}
}

void ADelegateTimerDemoStation::HandleStateChanged(const bool bPulseActive, const int32 EventsSent)
{
	++EventsReceived;
	SetStateReadout(bPulseActive, EventsSent);
}

void ADelegateTimerDemoStation::SetStateReadout(const bool bPulseActive, const int32 EventsSent) const
{
	StateReadout->SetTextRenderColor(bPulseActive ? PulseColor : ReadyColor);
	StateReadout->SetText(FText::FromString(FString::Printf(TEXT("Subscriber: %s\nSent: %d | Received: %d"),
		bPulseActive ? TEXT("PULSE") : TEXT("READY"), EventsSent, EventsReceived)));
}
