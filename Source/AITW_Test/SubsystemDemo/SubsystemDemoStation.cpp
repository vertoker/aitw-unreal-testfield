#include "SubsystemDemoStation.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "SubsystemDemoSystems.h"
#include "UObject/ConstructorHelpers.h"

void USubsystemDemoObjectComponent::Start(UStaticMeshComponent& Target)
{
	Marker = &Target;
	const FSubsystemDemoObjectRow* Row = Pattern.GetRow<FSubsystemDemoObjectRow>(TEXT("Subsystem demo object"));
	if (Row)
	{
		PatternLabel = Row->Label;
		StepSeconds = FMath::Clamp(Row->StepSeconds, 0.2f, 10.0f);
		GetWorld()->GetTimerManager().SetTimer(StepTimer, this, &ThisClass::Step, StepSeconds, true);
	}
}

void USubsystemDemoObjectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(StepTimer);
	Marker.Reset();
	Super::EndPlay(EndPlayReason);
}

void USubsystemDemoObjectComponent::Step()
{
	if (UStaticMeshComponent* Target = Marker.Get())
	{
		Target->AddLocalRotation(FRotator(0.0, 45.0, 0.0));
		++Steps;
	}
}

FString USubsystemDemoObjectComponent::Describe() const
{
	if (StepSeconds == 0.0f)
	{
		return TEXT("Assign a valid Data Table row\non the Blueprint component.");
	}

	return FString::Printf(TEXT("BP -> DataTable: %s\n%s | %.2fs per step\nMarker turns: %d\nState belongs to this component"),
		*Pattern.RowName.ToString(), *PatternLabel, StepSeconds, Steps);
}

ASubsystemDemoStation::ASubsystemDemoStation()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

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
	Board->SetRelativeLocation(FVector(0, 0, 121));
	Board->SetRelativeScale3D(FVector(0.08, 1.78, 0.86));
	Board->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Header = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Header"));
	Header->SetupAttachment(GetRootComponent());
	Header->SetRelativeLocation(FVector(4.5, 0, 151));
	Header->SetHorizontalAlignment(EHTA_Center);
	Header->SetVerticalAlignment(EVRTA_TextCenter);
	Header->SetWorldSize(14.0f);
	Header->SetTextRenderColor(FColor(112, 226, 255));

	Readout = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Readout"));
	Readout->SetupAttachment(GetRootComponent());
	Readout->SetRelativeLocation(FVector(4.5, 0, 139));
	Readout->SetHorizontalAlignment(EHTA_Center);
	Readout->SetVerticalAlignment(EVRTA_TextTop);
	Readout->SetWorldSize(10.0f);
	Readout->SetTextRenderColor(FColor(245, 250, 255));

	Marker = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Marker"));
	Marker->SetupAttachment(GetRootComponent());
	Marker->SetStaticMesh(Cube.Object);
	Marker->SetRelativeLocation(FVector(0, 0, 189));
	Marker->SetRelativeScale3D(FVector(0.36, 0.36, 0.36));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetGenerateOverlapEvents(false);
}

void ASubsystemDemoStation::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Header->SetText(StaticEnum<ESubsystemDemoPanel>()->GetDisplayNameTextByValue(static_cast<int64>(Panel)));
	SetReadout(TEXT("SUBSYSTEM LAB\nPress Play to see live state"));
	SetMarkerVisible(Panel == ESubsystemDemoPanel::World || Panel == ESubsystemDemoPanel::Object);
}

void ASubsystemDemoStation::BeginPlay()
{
	Super::BeginPlay();
	if (USubsystemDemoWorld* Demo = GetWorld()->GetSubsystem<USubsystemDemoWorld>())
	{
		Demo->RegisterStation(*this);
	}
}

void ASubsystemDemoStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USubsystemDemoWorld* Demo = GetWorld()->GetSubsystem<USubsystemDemoWorld>())
	{
		Demo->UnregisterStation(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void ASubsystemDemoStation::SetReadout(const FString& Text)
{
	if (Readout->Text.ToString() != Text)
	{
		Readout->SetText(FText::FromString(Text));
	}
}

void ASubsystemDemoStation::SetMarkerVisible(bool bVisible)
{
	Marker->SetVisibility(bVisible);
}

ASubsystemDemoLevelStation::ASubsystemDemoLevelStation()
{
	Panel = ESubsystemDemoPanel::PersistentLevel;
	SpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(GetRootComponent());
	SpawnPoint->SetRelativeLocation(FVector(0, 0, 200));
}

FVector ASubsystemDemoLevelStation::GetSpawnLocation() const
{
	return SpawnPoint->GetComponentLocation();
}

ASubsystemDemoObjectStation::ASubsystemDemoObjectStation()
{
	Panel = ESubsystemDemoPanel::Object;
	ObjectDemo = CreateDefaultSubobject<USubsystemDemoObjectComponent>(TEXT("ObjectDemo"));
}

void ASubsystemDemoObjectStation::BeginPlay()
{
	Super::BeginPlay();
	// The owning actor passes the component reference explicitly.
	ObjectDemo->Start(*Marker);
}

FString ASubsystemDemoObjectStation::DescribeObject() const
{
	return ObjectDemo->Describe();
}

ASubsystemDemoToken::ASubsystemDemoToken()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sphere"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(Sphere.Object);
	Mesh->SetRelativeScale3D(FVector(0.44));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
}
