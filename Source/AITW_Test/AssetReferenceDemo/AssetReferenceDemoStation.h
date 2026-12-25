#pragma once

#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "UObject/PrimaryAssetId.h"
#include "AssetReferenceDemoStation.generated.h"

class UAssetReferenceDemoCatalog;
class UMaterialInterface;
class UStaticMeshComponent;
class UTextRenderComponent;
class UTexture2D;
struct FStreamableHandle;

UCLASS()
class AAssetReferenceDemoStation : public AActor
{
	GENERATED_BODY()

public:
	AAssetReferenceDemoStation();
	virtual void EnableInput(APlayerController* PlayerController) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool DiscoverAssets();
	void LoadPreview();
	void FinishLoad(TSharedPtr<FStreamableHandle> CompletedHandle);
	void UnloadPreview();
	void ReleasePreview();
	void TogglePin();
	void RunGarbageCollection();
	void SetTileTexture(int32 Index, UTexture2D* Texture);
	void Report(const TCHAR* Stage, FColor Color);
	bool RefreshTextureReadouts(bool bLog);
	void WaitForTextureResources();

	UPROPERTY(EditInstanceOnly, Category = "Asset References")
	TObjectPtr<UAssetReferenceDemoCatalog> Catalog;

	UPROPERTY(EditInstanceOnly, Category = "Asset References")
	TObjectPtr<UMaterialInterface> PreviewMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> PinnedTexture;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Tiles;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> TileReadouts;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> StatusReadout;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> RegistryReadout;

	FPrimaryAssetId PackId;
	TArray<FSoftObjectPath> BundlePaths;
	TSharedPtr<FStreamableHandle> PreviewHandle;
	FTimerHandle ResourceReadoutTimer;
	int32 RegistryRecords = 0;
	bool bInputBound = false;
};
