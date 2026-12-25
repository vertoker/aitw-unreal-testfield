#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "SubsystemDemoProfile.h"
#include "TimerManager.h"
#include "SubsystemDemoStation.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class ESubsystemDemoPanel : uint8
{
	GameInstance,
	Editor,
	World,
	PersistentLevel,
	Object
};

UCLASS()
class AITW_TEST_API USubsystemDemoObjectComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	void Start(UStaticMeshComponent& Target);
	FString Describe() const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void Step();

	UPROPERTY(EditAnywhere, Category = "Demo", meta = (RowType = "/Script/AITW_Test.SubsystemDemoObjectRow"))
	FDataTableRowHandle Pattern;

	TWeakObjectPtr<UStaticMeshComponent> Marker;
	FTimerHandle StepTimer;
	FString PatternLabel;
	float StepSeconds = 0.0f;
	int32 Steps = 0;
};

UCLASS(Blueprintable)
class AITW_TEST_API ASubsystemDemoStation : public AActor
{
	GENERATED_BODY()

public:
	ASubsystemDemoStation();
	virtual void OnConstruction(const FTransform& Transform) override;

	ESubsystemDemoPanel GetPanel() const { return Panel; }
	void SetReadout(const FString& Text);
	void SetMarkerVisible(bool bVisible);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditAnywhere, Category = "Demo")
	ESubsystemDemoPanel Panel = ESubsystemDemoPanel::GameInstance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Demo")
	TObjectPtr<UStaticMeshComponent> Marker;

private:
	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<UTextRenderComponent> Header;

	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<UTextRenderComponent> Readout;
};

// A placed actor provides exactly one coordinator for this demo's persistent level.
UCLASS()
class AITW_TEST_API ASubsystemDemoLevelStation : public ASubsystemDemoStation
{
	GENERATED_BODY()

public:
	ASubsystemDemoLevelStation();

	USubsystemDemoProfile* GetProfile() const { return Profile.Get(); }
	const FString& GetLevelNote() const { return LevelNote; }
	FVector GetSpawnLocation() const;
	void RecordSpawn() { ++LevelSpawns; }
	int32 GetLevelSpawns() const { return LevelSpawns; }

private:
	UPROPERTY(EditInstanceOnly, Category = "Demo")
	TObjectPtr<USubsystemDemoProfile> Profile;

	UPROPERTY(EditInstanceOnly, Category = "Demo")
	FString LevelNote = TEXT("Level coordinator");

	UPROPERTY(VisibleAnywhere, Category = "Demo")
	TObjectPtr<USceneComponent> SpawnPoint;

	int32 LevelSpawns = 0;
};

UCLASS()
class AITW_TEST_API ASubsystemDemoObjectStation : public ASubsystemDemoStation
{
	GENERATED_BODY()

public:
	ASubsystemDemoObjectStation();
	FString DescribeObject() const;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Demo", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USubsystemDemoObjectComponent> ObjectDemo;
};

UCLASS(NotPlaceable)
class ASubsystemDemoToken final : public AActor
{
	GENERATED_BODY()

public:
	ASubsystemDemoToken();
};
