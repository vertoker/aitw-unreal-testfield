#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "SubsystemDemoProfile.generated.h"

USTRUCT(BlueprintType)
struct FSubsystemDemoSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo")
	FString Label = TEXT("Harbor Beacon");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo", meta = (ClampMin = "0.2", ClampMax = "10"))
	float BlinkSeconds = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo", meta = (ClampMin = "0.5", ClampMax = "20"))
	float SpawnInterval = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo", meta = (ClampMin = "0.2", ClampMax = "20"))
	float TokenLifetime = 1.5f;
};

UCLASS(BlueprintType)
class AITW_TEST_API USubsystemDemoProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo")
	FSubsystemDemoSettings Settings;
};

USTRUCT(BlueprintType)
struct FSubsystemDemoObjectRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo")
	FString Label;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Demo", meta = (ClampMin = "0.2", ClampMax = "10"))
	float StepSeconds = 0.65f;
};
