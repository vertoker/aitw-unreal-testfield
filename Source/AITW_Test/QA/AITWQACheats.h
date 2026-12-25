#pragma once

#include "GameFramework/CheatManager.h"
#include "AITWQACheats.generated.h"

class UStaticMesh;

UCLASS()
class UAITWQACheats : public UCheatManagerExtension
{
	GENERATED_BODY()

public:
	UAITWQACheats();

	/** Spawns a physics cube where the local player is looking in a standalone game or single-player PIE. */
	UFUNCTION(Exec, BlueprintAuthorityOnly)
	void QASpawnCube();

private:
	UPROPERTY()
	TObjectPtr<UStaticMesh> CubeMesh;
};
