#include "TurnManager.h"

void UTurnManager::InitializeTurns(int32 StartingPlayerID) {
	ActivePlayerID = StartingPlayerID;
	TurnNumber = 1;
	HillControllingPlayerID = INDEX_NONE;
	HillHoldTurns = 0;
}

void UTurnManager::SwitchActivePlayer() {
	ActivePlayerID = (ActivePlayerID == 1) ? 2 : 1;
	++TurnNumber;
}

void UTurnManager::UpdateHillCapture(int32 CurrentHillHolderPlayerID) {
	if (CurrentHillHolderPlayerID != 1 && CurrentHillHolderPlayerID != 2) {
		HillControllingPlayerID = INDEX_NONE;
		HillHoldTurns = 0;
		return;
	}

	if (HillControllingPlayerID == CurrentHillHolderPlayerID) {
		++HillHoldTurns;
	} else {
		HillControllingPlayerID = CurrentHillHolderPlayerID;
		HillHoldTurns = 1;
	}
}