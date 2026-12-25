#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "SubsystemDemoEditorSubsystem.generated.h"

struct FActorsInitializedParams;

UCLASS()
class USubsystemDemoEditorSubsystem final : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

private:
	void HandlePIEStarted(bool bIsSimulating);
	void HandleWorldActorsInitialized(const FActorsInitializedParams& Params);
	void HandleObjectChanged(UObject* Object, FPropertyChangedEvent& Event);
	void PublishStatus() const;
	void PublishStatusTo(UWorld& World) const;

	FString EditorId;
	int32 PIERun = 0;
	int32 AssetEdits = 0;
};
