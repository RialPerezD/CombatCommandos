#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "TurnManager.generated.h"

UCLASS(BlueprintType)
class COMBATCOMMANDOS_API UTurnManager : public UObject {
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly)
	int32 ActivePlayerID = 1;

	UPROPERTY(BlueprintReadOnly)
	int32 TurnNumber = 1;

	UPROPERTY(BlueprintReadOnly)
	int32 HillControllingPlayerID = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly)
	int32 HillHoldTurns = 0;

	UFUNCTION(BlueprintCallable)
	void InitializeTurns(int32 StartingPlayerID = 1);

	UFUNCTION(BlueprintCallable)
	void SwitchActivePlayer();

	UFUNCTION(BlueprintCallable)
	void UpdateHillCapture(int32 CurrentHillHolderPlayerID);
};