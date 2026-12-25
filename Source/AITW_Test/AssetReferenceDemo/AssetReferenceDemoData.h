#pragma once

#include "Engine/DataAsset.h"
#include "AssetReferenceDemoData.generated.h"

class UTexture2D;

UCLASS(BlueprintType)
class UAssetReferenceDemoPack : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// Asset Manager берёт список Preview из метаданных пакета, не загружая этот объект.
	UPROPERTY(EditAnywhere, Category = "Asset References", meta = (AssetBundles = "Preview"))
	TArray<TSoftObjectPtr<UTexture2D>> Textures;
};

UCLASS(BlueprintType)
class UAssetReferenceDemoCatalog : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Asset References")
	TObjectPtr<UTexture2D> HardTexture;

	UPROPERTY(EditAnywhere, Category = "Asset References")
	TSoftObjectPtr<UAssetReferenceDemoPack> SoftPack;
};
