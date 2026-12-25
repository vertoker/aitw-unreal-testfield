#pragma once

#include "CoreMinimal.h"
#include "SubsystemDemoProfile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"
#include "SubsystemDemoSystems.generated.h"

class ASubsystemDemoLevelStation;
class ASubsystemDemoStation;

UCLASS()
class AITW_TEST_API USubsystemDemoSession final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void SetProfile(USubsystemDemoProfile& Source);
	bool RefreshProfile(const USubsystemDemoProfile& ChangedProfile);

	DECLARE_MULTICAST_DELEGATE(FOnProfileChanged);
	FOnProfileChanged OnProfileChanged;

	const FSubsystemDemoSettings& GetCurrentSettings() const { return CurrentSettings; }
	const FSubsystemDemoSettings& GetStartupSettings() const { return StartupSettings; }
	int32 GetProfileRevision() const { return ProfileRevision; }
	int32 GetTotalSpawns() const { return TotalSpawns; }
	void RecordSpawn() { ++TotalSpawns; }

private:
	UPROPERTY(Transient)
	TObjectPtr<USubsystemDemoProfile> Profile;

	FSubsystemDemoSettings StartupSettings;
	FSubsystemDemoSettings CurrentSettings;
	int32 ProfileRevision = 0;
	int32 TotalSpawns = 0;
};

// A separate subsystem in the same collection, explicitly initialized by the world demo.
UCLASS()
class USubsystemDemoRegistry final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void Add(ASubsystemDemoStation& Station);
	void Remove(ASubsystemDemoStation& Station);
	const TArray<TWeakObjectPtr<ASubsystemDemoStation>>& GetStations() const { return Stations; }

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	TArray<TWeakObjectPtr<ASubsystemDemoStation>> Stations;
};

UCLASS()
class AITW_TEST_API USubsystemDemoWorld final : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	void RegisterStation(ASubsystemDemoStation& Station);
	void UnregisterStation(ASubsystemDemoStation& Station);
	void SetEditorStatus(const FString& EditorId, int32 PIERun, int32 AssetEdits);

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	void StopDemo();
	void HandleProfileChanged();
	void UpdateDemo();
	void UpdatePanels();
	void SpawnToken(const ASubsystemDemoLevelStation& Station, float Lifetime);

	UPROPERTY(Transient)
	TObjectPtr<USubsystemDemoRegistry> Registry;

	TWeakObjectPtr<USubsystemDemoSession> Session;
	TWeakObjectPtr<ASubsystemDemoLevelStation> LevelStation;
	TWeakObjectPtr<AActor> Token;
	FTimerHandle UpdateTimer;
	FString EditorStatus = TEXT("Editor bridge inactive\nUse same-process PIE");
	double NextBlinkTime = 0.0;
	double NextSpawnTime = 0.0;
	int32 WorldSpawns = 0;
	int32 InitialLevelActorCount = 0;
	bool bBeaconLit = true;
};
