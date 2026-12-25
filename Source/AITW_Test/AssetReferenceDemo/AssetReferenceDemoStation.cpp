#include "AssetReferenceDemoStation.h"

#include "AssetReferenceDemoData.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogAssetReferenceDemo, Log, All);

namespace
{
	const FName PreviewBundle(TEXT("Preview"));
	const FName TextureParameter(TEXT("PreviewTexture"));
	constexpr int32 SoftTextureCount = 2;
	constexpr FColor HardColor(255, 194, 100);
	constexpr FColor SoftColor(107, 223, 255);
	constexpr FColor NeutralColor(223, 233, 245);
	constexpr FColor ReadyColor(141, 241, 171);
}

AAssetReferenceDemoStation::AAssetReferenceDemoStation()
{
	AutoReceiveInput = EAutoReceiveInput::Player0;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Dark(TEXT("/Engine/MapTemplates/Sky/M_BlackBackground.M_BlackBackground"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> UnlitText(TEXT("/Engine/EngineMaterials/UnlitText.UnlitText"));

	auto AddMesh = [this](FName Name, UStaticMesh* Mesh, const FVector& Location, const FVector& Scale)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(GetRootComponent());
		Component->SetStaticMesh(Mesh);
		Component->SetRelativeLocation(Location);
		Component->SetRelativeScale3D(Scale);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		return Component;
	};

	auto AddText = [this](FName Name, double Y, double Z, float Size, FColor Color, const FText& Text)
	{
		UTextRenderComponent* Component = CreateDefaultSubobject<UTextRenderComponent>(Name);
		Component->SetupAttachment(GetRootComponent());
		Component->SetRelativeLocation(FVector(9, Y, Z));
		Component->SetHorizontalAlignment(EHTA_Center);
		Component->SetVerticalAlignment(EVRTA_TextCenter);
		Component->SetTextMaterial(UnlitText.Object);
		Component->SetWorldSize(Size);
		Component->SetTextRenderColor(Color);
		Component->SetText(Text);
		return Component;
	};

	AddMesh(TEXT("Foot"), Cube.Object, FVector(-20, 0, 13), FVector(0.64, 2.65, 0.26))->SetMaterial(0, Dark.Object);
	AddMesh(TEXT("Stand"), Cube.Object, FVector(-18, 0, 31), FVector(0.3, 1.7, 0.62))->SetMaterial(0, Dark.Object);
	AddMesh(TEXT("Board"), Cube.Object, FVector(0, 0, 161), FVector(0.12, 5.22, 2.5))->SetMaterial(0, Dark.Object);

	AddText(TEXT("Title"), 0, 263, 23, NeutralColor, INVTEXT("ASSET REFERENCE LAB"));
	AddText(TEXT("GraphHint"), 0, 239, 11, SoftColor, INVTEXT("Reference Viewer: DA_AssetRefs_Catalog  >  DA_AssetRefs_Pack"));
	AddText(TEXT("HardLabel"), 168, 218, 13, HardColor, INVTEXT("HARD / CONTROL"));
	AddText(TEXT("SoftALabel"), 0, 218, 13, SoftColor, INVTEXT("SOFT / SLOT A"));
	AddText(TEXT("SoftBLabel"), -168, 218, 13, SoftColor, INVTEXT("SOFT / SLOT B"));

	const FName TileNames[] = { TEXT("HardTile"), TEXT("SoftATile"), TEXT("SoftBTile") };
	const FName ReadoutNames[] = { TEXT("HardReadout"), TEXT("SoftAReadout"), TEXT("SoftBReadout") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(TileNames); ++Index)
	{
		const double Y = (1 - Index) * 168.0;
		UStaticMeshComponent* Tile = AddMesh(TileNames[Index], Plane.Object, FVector(8, Y, 166), FVector(0.78));
		Tile->SetRelativeRotation(FRotator(0, -90, 90));
		Tile->SetVisibility(false);
		Tiles.Add(Tile);
		TileReadouts.Add(AddText(ReadoutNames[Index], Y, 114, 12, NeutralColor, FText::GetEmpty()));
	}

	StatusReadout = AddText(TEXT("Status"), 0, 93, 14, ReadyColor, INVTEXT("Press Play to inspect residency"));
	RegistryReadout = AddText(TEXT("Registry"), 0, 74, 11, NeutralColor, FText::GetEmpty());
	AddText(TEXT("Controls"), 0, 53, 11, SoftColor, INVTEXT("7  LOAD BUNDLE     8  UNLOAD     9  GC     0  TOGGLE PIN A"));
}

void AAssetReferenceDemoStation::EnableInput(APlayerController* PlayerController)
{
	Super::EnableInput(PlayerController);
	if (!InputComponent || bInputBound)
	{
		return;
	}

	InputComponent->BindKey(EKeys::Seven, IE_Pressed, this, &ThisClass::LoadPreview).bConsumeInput = false;
	InputComponent->BindKey(EKeys::Eight, IE_Pressed, this, &ThisClass::UnloadPreview).bConsumeInput = false;
	InputComponent->BindKey(EKeys::Nine, IE_Pressed, this, &ThisClass::RunGarbageCollection).bConsumeInput = false;
	InputComponent->BindKey(EKeys::Zero, IE_Pressed, this, &ThisClass::TogglePin).bConsumeInput = false;
	bInputBound = true;
}

void AAssetReferenceDemoStation::BeginPlay()
{
	Super::BeginPlay();
	if (!Catalog || !Catalog->HardTexture || !PreviewMaterial || !DiscoverAssets())
	{
		Report(TEXT("Setup incomplete: check Catalog, material and Asset Manager scan"), HardColor);
		return;
	}

	SetTileTexture(0, Catalog->HardTexture);
	Report(TEXT("Start: Registry knows the bundle before it is loaded"), ReadyColor);
}

void AAssetReferenceDemoStation::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResourceReadoutTimer);
	ReleasePreview();
	PinnedTexture = nullptr;
	Super::EndPlay(EndPlayReason);
}

bool AAssetReferenceDemoStation::DiscoverAssets()
{
	using namespace UE::AssetRegistry;

	const FSoftObjectPath PackPath = Catalog->SoftPack.ToSoftObjectPath();
	UAssetManager& Manager = UAssetManager::Get();
	PackId = Manager.GetPrimaryAssetIdForPath(PackPath);
	const FAssetBundleEntry Bundle = Manager.GetAssetBundleEntry(PackId, PreviewBundle);
	if (!PackId.IsValid() || Bundle.AssetPaths.Num() != SoftTextureCount)
	{
		PackId = FPrimaryAssetId();
		return false;
	}

	const FSoftObjectPath CatalogPath(Catalog.Get());
	const FSoftObjectPath HardPath(Catalog->HardTexture.Get());
	TArray<FSoftObjectPath> Paths = { CatalogPath, HardPath, PackPath };
	for (const FTopLevelAssetPath& Path : Bundle.AssetPaths)
	{
		BundlePaths.Emplace(Path);
		Paths.Emplace(Path);
	}

	IAssetRegistry& Registry = FAssetRegistryModule::GetRegistry();
	for (const FSoftObjectPath& Path : Paths)
	{
		FAssetData AssetData;
		const bool bRegistered = Registry.TryGetAssetByObjectPath(Path, AssetData) == EExists::Exists;
		RegistryRecords += bRegistered ? 1 : 0;
		UE_LOG(LogAssetReferenceDemo, Display, TEXT("Asset Registry: %s registered=%d resolved=%d"),
			*Path.ToString(), bRegistered, Path.ResolveObject() != nullptr);
	}

	auto LogEdges = [&Registry](FName From, EDependencyQuery Query, const TCHAR* Kind)
	{
		TArray<FName> Dependencies;
		Registry.GetDependencies(From, Dependencies, EDependencyCategory::Package, Query);
		for (const FName& To : Dependencies)
		{
			if (To.ToString().StartsWith(TEXT("/Game/AITW_Test/AssetReferenceDemo/")))
			{
				UE_LOG(LogAssetReferenceDemo, Display, TEXT("Asset Registry: %s --%s--> %s"), *From.ToString(), Kind, *To.ToString());
			}
		}
	};
	LogEdges(CatalogPath.GetLongPackageFName(), EDependencyQuery::Hard, TEXT("hard"));
	LogEdges(CatalogPath.GetLongPackageFName(), EDependencyQuery::Soft, TEXT("soft"));
	LogEdges(PackPath.GetLongPackageFName(), EDependencyQuery::Soft, TEXT("soft"));
	UE_LOG(LogAssetReferenceDemo, Display, TEXT("Asset Manager: %s / %s"), *PackId.ToString(), *PreviewBundle.ToString());
	return true;
}

void AAssetReferenceDemoStation::LoadPreview()
{
	if (!PackId.IsValid() || PreviewHandle)
	{
		return;
	}

	FAssetManagerLoadParams Params;
	Params.OnComplete = FStreamableDelegateWithHandle::CreateUObject(this, &ThisClass::FinishLoad);
	// Preload даёт стенду собственный handle; он не меняет глобальное состояние LoadPrimaryAsset.
	PreviewHandle = UAssetManager::Get().PreloadPrimaryAssets({ PackId }, { PreviewBundle }, false, MoveTemp(Params));
	Report(PreviewHandle ? TEXT("Async request sent") : TEXT("Could not start async load"), HardColor);
}

void AAssetReferenceDemoStation::FinishLoad(TSharedPtr<FStreamableHandle> CompletedHandle)
{
	if (CompletedHandle != PreviewHandle)
	{
		return;
	}

	UTexture2D* TextureA = Cast<UTexture2D>(BundlePaths[0].ResolveObject());
	UTexture2D* TextureB = Cast<UTexture2D>(BundlePaths[1].ResolveObject());
	if (CompletedHandle->HasError() || !Catalog->SoftPack.Get() || !TextureA || !TextureB)
	{
		ReleasePreview();
		Report(TEXT("Bundle load incomplete; see Output Log"), HardColor);
		return;
	}

	SetTileTexture(1, TextureA);
	SetTileTexture(2, TextureB);
	Report(TEXT("Bundle loaded: handle and preview materials hold the textures"), ReadyColor);
}

void AAssetReferenceDemoStation::UnloadPreview()
{
	if (PreviewHandle)
	{
		ReleasePreview();
		Report(TEXT("Released handle and preview materials; press 9 to collect"), HardColor);
	}
}

void AAssetReferenceDemoStation::ReleasePreview()
{
	SetTileTexture(1, nullptr);
	SetTileTexture(2, nullptr);
	if (TSharedPtr<FStreamableHandle> Handle = MoveTemp(PreviewHandle))
	{
		if (Handle->HasLoadCompleted())
		{
			Handle->ReleaseHandle();
		}
		else
		{
			Handle->CancelHandle();
		}
	}
}

void AAssetReferenceDemoStation::TogglePin()
{
	if (PinnedTexture)
	{
		PinnedTexture = nullptr;
		Report(TEXT("Pin A cleared; press 9 to collect"), ReadyColor);
	}
	else if (BundlePaths.Num() == SoftTextureCount)
	{
		PinnedTexture = Cast<UTexture2D>(BundlePaths[0].ResolveObject());
		Report(PinnedTexture ? TEXT("Pin A: an extra strong UPROPERTY") : TEXT("Load the bundle before pinning A"), HardColor);
	}
}

void AAssetReferenceDemoStation::RunGarbageCollection()
{
	// Нарочно по клавише: это полная GC всего процесса, а не способ выгрузки в gameplay.
	CollectGarbage(RF_NoFlags, true);
	Report(TEXT("After GC: compare what is still resident"), ReadyColor);
}

void AAssetReferenceDemoStation::SetTileTexture(int32 Index, UTexture2D* Texture)
{
	UStaticMeshComponent* Tile = Tiles[Index];
	if (Texture)
	{
		UMaterialInstanceDynamic* Instance = Tile->CreateDynamicMaterialInstance(0, PreviewMaterial);
		Instance->SetTextureParameterValue(TextureParameter, Texture);
	}
	else
	{
		if (UMaterialInstanceDynamic* Instance = Cast<UMaterialInstanceDynamic>(Tile->GetMaterial(0)))
		{
			Instance->ClearParameterValues();
		}
		Tile->SetMaterial(0, nullptr);
	}
	Tile->SetVisibility(Texture != nullptr);
}

void AAssetReferenceDemoStation::Report(const TCHAR* Stage, FColor Color)
{
	StatusReadout->SetText(FText::FromString(Stage));
	StatusReadout->SetTextRenderColor(Color);

	const bool bPackResident = Catalog && Catalog->SoftPack.Get();
	const FString State = FString::Printf(TEXT("Registry: %d / 5   |   Pack UObject: %s   |   Handle: %s   |   Pin A: %s"),
		RegistryRecords, bPackResident ? TEXT("IN") : TEXT("OUT"), PreviewHandle ? TEXT("ON") : TEXT("OFF"),
		PinnedTexture ? TEXT("ON") : TEXT("OFF"));
	RegistryReadout->SetText(FText::FromString(State));
	UE_LOG(LogAssetReferenceDemo, Display, TEXT("%s | %s"), Stage, *State);

	if (RefreshTextureReadouts(true))
	{
		GetWorldTimerManager().SetTimer(ResourceReadoutTimer, this, &ThisClass::WaitForTextureResources, 0.2f, true);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(ResourceReadoutTimer);
	}
}

bool AAssetReferenceDemoStation::RefreshTextureReadouts(bool bLog)
{
	bool bAnyPending = false;
	for (int32 Index = 0; Index < Tiles.Num(); ++Index)
	{
		UTexture2D* Texture = nullptr;
		if (Index == 0)
		{
			Texture = Catalog ? Catalog->HardTexture.Get() : nullptr;
		}
		else if (BundlePaths.IsValidIndex(Index - 1))
		{
			// ResolveObject не грузит пакет и не удерживает результат между замерами.
			Texture = Cast<UTexture2D>(BundlePaths[Index - 1].ResolveObject());
		}

		// Async package completion can precede texture compilation or render-resource initialization.
		const bool bPending = Texture && FApp::CanEverRender()
			&& (Texture->HasPendingInitOrStreaming()
#if WITH_EDITOR
				|| Texture->IsCompiling()
#endif
			);
		bAnyPending |= bPending;

		uint64 Bytes = 0;
		FString Readout = TEXT("OUT  |  0 MiB");
		if (bPending)
		{
			Readout = TEXT("IN  |  GPU pending");
		}
		else if (Texture)
		{
			Bytes = Texture->GetResourceSizeBytes(EResourceSizeMode::Exclusive);
			Readout = FString::Printf(TEXT("IN  |  %.2f MiB"), Bytes / (1024.0 * 1024.0));
		}

		TileReadouts[Index]->SetText(FText::FromString(Readout));
		TileReadouts[Index]->SetTextRenderColor(Texture ? ReadyColor : NeutralColor);
		if (bLog)
		{
			UE_LOG(LogAssetReferenceDemo, Display, TEXT("  %s: %s (exclusive resource bytes=%llu)"),
				*Tiles[Index]->GetName(), *Readout, Bytes);
		}
	}
	return bAnyPending;
}

void AAssetReferenceDemoStation::WaitForTextureResources()
{
	if (!RefreshTextureReadouts(false))
	{
		GetWorldTimerManager().ClearTimer(ResourceReadoutTimer);
		UE_LOG(LogAssetReferenceDemo, Display, TEXT("Render resources settled:"));
		RefreshTextureReadouts(true);
	}
}
