#include "BalanceDemoStation.h"

#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Curves/RealCurve.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#if WITH_EDITOR
#include "Misc/TransactionObjectEvent.h"
#include "UObject/UnrealType.h"
#endif

#define LOCTEXT_NAMESPACE "BalanceDemo"

namespace
{
	constexpr float HealthBarWidth = 145.0f;
	constexpr float CharacterColumn = -103.0f;
	constexpr int32 MaxLevel = 3;
	const FName ColorParameter(TEXT("CubeColor"));
	const FString DataContext(TEXT("Balance demo"));
	const FColor TitleColor(135, 231, 255);
	const FColor TextColor(240, 246, 255);

	FText Number(float Value)
	{
		const FNumberFormattingOptions Options = FNumberFormattingOptions().SetMaximumFractionalDigits(1);
		return FText::AsNumber(Value, &Options);
	}
}

ABalanceDemoStation::ABalanceDemoStation()
{
	AutoReceiveInput = EAutoReceiveInput::Player0;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ColorMaterial(
		TEXT("/Game/AITW_Test/ColorCube/Materials/M_ColorCube.M_ColorCube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DarkMaterial(
		TEXT("/Engine/MapTemplates/Sky/M_BlackBackground.M_BlackBackground"));

	auto AddMesh = [this](FName Name, UStaticMesh* Mesh, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(GetRootComponent());
		Component->SetStaticMesh(Mesh);
		Component->SetRelativeLocation(Location);
		Component->SetRelativeScale3D(Scale);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetCastShadow(false);
		return Component;
	};

	auto AddText = [this](FName Name, const FVector& Location, float WorldSize, FColor Color)
	{
		UTextRenderComponent* Component = CreateDefaultSubobject<UTextRenderComponent>(Name);
		Component->SetupAttachment(GetRootComponent());
		Component->SetRelativeLocation(Location);
		Component->SetHorizontalAlignment(EHTA_Center);
		Component->SetVerticalAlignment(EVRTA_TextCenter);
		Component->SetWorldSize(WorldSize);
		Component->SetTextRenderColor(Color);
		return Component;
	};

	AddMesh(TEXT("Plinth"), Cube.Object, FVector(-23, 0, 37), FVector(0.48, 1.2, 0.74))
		->SetMaterial(0, DarkMaterial.Object);
	AddMesh(TEXT("Board"), Cube.Object, FVector(0, 0, 138), FVector(0.14, 4.25, 1.52))
		->SetMaterial(0, DarkMaterial.Object);
	AddMesh(TEXT("HealthTrack"), Cube.Object, FVector(9, CharacterColumn, 125), FVector(0.04, HealthBarWidth / 100, 0.07));
	HealthFill = AddMesh(TEXT("HealthFill"), Cube.Object, FVector(12, CharacterColumn, 125), FVector(0.04, HealthBarWidth / 100, 0.052));
	HealthFill->SetMaterial(0, ColorMaterial.Object);
	ItemMesh = AddMesh(TEXT("ItemPreview"), nullptr, FVector(1, 103, 241), FVector(0.56));
	ItemMesh->SetMaterial(0, ColorMaterial.Object);

	AddText(TEXT("Title"), FVector(8, 0, 195), 19, TitleColor)
		->SetText(LOCTEXT("Title", "BALANCE LAB"));
	AddText(TEXT("ItemSource"), FVector(8, 103, 175), 10, TextColor)
		->SetText(LOCTEXT("ItemSource", "DATA ASSET"));
	AddText(TEXT("CharacterSource"), FVector(8, CharacterColumn, 175), 10, TextColor)
		->SetText(LOCTEXT("CharacterSource", "DATA TABLE"));
	ItemReadout = AddText(TEXT("ItemReadout"), FVector(8, 103, 151), 15, TextColor);
	CharacterReadout = AddText(TEXT("CharacterReadout"), FVector(8, CharacterColumn, 151), 15, TextColor);
	DamageReadout = AddText(TEXT("DamageReadout"), FVector(8, 0, 108), 14, TitleColor);
	StatusReadout = AddText(TEXT("StatusReadout"), FVector(8, 0, 89), 13, TextColor);
	AddText(TEXT("Controls"), FVector(8, 0, 71), 11, TextColor)
		->SetText(LOCTEXT("Controls", "1/2  item    C  character    L  level    F  hit    R  reset"));
}

void ABalanceDemoStation::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	if (GetWorld() && GetWorld()->WorldType == EWorldType::Editor && HasActorRegisteredAllComponents())
	{
		BindPreviewChanges();
	}
#endif
	RefreshBalance();
}

void ABalanceDemoStation::EnableInput(APlayerController* PlayerController)
{
	Super::EnableInput(PlayerController);
	if (!InputComponent || bInputBound)
	{
		return;
	}

	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ThisClass::SelectDefaultItem).bConsumeInput = false;
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ThisClass::SelectAlternateItem).bConsumeInput = false;
	InputComponent->BindKey(EKeys::C, IE_Pressed, this, &ThisClass::CycleCharacter).bConsumeInput = false;
	InputComponent->BindKey(EKeys::L, IE_Pressed, this, &ThisClass::CycleLevel).bConsumeInput = false;
	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &ThisClass::HitTarget).bConsumeInput = false;
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ThisClass::ResetTarget).bConsumeInput = false;
	bInputBound = true;
}

void ABalanceDemoStation::BeginPlay()
{
	ItemMaterial = ItemMesh->CreateDynamicMaterialInstance(0);
	HealthMaterial = HealthFill->CreateDynamicMaterialInstance(0);
#if WITH_EDITOR
	BindPreviewChanges();
#endif
	RefreshBalance();
	Super::BeginPlay();
}

void ABalanceDemoStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelItemLoad();
#if WITH_EDITOR
	UnbindPreviewChanges();
#endif
	Super::EndPlay(EndPlayReason);
}

const FDataTableRowHandle& ABalanceDemoStation::GetCharacterRow() const
{
	return bUseAlternateCharacter ? AlternateCharacter : DefaultCharacter;
}

const UBalanceItemData* ABalanceDemoStation::GetItem() const
{
	return bUseAlternateItem ? LoadedItem.Get() : DefaultItem.Get();
}

void ABalanceDemoStation::HitTarget()
{
	if (!State.bReady || State.Health <= 0.0f)
	{
		return;
	}

	LastDamage = FMath::Min(State.Health, State.DamagePerHit);
	HealthFraction = (State.Health - LastDamage) / State.MaxHealth;
	RefreshBalance();
}

void ABalanceDemoStation::ResetTarget()
{
	HealthFraction = 1.0f;
	LastDamage = 0.0f;
	RefreshBalance();
}

void ABalanceDemoStation::SelectDefaultItem()
{
	CancelItemLoad();
	bUseAlternateItem = false;
	LoadedItem = nullptr;
	RefreshBalance();
}

void ABalanceDemoStation::SelectAlternateItem()
{
	CancelItemLoad();
	bUseAlternateItem = true;
	LoadedItem = AlternateItem.Get();
	if (!LoadedItem && !AlternateItem.IsNull())
	{
		ItemLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(AlternateItem.ToSoftObjectPath(),
			FStreamableDelegate::CreateUObject(this, &ThisClass::FinishItemLoad));
		bLoadingItem = ItemLoad.IsValid();
	}
	RefreshBalance();
}

void ABalanceDemoStation::FinishItemLoad()
{
	LoadedItem = AlternateItem.Get();
	bLoadingItem = false;
	ItemLoad.Reset();
	RefreshBalance();
}

void ABalanceDemoStation::CancelItemLoad()
{
	if (ItemLoad)
	{
		ItemLoad->CancelHandle();
		ItemLoad.Reset();
	}
	bLoadingItem = false;
}

void ABalanceDemoStation::CycleCharacter()
{
	bUseAlternateCharacter = !bUseAlternateCharacter;
#if WITH_EDITOR
	BindPreviewChanges();
#endif
	ResetTarget();
}

void ABalanceDemoStation::CycleLevel()
{
	Level = Level % MaxLevel + 1;
	RefreshBalance();
}

void ABalanceDemoStation::RefreshBalance()
{
	const UBalanceItemData* Item = GetItem();
	const FDataTableRowHandle& SelectedCharacter = GetCharacterRow();
	const FBalanceCharacterRow* Character = SelectedCharacter.DataTable && !SelectedCharacter.RowName.IsNone()
		? SelectedCharacter.DataTable->FindRow<FBalanceCharacterRow>(SelectedCharacter.RowName, DataContext, false)
		: nullptr;
	const FRealCurve* Curve = DamageByLevel.GetCurve(DataContext, false);

	State = FBalanceDemoState{};
	if (Item)
	{
		State.ItemName = Item->DisplayName;
		State.ItemColor = Item->AccentColor;
		State.BaseDamage = FMath::Max(0.0f, Item->BaseDamage);
	}
	if (Character)
	{
		State.CharacterName = Character->DisplayName;
		State.MaxHealth = FMath::Max(1.0f, Character->MaxHealth);
		State.ArmorPercent = FMath::Clamp(Character->ArmorPercent, 0.0f, 100.0f);
		State.HealthFraction = HealthFraction;
		State.Health = HealthFraction * State.MaxHealth;
	}

	State.Level = Level;
	State.LevelMultiplier = Curve ? FMath::Max(0.0f, Curve->Eval(Level)) : 0.0f;
	State.bReady = Item && Character && Curve;
	State.DamagePerHit = State.bReady
		? State.BaseDamage * State.LevelMultiplier * (1.0f - State.ArmorPercent / 100.0f)
		: 0.0f;
	State.LastDamage = LastDamage;
	UpdateDisplay(Item, Curve != nullptr);

	if (HasActorBegunPlay())
	{
		OnBalanceChanged.Broadcast(State);
	}
}

void ABalanceDemoStation::UpdateDisplay(const UBalanceItemData* Item, bool bHasCurve)
{
	ItemMesh->SetStaticMesh(Item ? Item->PreviewMesh.Get() : nullptr);
	if (ItemMaterial)
	{
		ItemMaterial->SetVectorParameterValue(ColorParameter, FLinearColor::FromSRGBColor(State.ItemColor));
	}
	ItemReadout->SetTextRenderColor(State.ItemColor);
	ItemReadout->SetText(Item
		? FText::Format(LOCTEXT("Item", "{0}\n{1} base damage | {2}"), State.ItemName, Number(State.BaseDamage),
			bUseAlternateItem ? LOCTEXT("Soft", "soft") : LOCTEXT("Direct", "direct"))
		: (bLoadingItem ? LOCTEXT("Loading", "Loading item...") : LOCTEXT("MissingItem", "Item unavailable")));

	CharacterReadout->SetText(State.MaxHealth > 0.0f
		? FText::Format(LOCTEXT("Character", "{0}\n{1} / {2} HP | {3}% armor"), State.CharacterName,
			Number(State.Health), Number(State.MaxHealth), Number(State.ArmorPercent))
		: LOCTEXT("MissingCharacter", "Character row unavailable"));

	const float FilledWidth = HealthBarWidth * State.HealthFraction;
	HealthFill->SetVisibility(FilledWidth > 0.0f);
	HealthFill->SetRelativeScale3D(FVector(0.04, FilledWidth / 100.0f, 0.052));
	// The bar shrinks from the right, leaving its left edge anchored.
	HealthFill->SetRelativeLocation(FVector(12, CharacterColumn + (HealthBarWidth - FilledWidth) * 0.5f, 125));
	if (HealthMaterial)
	{
		HealthMaterial->SetVectorParameterValue(ColorParameter,
			FMath::Lerp(FLinearColor(1.0f, 0.15f, 0.08f), FLinearColor(0.12f, 0.95f, 0.46f), State.HealthFraction));
	}

	DamageReadout->SetText(bHasCurve
		? FText::Format(LOCTEXT("Damage", "LEVEL {0}  |  x{1}  |  {2} damage / hit"),
			State.Level, Number(State.LevelMultiplier), Number(State.DamagePerHit))
		: LOCTEXT("MissingCurve", "Damage curve unavailable"));
	if (!State.bReady)
	{
		StatusReadout->SetText(bLoadingItem ? LOCTEXT("LoadingStatus", "Loading soft reference")
			: LOCTEXT("SourceStatus", "Check Balance > Sources on this actor"));
	}
	else if (State.Health <= 0.0f)
	{
		StatusReadout->SetText(LOCTEXT("Defeated", "Target defeated  |  R to reset"));
	}
	else
	{
		StatusReadout->SetText(FText::Format(LOCTEXT("LastHit", "Last hit: {0} damage"), Number(State.LastDamage)));
	}
}

#if WITH_EDITOR
void ABalanceDemoStation::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	if (GetWorld() && (GetWorld()->WorldType == EWorldType::Editor || HasActorBegunPlay()))
	{
		BindPreviewChanges();
		RefreshBalance();
	}
}

void ABalanceDemoStation::PostUnregisterAllComponents()
{
	UnbindPreviewChanges();
	Super::PostUnregisterAllComponents();
}

void ABalanceDemoStation::BindPreviewChanges()
{
	UnbindPreviewChanges();

	// Row handles expose const tables; the editor delegates require mutable access.
	WatchedCharacterTable = const_cast<UDataTable*>(GetCharacterRow().DataTable.Get());
	if (UDataTable* Table = WatchedCharacterTable.Get())
	{
		Table->OnDataTableChanged().AddUObject(this, &ThisClass::RefreshBalance);
	}

	WatchedCurveTable = const_cast<UCurveTable*>(DamageByLevel.CurveTable.Get());
	if (UCurveTable* Table = WatchedCurveTable.Get())
	{
		Table->OnCurveTableChanged().AddUObject(this, &ThisClass::RefreshBalance);
	}

	FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &ThisClass::HandleItemEdit);
	FCoreUObjectDelegates::OnObjectTransacted.AddUObject(this, &ThisClass::HandleItemTransaction);
}

void ABalanceDemoStation::UnbindPreviewChanges()
{
	if (UDataTable* Table = WatchedCharacterTable.Get())
	{
		Table->OnDataTableChanged().RemoveAll(this);
	}
	if (UCurveTable* Table = WatchedCurveTable.Get())
	{
		Table->OnCurveTableChanged().RemoveAll(this);
	}
	WatchedCharacterTable.Reset();
	WatchedCurveTable.Reset();
	FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
	FCoreUObjectDelegates::OnObjectTransacted.RemoveAll(this);
}

void ABalanceDemoStation::HandleItemEdit(UObject* Object, FPropertyChangedEvent& Event)
{
	if (Object == GetItem() && !(Event.ChangeType & EPropertyChangeType::Interactive))
	{
		RefreshBalance();
	}
}

void ABalanceDemoStation::HandleItemTransaction(UObject* Object, const FTransactionObjectEvent& Event)
{
	if (Event.GetEventType() == ETransactionObjectEventType::UndoRedo &&
		(Object == GetItem() || Object == WatchedCharacterTable.Get() || Object == WatchedCurveTable.Get()))
	{
		RefreshBalance();
	}
}
#endif

#undef LOCTEXT_NAMESPACE
