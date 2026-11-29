#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DataAssets/UnitArchetypeData.h"
#include "SoldierUnit.generated.h"

class UStaticMeshComponent;

UCLASS()
class COMBATCOMMANDOS_API ASoldierUnit : public AActor {
	GENERATED_BODY()

public:
	ASoldierUnit();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> UnitMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UUnitArchetypeData> Archetype;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 OwnerID = 1;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentHP = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 RemainingGrenades = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 CurrentTileIndex = INDEX_NONE;

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable)
	void InitializeFromArchetype(UUnitArchetypeData* InArchetype, int32 InOwnerID, int32 StartTileIndex);

	UFUNCTION(BlueprintCallable)
	int32 GetMovementRange() const;

	UFUNCTION(BlueprintCallable)
	int32 GetMinFiringRange() const;

	UFUNCTION(BlueprintCallable)
	int32 GetMaxFiringRange() const;

	UFUNCTION(BlueprintCallable)
	int32 GetBaseDamage() const;

	UFUNCTION(BlueprintCallable)
	int32 GetGrenadeRadius() const;

	UFUNCTION(BlueprintCallable)
	void TakeDamageAmount(int32 Amount);

	UFUNCTION(BlueprintCallable)
	void MoveToTile(int32 NewTileIndex, const FVector& NewWorldLocation);
};