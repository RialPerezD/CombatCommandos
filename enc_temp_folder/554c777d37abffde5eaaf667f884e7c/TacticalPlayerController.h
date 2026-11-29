#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "TacticalPlayerController.generated.h"

class ATacticalGrid;
class ASoldierUnit;

UCLASS()
class COMBATCOMMANDOS_API ATacticalPlayerController : public APlayerController {
	GENERATED_BODY()

public:
	ATacticalPlayerController();

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ATacticalGrid> TacticalGrid;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ASoldierUnit> SelectedUnit;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ASoldierUnit> HoveredUnit;

	UPROPERTY(BlueprintReadOnly)
	int32 HoveredTileIndex = INDEX_NONE;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable)
	void HandleLeftClick();

	UFUNCTION(BlueprintCallable)
	void ClearSelection();

private:
	void UpdateCursorHover();
	int32 FindTileIndexFromHitLocation(const FVector& HitLocation) const;
};