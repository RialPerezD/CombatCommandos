#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include <Components/Image.h>
#include <Components/CanvasPanel.h>
#include "TacticalHUD.generated.h"

class UButton;
class UTextBlock;
class ASoldierUnit;

UCLASS()
class COMBATCOMMANDOS_API UTacticalHUD : public UUserWidget {
	GENERATED_BODY()

public:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MoveButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ShootButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> GrenadeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TurnInfoText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TurnFrameImage;

	UPROPERTY(BlueprintReadWrite, meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> EndPanel;

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UFUNCTION(BlueprintCallable)
	void ChangeTurnHud(int32 ActivePlayer);

private:
	UFUNCTION()
	void OnMoveClicked();

	UFUNCTION()
	void OnShootClicked();

	UFUNCTION()
	void OnGrenadeClicked();

	void RefreshHUDTexts();
	void UpdateActionButtonsScale();
};