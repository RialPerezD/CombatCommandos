#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "CombatSystem.generated.h"

class ATacticalGrid;
class ASoldierUnit;

UENUM(BlueprintType)
enum class EShotCoverImpact : uint8 {
	None,
	HalfCover,
	FullCover
};

UCLASS(BlueprintType)
class COMBATCOMMANDOS_API UCombatSystem : public UObject {
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable)
	EShotCoverImpact GetShotCoverImpact(const ASoldierUnit* Attacker, const ASoldierUnit* Target) const;

	UFUNCTION(BlueprintCallable)
	float GetCoverMissChance(EShotCoverImpact CoverImpact) const;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ATacticalGrid> TacticalGrid;

	UFUNCTION(BlueprintCallable)
	void Initialize(ATacticalGrid* InGrid);

	UFUNCTION(BlueprintCallable)
	int32 CalculateTileDistance(int32 TileAIndex, int32 TileBIndex) const;

	UFUNCTION(BlueprintCallable)
	bool CheckLineOfSight(int32 FromTileIndex, int32 ToTileIndex) const;

	UFUNCTION(BlueprintCallable)
	bool CanAttackTarget(ASoldierUnit* Attacker, ASoldierUnit* Target) const;

	UFUNCTION(BlueprintCallable)
	bool ResolveAttack(ASoldierUnit* Attacker, ASoldierUnit* Target);

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetGrenadeAffectedTiles(int32 TargetTileIndex, int32 Radius) const;

	UFUNCTION(BlueprintCallable)
	bool ResolveGrenade(ASoldierUnit* Thrower, int32 TargetTileIndex);
};