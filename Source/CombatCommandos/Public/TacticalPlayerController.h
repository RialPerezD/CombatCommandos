#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include <TacticalHUD.h>
#include "MatchGameMode.h"
#include "TacticalPlayerController.generated.h"

class ATacticalGrid;
class ASoldierUnit;


UENUM(BlueprintType)
enum class ETacticalActionMode : uint8 {
	Move,
	Shoot,
	Grenade
};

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETacticalActionMode CurrentActionMode = ETacticalActionMode::Move;

	UFUNCTION(BlueprintCallable)
	void SetActionMode(ETacticalActionMode NewMode);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UTacticalHUD> HUDWidgetClass;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UTacticalHUD> HUDWidgetInstance;

	void DrawActionFeedback();
	void DrawAimFeedback(UWorld* World, AMatchGameMode* GameMode, ASoldierUnit* TargetUnit) const;
	void DrawMoveFeedback(UWorld* World, const FVector& BoxExtent, const TFunctionRef<FVector(int32)>& GetTileFeedbackLocation) const;

private:
	void UpdateCursorHover();
	int32 FindTileIndexFromHitLocation(const FVector& HitLocation) const;
};