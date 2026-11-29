#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include <CombatSystem.h>
#include "MatchGameMode.generated.h"

class ATacticalGrid;
class ASoldierUnit;
class UTurnManager;
struct FSquadSpawnEntry;

UENUM(BlueprintType)
enum class EMatchState : uint8 {
	MatchSetup,
	ActiveTurn,
	VictoryEvaluation,
	MatchEnd
};

UCLASS()
class COMBATCOMMANDOS_API AMatchGameMode : public AGameModeBase {
	GENERATED_BODY()

public:
	AMatchGameMode();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<ASoldierUnit> SoldierUnitClass;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ATacticalGrid> TacticalGrid;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTurnManager> TurnManager;

	UPROPERTY(BlueprintReadOnly)
	EMatchState MatchState = EMatchState::MatchSetup;

	UPROPERTY(BlueprintReadOnly)
	int32 WinnerPlayerID = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	TArray<TObjectPtr<ASoldierUnit>> P1Squad;

	UPROPERTY(BlueprintReadOnly)
	TArray<TObjectPtr<ASoldierUnit>> P2Squad;

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable)
	void StartMatch(ATacticalGrid* InGrid);

	UFUNCTION(BlueprintCallable)
	void CompleteUnitActionAndAdvanceTurn();

	UFUNCTION(BlueprintCallable)
	int32 EvaluateHillHolder() const;

	UFUNCTION(BlueprintCallable)
	int32 EvaluateVictoryCondition() const;

	UFUNCTION(BlueprintCallable)
	void CleanupDefeatedUnits();

	UFUNCTION(BlueprintCallable)
	bool TryMoveUnitToTile(ASoldierUnit* Unit, int32 TargetTileIndex, int32 MaxStepHeight = 1);

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UCombatSystem> CombatSystem;

	UFUNCTION(BlueprintCallable)
	bool TryAttackTarget(ASoldierUnit* Attacker, ASoldierUnit* Target);

	UFUNCTION(BlueprintCallable)
	bool TryThrowGrenade(ASoldierUnit* Thrower, int32 TargetTileIndex);

private:
	void SpawnSquadEntries(const TArray<FSquadSpawnEntry>& Entries, TArray<TObjectPtr<ASoldierUnit>>& OutSquad);
};