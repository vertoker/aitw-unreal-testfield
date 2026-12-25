#include "SubsystemDemoEditorSubsystem.h"

#include "AITW_Test/SubsystemDemo/SubsystemDemoSystems.h"
#include "Editor.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Modules/ModuleManager.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, AITW_TestEditor);

void USubsystemDemoEditorSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	EditorId = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
	FEditorDelegates::PostPIEStarted.AddUObject(this, &ThisClass::HandlePIEStarted);
	FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &ThisClass::HandleWorldActorsInitialized);
	FCoreUObjectDelegates::OnObjectPropertyChanged.AddUObject(this, &ThisClass::HandleObjectChanged);
}

void USubsystemDemoEditorSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.RemoveAll(this);
	FWorldDelegates::OnWorldInitializedActors.RemoveAll(this);
	FEditorDelegates::PostPIEStarted.RemoveAll(this);
	Super::Deinitialize();
}

void USubsystemDemoEditorSubsystem::HandlePIEStarted(bool bIsSimulating)
{
	++PIERun;
	PublishStatus();
}

void USubsystemDemoEditorSubsystem::HandleWorldActorsInitialized(const FActorsInitializedParams& Params)
{
	if (Params.World->WorldType == EWorldType::PIE)
	{
		PublishStatusTo(*Params.World);
	}
}

void USubsystemDemoEditorSubsystem::HandleObjectChanged(UObject* Object, FPropertyChangedEvent& Event)
{
	const USubsystemDemoProfile* Profile = Cast<USubsystemDemoProfile>(Object);
	if (!Profile || Event.ChangeType == EPropertyChangeType::Interactive)
	{
		return;
	}

	bool bRefreshed = false;
	for (const FWorldContext& Context : GEditor->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::PIE)
		{
			if (USubsystemDemoSession* Session = UGameInstance::GetSubsystem<USubsystemDemoSession>(Context.OwningGameInstance))
			{
				bRefreshed |= Session->RefreshProfile(*Profile);
			}
		}
	}

	if (bRefreshed)
	{
		++AssetEdits;
		PublishStatus();
	}
}

void USubsystemDemoEditorSubsystem::PublishStatus() const
{
	for (const FWorldContext& Context : GEditor->GetWorldContexts())
	{
		if (Context.WorldType == EWorldType::PIE && Context.World())
		{
			PublishStatusTo(*Context.World());
		}
	}
}

void USubsystemDemoEditorSubsystem::PublishStatusTo(UWorld& World) const
{
	if (USubsystemDemoWorld* Demo = World.GetSubsystem<USubsystemDemoWorld>())
	{
		Demo->SetEditorStatus(EditorId, PIERun, AssetEdits);
	}
}
