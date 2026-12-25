#pragma once

#include "CoreMinimal.h"
#include "BalanceDemoData.h"
#include "Engine/CurveTable.h"
#include "GameFramework/Actor.h"
#include "BalanceDemoStation.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FStreamableHandle;

USTRUCT(BlueprintType)
struct FBalanceDemoState
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	FText ItemName;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	FColor ItemColor = FColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	FText CharacterName;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float Health = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float MaxHealth = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float HealthFraction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float ArmorPercent = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float BaseDamage = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	int32 Level = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float LevelMultiplier = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float DamagePerHit = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	float LastDamage = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Balance")
	bool bReady = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FBalanceDemoChanged, const FBalanceDemoState&, State);

UCLASS(Blueprintable)
class AITW_TEST_API ABalanceDemoStation : public AActor
{
	GENERATED_BODY()

public:
	ABalanceDemoStation();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void EnableInput(APlayerController* PlayerController) override;

	// Read once on widget initialization, then subscribe to changes.
	UFUNCTION(BlueprintPure, Category = "Balance")
	FBalanceDemoState GetBalanceState() const { return State; }

	UPROPERTY(BlueprintAssignable, Category = "Balance")
	FBalanceDemoChanged OnBalanceChanged;

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void HitTarget();

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void ResetTarget();

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void SelectDefaultItem();

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void SelectAlternateItem();

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void CycleCharacter();

	UFUNCTION(BlueprintCallable, Category = "Balance")
	void CycleLevel();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

#if WITH_EDITOR
	virtual void PostRegisterAllComponents() override;
	virtual void PostUnregisterAllComponents() override;
#endif

private:
	const FDataTableRowHandle& GetCharacterRow() const;
	const UBalanceItemData* GetItem() const;
	void RefreshBalance();
	void UpdateDisplay(const UBalanceItemData* Item, bool bHasCurve);
	void FinishItemLoad();
	void CancelItemLoad();

#if WITH_EDITOR
	void BindPreviewChanges();
	void UnbindPreviewChanges();
	void HandleItemEdit(UObject* Object, FPropertyChangedEvent& Event);
	void HandleItemTransaction(UObject* Object, const FTransactionObjectEvent& Event);

	TWeakObjectPtr<UDataTable> WatchedCharacterTable;
	TWeakObjectPtr<UCurveTable> WatchedCurveTable;
#endif

	UPROPERTY(EditAnywhere, Category = "Balance|Sources")
	TObjectPtr<UBalanceItemData> DefaultItem;

	UPROPERTY(EditAnywhere, Category = "Balance|Sources")
	TSoftObjectPtr<UBalanceItemData> AlternateItem;

	UPROPERTY(EditAnywhere, Category = "Balance|Sources", meta = (RowType = "/Script/AITW_Test.BalanceCharacterRow"))
	FDataTableRowHandle DefaultCharacter;

	UPROPERTY(EditAnywhere, Category = "Balance|Sources", meta = (RowType = "/Script/AITW_Test.BalanceCharacterRow"))
	FDataTableRowHandle AlternateCharacter;

	UPROPERTY(EditAnywhere, Category = "Balance|Sources")
	FCurveTableRowHandle DamageByLevel;

	UPROPERTY(Transient)
	TObjectPtr<UBalanceItemData> LoadedItem;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ItemMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HealthMaterial;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> ItemMesh;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> HealthFill;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> ItemReadout;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> CharacterReadout;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> DamageReadout;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> StatusReadout;

	FBalanceDemoState State;
	TSharedPtr<FStreamableHandle> ItemLoad;
	float HealthFraction = 1.0f;
	float LastDamage = 0.0f;
	int32 Level = 1;
	bool bUseAlternateCharacter = false;
	bool bUseAlternateItem = false;
	bool bLoadingItem = false;
	bool bInputBound = false;
};
