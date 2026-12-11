#include "MatchGameMode.h"
#include "EngineUtils.h"
#include "TacticalGrid.h"
#include "SoldierUnit.h"
#include "TurnManager.h"
#include "DataAssets/MapData.h"

AMatchGameMode::AMatchGameMode() {
	PrimaryActorTick.bCanEverTick = false;
	SoldierUnitClass = ASoldierUnit::StaticClass();
}

void AMatchGameMode::BeginPlay() {
	Super::BeginPlay();

	TurnManager = NewObject<UTurnManager>(this);
	TurnManager->InitializeTurns(1);

	for (TActorIterator<ATacticalGrid> It(GetWorld()); It; ++It) {
		TacticalGrid = *It;
		break;
	}

	if (TacticalGrid && TacticalGrid->MapAsset) {
		StartMatch(TacticalGrid);
	}
}

void AMatchGameMode::StartMatch(ATacticalGrid* InGrid) {
	TacticalGrid = InGrid;
	if (!TacticalGrid || !TacticalGrid->MapAsset) {
		return;
	}

	if (TacticalGrid->Tiles.Num() == 0) {
		TacticalGrid->LoadFromMapData(TacticalGrid->MapAsset);
	}

	if (!CombatSystem) {
		CombatSystem = NewObject<UCombatSystem>(this);
	}
	CombatSystem->Initialize(TacticalGrid);

	MatchState = EMatchState::MatchSetup;
	WinnerPlayerID = INDEX_NONE;

	P1Squad.Reset();
	P2Squad.Reset();

	if (!TurnManager) {
		TurnManager = NewObject<UTurnManager>(this);
	}
	TurnManager->InitializeTurns(1);

	SpawnSquadEntries(TacticalGrid->MapAsset->Player1Spawns, P1Squad);
	SpawnSquadEntries(TacticalGrid->MapAsset->Player2Spawns, P2Squad);

	MatchState = EMatchState::ActiveTurn;
}

void AMatchGameMode::SpawnSquadEntries(const TArray<FSquadSpawnEntry>& Entries, TArray<TObjectPtr<ASoldierUnit>>& OutSquad) {
	UWorld* World = GetWorld();
	if (!World || !TacticalGrid || !SoldierUnitClass) {
		return;
	}

	for (const FSquadSpawnEntry& Entry : Entries) {
		if (!Entry.Archetype) {
			continue;
		}

		const int32 TileIdx = TacticalGrid->GetTileIndex3D(Entry.SpawnGridX, Entry.SpawnGridY, Entry.SpawnElevationZ);
		if (!TacticalGrid->Tiles.IsValidIndex(TileIdx)) {
			continue;
		}

		FGridTile3D& Tile = TacticalGrid->Tiles[TileIdx];
		if (Tile.OccupyingSoldier != nullptr) {
			continue;
		}

		FVector SpawnOffset = FVector::ZeroVector;
		switch (Entry.SpawnElevationZ) {
		case 0:
			SpawnOffset = FVector(0.0f, 0.0f, 28.0f);
			break;
		case 1:
			SpawnOffset = FVector(0.0f, 0.0f, 9.0f);
			break;
		case 2:
			SpawnOffset = FVector(0.0f, 0.0f, -11.0f);
			break;
		default:
			SpawnOffset = FVector::ZeroVector;
			break;
		}

		const FVector SpawnLocation = TacticalGrid->GetTileWorldLocation(Tile) + SpawnOffset;
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		UClass* ClassToSpawn = Entry.Archetype->UnitBlueprintClass ? *Entry.Archetype->UnitBlueprintClass : *SoldierUnitClass;
		if (!ClassToSpawn) {
			continue;
		}
		
		FRotator rota = Entry.PlayerID > 1 ? FRotator(0.0f, 180.0f, 0.0f) : FRotator::ZeroRotator;
		ASoldierUnit* NewUnit = World->SpawnActor<ASoldierUnit>(ClassToSpawn, SpawnLocation, rota, SpawnParams);
		if (NewUnit) {
			NewUnit->InitializeFromArchetype(Entry.Archetype, Entry.PlayerID, TileIdx);
			NewUnit->MoveToTile(TileIdx, SpawnLocation);
			Tile.OccupyingSoldier = NewUnit;
			OutSquad.Add(NewUnit);
		}
	}
}

void AMatchGameMode::CleanupDefeatedUnits() {
	auto CleanList = [this](TArray<TObjectPtr<ASoldierUnit>>& Squad) {
		for (int32 i = Squad.Num() - 1; i >= 0; --i) {
			ASoldierUnit* Unit = Squad[i];
			if (!Unit || Unit->CurrentHP <= 0) {
				if (Unit && TacticalGrid && TacticalGrid->Tiles.IsValidIndex(Unit->CurrentTileIndex)) {
					if (TacticalGrid->Tiles[Unit->CurrentTileIndex].OccupyingSoldier == Unit) {
						TacticalGrid->Tiles[Unit->CurrentTileIndex].OccupyingSoldier = nullptr;
					}
				}
				if (Unit) {
					Unit->Destroy();
				}
				Squad.RemoveAt(i);
			}
		}
		};

	CleanList(P1Squad);
	CleanList(P2Squad);
}

int32 AMatchGameMode::EvaluateHillHolder() const {
	if (!TacticalGrid) {
		return INDEX_NONE;
	}

	bool bP1Present = false;
	bool bP2Present = false;

	for (const FGridTile3D& Tile : TacticalGrid->Tiles) {
		if (!Tile.bIsHillZone || !Tile.OccupyingSoldier || Tile.OccupyingSoldier->CurrentHP <= 0) {
			continue;
		}

		if (Tile.OccupyingSoldier->OwnerID == 1) {
			bP1Present = true;
		} else if (Tile.OccupyingSoldier->OwnerID == 2) {
			bP2Present = true;
		}
	}

	if (bP1Present && !bP2Present) {
		return 1;
	}
	if (bP2Present && !bP1Present) {
		return 2;
	}

	return INDEX_NONE;
}

int32 AMatchGameMode::EvaluateVictoryCondition() const {
	if (P1Squad.Num() <= 0 && P2Squad.Num() > 0) {
		return 2;
	}
	if (P2Squad.Num() <= 0 && P1Squad.Num() > 0) {
		return 1;
	}

	if (TacticalGrid && TacticalGrid->MapAsset && TurnManager) {
		if (TurnManager->HillControllingPlayerID != INDEX_NONE &&
			TurnManager->HillHoldTurns >= TacticalGrid->MapAsset->HillTargetTurns) {
			return TurnManager->HillControllingPlayerID;
		}
	}

	return INDEX_NONE;
}

void AMatchGameMode::CompleteUnitActionAndAdvanceTurn() {
	if (MatchState != EMatchState::ActiveTurn || !TurnManager) {
		return;
	}

	CleanupDefeatedUnits();

	const int32 HillHolder = EvaluateHillHolder();
	TurnManager->UpdateHillCapture(HillHolder);

	MatchState = EMatchState::VictoryEvaluation;
	const int32 PotentialWinner = EvaluateVictoryCondition();
	if (PotentialWinner != INDEX_NONE) {
		WinnerPlayerID = PotentialWinner;
		MatchState = EMatchState::MatchEnd;
		return;
	}

	TurnManager->SwitchActivePlayer();
	MatchState = EMatchState::ActiveTurn;
}

bool AMatchGameMode::TryMoveUnitToTile(ASoldierUnit* Unit, int32 TargetTileIndex, int32 MaxStepHeight) {
	if (MatchState != EMatchState::ActiveTurn || !Unit || !TacticalGrid || !TurnManager) {
		return false;
	}

	if (Unit->OwnerID != TurnManager->ActivePlayerID || Unit->CurrentHP <= 0) {
		return false;
	}

	if (!TacticalGrid->Tiles.IsValidIndex(Unit->CurrentTileIndex) || !TacticalGrid->Tiles.IsValidIndex(TargetTileIndex)) {
		return false;
	}

	if (Unit->CurrentTileIndex == TargetTileIndex) {
		return false;
	}

	FGridTile3D& OldTile = TacticalGrid->Tiles[Unit->CurrentTileIndex];
	FGridTile3D& NewTile = TacticalGrid->Tiles[TargetTileIndex];

	if (NewTile.OccupyingSoldier != nullptr) {
		return false;
	}

	if (OldTile.OccupyingSoldier == Unit) {
		OldTile.OccupyingSoldier = nullptr;
	}

	NewTile.OccupyingSoldier = Unit;


	FVector SpawnOffset = FVector::ZeroVector;
	switch (NewTile.ElevationZ) {
	case 0:
		SpawnOffset = FVector(0.0f, 0.0f, 28.0f);
		break;
	case 1:
		SpawnOffset = FVector(0.0f, 0.0f, 9.0f);
		break;
	case 2:
		SpawnOffset = FVector(0.0f, 0.0f, -11.0f);
		break;
	default:
		SpawnOffset = FVector::ZeroVector;
		break;
	}
	const FVector DestLocation = TacticalGrid->GetTileWorldLocation(NewTile) + SpawnOffset;
	Unit->MoveToTile(TargetTileIndex, DestLocation);

	CompleteUnitActionAndAdvanceTurn();
	return true;
}

bool AMatchGameMode::TryAttackTarget(ASoldierUnit* Attacker, ASoldierUnit* Target) {
	if (MatchState != EMatchState::ActiveTurn || !Attacker || !Target || !TurnManager || !CombatSystem) {
		return false;
	}

	if (Attacker->OwnerID != TurnManager->ActivePlayerID) {
		return false;
	}

	if (!CombatSystem->ResolveAttack(Attacker, Target)) {
		return false;
	}

	CompleteUnitActionAndAdvanceTurn();
	return true;
}

bool AMatchGameMode::TryThrowGrenade(ASoldierUnit* Thrower, int32 TargetTileIndex) {
	if (MatchState != EMatchState::ActiveTurn || !Thrower || !TurnManager || !CombatSystem) {
		return false;
	}

	if (Thrower->OwnerID != TurnManager->ActivePlayerID) {
		return false;
	}

	if (!CombatSystem->ResolveGrenade(Thrower, TargetTileIndex)) {
		return false;
	}

	CompleteUnitActionAndAdvanceTurn();
	return true;
}

