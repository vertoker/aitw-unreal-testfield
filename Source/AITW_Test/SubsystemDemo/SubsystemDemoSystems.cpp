#include "SubsystemDemoSystems.h"

#include "Algo/Count.h"
#include "Engine/GameInstance.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "SubsystemDemoStation.h"
#include "Subsystems/SubsystemCollection.h"

void USubsystemDemoSession::SetProfile(USubsystemDemoProfile& Source)
{
	if (Profile != &Source)
	{
		Profile = &Source;
		StartupSettings = Source.Settings;
		CurrentSettings = StartupSettings;
		ProfileRevision = 0;
	}
}

bool USubsystemDemoSession::RefreshProfile(const USubsystemDemoProfile& ChangedProfile)
{
	if (Profile != &ChangedProfile)
	{
		return false;
	}

	CurrentSettings = ChangedProfile.Settings;
	++ProfileRevision;
	OnProfileChanged.Broadcast();
	return true;
}

bool USubsystemDemoRegistry::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USubsystemDemoRegistry::Add(ASubsystemDemoStation& Station)
{
	Stations.AddUnique(&Station);
}

void USubsystemDemoRegistry::Remove(ASubsystemDemoStation& Station)
{
	Stations.RemoveSingle(&Station);
}

bool USubsystemDemoWorld::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USubsystemDemoWorld::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Registry = Collection.InitializeDependency<USubsystemDemoRegistry>();
}

void USubsystemDemoWorld::Deinitialize()
{
	StopDemo();
	Registry = nullptr;
	Super::Deinitialize();
}

void USubsystemDemoWorld::RegisterStation(ASubsystemDemoStation& Station)
{
	Registry->Add(Station);

	ASubsystemDemoLevelStation* Anchor = Cast<ASubsystemDemoLevelStation>(&Station);
	if (!Anchor)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (Anchor->GetLevel() != World->PersistentLevel || LevelStation.IsValid())
	{
		Station.SetReadout(TEXT("Requires a single coordinator\nin the persistent level."));
		return;
	}

	USubsystemDemoProfile* Profile = Anchor->GetProfile();
	if (!Profile)
	{
		Station.SetReadout(TEXT("Assign a Demo Profile\nin this actor's Details."));
		return;
	}

	USubsystemDemoSession* GameSession = UGameInstance::GetSubsystem<USubsystemDemoSession>(World->GetGameInstance());
	if (!GameSession)
	{
		return;
	}

	LevelStation = Anchor;
	Session = GameSession;
	GameSession->SetProfile(*Profile);
	GameSession->OnProfileChanged.AddUObject(this, &ThisClass::HandleProfileChanged);
	InitialLevelActorCount = Algo::CountIf(World->PersistentLevel->Actors,
		[](const AActor* Actor) { return IsValid(Actor); });
	HandleProfileChanged();
	World->GetTimerManager().SetTimer(UpdateTimer, this, &ThisClass::UpdateDemo, 0.1f, true);
}

void USubsystemDemoWorld::UnregisterStation(ASubsystemDemoStation& Station)
{
	if (Registry)
	{
		Registry->Remove(Station);
	}
	if (LevelStation.Get() == &Station)
	{
		StopDemo();
	}
}

void USubsystemDemoWorld::StopDemo()
{
	UWorld* World = GetWorld();
	World->GetTimerManager().ClearTimer(UpdateTimer);
	if (USubsystemDemoSession* GameSession = Session.Get())
	{
		GameSession->OnProfileChanged.RemoveAll(this);
	}
	if (AActor* SpawnedToken = Token.Get(); SpawnedToken && !World->bIsTearingDown)
	{
		SpawnedToken->Destroy();
	}
	Token.Reset();
	Session.Reset();
	LevelStation.Reset();
}

void USubsystemDemoWorld::SetEditorStatus(const FString& EditorId, int32 PIERun, int32 AssetEdits)
{
	EditorStatus = FString::Printf(TEXT("Editor instance: %s\nPIE run: %d | Asset edits: %d\nProperty change -> GameInstance"),
		*EditorId, PIERun, AssetEdits);
	UpdatePanels();
}

void USubsystemDemoWorld::HandleProfileChanged()
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FSubsystemDemoSettings& Settings = Session->GetCurrentSettings();
	NextBlinkTime = Now + FMath::Clamp(Settings.BlinkSeconds, 0.2f, 10.0f);
	NextSpawnTime = Now + FMath::Clamp(Settings.SpawnInterval, 0.5f, 20.0f);
	UpdatePanels();
}

void USubsystemDemoWorld::UpdateDemo()
{
	ASubsystemDemoLevelStation* Anchor = LevelStation.Get();
	if (!Anchor || !Session.IsValid())
	{
		StopDemo();
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const FSubsystemDemoSettings& Settings = Session->GetCurrentSettings();
	if (Now >= NextBlinkTime)
	{
		bBeaconLit = !bBeaconLit;
		NextBlinkTime = Now + FMath::Clamp(Settings.BlinkSeconds, 0.2f, 10.0f);
	}
	if (Now >= NextSpawnTime && !Token.IsValid())
	{
		SpawnToken(*Anchor, FMath::Clamp(Settings.TokenLifetime, 0.2f, 20.0f));
		if (Token.IsValid())
		{
			Anchor->RecordSpawn();
			Session->RecordSpawn();
			++WorldSpawns;
		}
		NextSpawnTime = Now + FMath::Clamp(Settings.SpawnInterval, 0.5f, 20.0f);
	}
	UpdatePanels();
}

void USubsystemDemoWorld::SpawnToken(const ASubsystemDemoLevelStation& Station, float Lifetime)
{
	FActorSpawnParameters SpawnParams;
	SpawnParams.OverrideLevel = Station.GetLevel();
	SpawnParams.ObjectFlags |= RF_Transient;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASubsystemDemoToken* Spawned = GetWorld()->SpawnActor<ASubsystemDemoToken>(
		Station.GetSpawnLocation(), FRotator::ZeroRotator, SpawnParams))
	{
		Spawned->SetLifeSpan(Lifetime);
		Token = Spawned;
	}
}

void USubsystemDemoWorld::UpdatePanels()
{
	const USubsystemDemoSession* GameSession = Session.Get();
	const ASubsystemDemoLevelStation* Anchor = LevelStation.Get();
	if (!GameSession || !Anchor)
	{
		return;
	}

	for (const TWeakObjectPtr<ASubsystemDemoStation>& Entry : Registry->GetStations())
	{
		ASubsystemDemoStation* Station = Entry.Get();
		if (!Station)
		{
			continue;
		}

		switch (Station->GetPanel())
		{
		case ESubsystemDemoPanel::GameInstance:
		{
			const FSubsystemDemoSettings& Startup = GameSession->GetStartupSettings();
			const FSubsystemDemoSettings& Current = GameSession->GetCurrentSettings();
			Station->SetReadout(FString::Printf(TEXT("Data Asset -> GameInstance\nStart: %s | %.2fs\nLive: %s | %.2fs\nRevision: %d | Total spawns: %d\nGameInstance ID: %u"),
				*Startup.Label, Startup.BlinkSeconds, *Current.Label, Current.BlinkSeconds,
				GameSession->GetProfileRevision(), GameSession->GetTotalSpawns(), GameSession->GetUniqueID()));
			break;
		}
		case ESubsystemDemoPanel::Editor:
			Station->SetReadout(EditorStatus);
			break;
		case ESubsystemDemoPanel::World:
			Station->SetMarkerVisible(bBeaconLit);
			Station->SetReadout(FString::Printf(TEXT("%s\nRegistry: %d stations\nBeacon: %s | World spawns: %d\nWorld ID: %u"),
				*GetWorld()->GetMapName(), Registry->GetStations().Num(), bBeaconLit ? TEXT("ON") : TEXT("OFF"), WorldSpawns, GetWorld()->GetUniqueID()));
			break;
		case ESubsystemDemoPanel::PersistentLevel:
			if (Station == Anchor)
			{
				Station->SetReadout(FString::Printf(TEXT("%s | %d actors at start\nPlaced note: %s\nSpawnPoint -> SpawnActor\nLevel spawns: %d | %s"),
					*Anchor->GetLevel()->GetName(), InitialLevelActorCount, *Anchor->GetLevelNote(), Anchor->GetLevelSpawns(),
					Token.IsValid() ? TEXT("token alive") : TEXT("token absent")));
			}
			break;
		case ESubsystemDemoPanel::Object:
			if (const ASubsystemDemoObjectStation* ObjectStation = Cast<ASubsystemDemoObjectStation>(Station))
			{
				Station->SetReadout(ObjectStation->DescribeObject());
			}
			break;
		}
	}
}
