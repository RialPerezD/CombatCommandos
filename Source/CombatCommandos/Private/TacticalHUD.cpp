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
}

void UTacticalHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime) {
	Super::NativeTick(MyGeometry, InDeltaTime);
	RefreshHUDTexts();
}

void UTacticalHUD::OnMoveClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Move);
	}
}

void UTacticalHUD::OnShootClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Shoot);
	}
}

void UTacticalHUD::OnGrenadeClicked() {
	if (ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer())) {
		PC->SetActionMode(ETacticalActionMode::Grenade);
	}
}

void UTacticalHUD::RefreshHUDTexts() {
	UWorld* World = GetWorld();
	AMatchGameMode* GameMode = World ? World->GetAuthGameMode<AMatchGameMode>() : nullptr;
	ATacticalPlayerController* PC = Cast<ATacticalPlayerController>(GetOwningPlayer());

	if (TurnInfoText && GameMode && GameMode->TurnManager) {
		if (GameMode->MatchState == EMatchState::MatchEnd) {
			TurnInfoText->SetText(FText::FromString(FString::Printf(TEXT("VICTORIA: JUGADOR %d"), GameMode->WinnerPlayerID)));
		} else {
			TurnInfoText->SetText(FText::FromString(FString::Printf(
				TEXT("Turno %d - Jugador %d | Colina: P%d (%d)"),
				GameMode->TurnManager->TurnNumber,
				GameMode->TurnManager->ActivePlayerID,
				GameMode->TurnManager->HillControllingPlayerID == INDEX_NONE ? 0 : GameMode->TurnManager->HillControllingPlayerID,
				GameMode->TurnManager->HillHoldTurns
			)));
		}
	}

	if (UnitInfoText && PC) {
		if (ASoldierUnit* Unit = PC->SelectedUnit) {
			const TCHAR* ModeName = TEXT("Move");
			if (PC->CurrentActionMode == ETacticalActionMode::Shoot) {
				ModeName = TEXT("Shoot");
			} else if (PC->CurrentActionMode == ETacticalActionMode::Grenade) {
				ModeName = TEXT("Grenade");
			}

			UnitInfoText->SetText(FText::FromString(FString::Printf(
				TEXT("HP: %d | Granadas: %d | Modo: %s"),
				Unit->CurrentHP,
				Unit->RemainingGrenades,
				ModeName
			)));
		} else {
			UnitInfoText->SetText(FText::FromString(TEXT("Ninguna unidad seleccionada")));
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