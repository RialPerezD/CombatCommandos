#include "TacticalHUD.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "TacticalPlayerController.h"
#include "MatchGameMode.h"
#include "TurnManager.h"
#include "SoldierUnit.h"

void UTacticalHUD::NativeConstruct() {
	Super::NativeConstruct();

	if (MoveButton) {
		MoveButton->OnClicked.AddDynamic(this, &UTacticalHUD::OnMoveClicked);
	}
	if (ShootButton) {
		ShootButton->OnClicked.AddDynamic(this, &UTacticalHUD::OnShootClicked);
	}
	if (GrenadeButton) {
		GrenadeButton->OnClicked.AddDynamic(this, &UTacticalHUD::OnGrenadeClicked);
	}

	ChangeTurnHud(2);
	UpdateActionButtonsScale();
}

void UTacticalHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime) {
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshHUDTexts();
	UpdateActionButtonsScale();
}

void UTacticalHUD::OnMoveClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Move);
	}
	UpdateActionButtonsScale();
}

void UTacticalHUD::OnShootClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Shoot);
	}
	UpdateActionButtonsScale();
}

void UTacticalHUD::OnGrenadeClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Grenade);
	}
	UpdateActionButtonsScale();
}

void UTacticalHUD::RefreshHUDTexts() {
	UWorld* World = GetWorld();
	AMatchGameMode* GameMode = World ? World->GetAuthGameMode<AMatchGameMode>() : nullptr;
	ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer());

	if (TurnInfoText && GameMode && GameMode->TurnManager) {
		if (GameMode->MatchState == EMatchState::MatchEnd) {
			TurnInfoText->SetText(FText::FromString(FString::Printf(TEXT("VICTORIA: JUGADOR %d"), GameMode->WinnerPlayerID)));
			EndPanel->SetVisibility(ESlateVisibility::Visible);
		} else {
			TurnInfoText->SetText(FText::FromString(FString::Printf(
				TEXT("Turn %d | Hill: P%d (%d/7)"),
				GameMode->TurnManager->TurnNumber,
				GameMode->TurnManager->HillControllingPlayerID == INDEX_NONE ? 0 : GameMode->TurnManager->HillControllingPlayerID,
				GameMode->TurnManager->HillHoldTurns
			)));
		}
	}
}

void UTacticalHUD::ChangeTurnHud(int32 ActivePlayer) {
	if (!TurnFrameImage) {
		return;
	}

	FLinearColor TurnColor = FLinearColor::White;
	if (ActivePlayer == 1) {
		TurnColor = FLinearColor::Red;
	} else if (ActivePlayer == 2) {
		TurnColor = FLinearColor::Blue;
	}

	TurnFrameImage->SetColorAndOpacity(TurnColor);
}

void UTacticalHUD::UpdateActionButtonsScale() {
	ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer());
	const ETacticalActionMode ActiveMode = PC ? PC->CurrentActionMode : ETacticalActionMode::Move;

	const FVector2D NormalScale(1.0f, 1.0f);
	const FVector2D SelectedScale(0.75f, 0.75f);

	if (MoveButton) {
		MoveButton->SetRenderScale(ActiveMode == ETacticalActionMode::Move ? SelectedScale : NormalScale);
	}
	if (ShootButton) {
		ShootButton->SetRenderScale(ActiveMode == ETacticalActionMode::Shoot ? SelectedScale : NormalScale);
	}
	if (GrenadeButton) {
		GrenadeButton->SetRenderScale(ActiveMode == ETacticalActionMode::Grenade ? SelectedScale : NormalScale);
	}
}