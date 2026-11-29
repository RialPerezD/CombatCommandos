#include "TacticalPlayerController.h"
#include "EngineUtils.h"
#include "TacticalGrid.h"
#include "SoldierUnit.h"
#include "MatchGameMode.h"
#include "TurnManager.h"

ATacticalPlayerController::ATacticalPlayerController() {
	PrimaryActorTick.bCanEverTick = true;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	DefaultMouseCursor = EMouseCursor::Crosshairs;
}

void ATacticalPlayerController::BeginPlay() {
	Super::BeginPlay();

	for (TActorIterator<ATacticalGrid> It(GetWorld()); It; ++It) {
		TacticalGrid = *It;
		break;
	}
}

void ATacticalPlayerController::Tick(float DeltaSeconds) {
	Super::Tick(DeltaSeconds);
	UpdateCursorHover();
}

void ATacticalPlayerController::UpdateCursorHover() {
	HoveredUnit = nullptr;
	HoveredTileIndex = INDEX_NONE;

	if (!TacticalGrid) {
		return;
	}

	FHitResult HitResult;
	if (!GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), true, HitResult)) {
		return;
	}

	if (ASoldierUnit* HitUnit = Cast<ASoldierUnit>(HitResult.GetActor())) {
		HoveredUnit = HitUnit;
		HoveredTileIndex = HitUnit->CurrentTileIndex;
		return;
	}

	HoveredTileIndex = FindTileIndexFromHitLocation(HitResult.ImpactPoint);
}

int32 ATacticalPlayerController::FindTileIndexFromHitLocation(const FVector& HitLocation) const {
	if (!TacticalGrid || TacticalGrid->Tiles.Num() == 0) {
		return INDEX_NONE;
	}

	const FVector Origin = TacticalGrid->GetActorLocation();
	const int32 X = FMath::FloorToInt((HitLocation.X - Origin.X) / TacticalGrid->TileSize);
	const int32 Y = FMath::FloorToInt((HitLocation.Y - Origin.Y) / TacticalGrid->TileSize);

	int32 BestIndex = INDEX_NONE;
	float BestZDiff = TNumericLimits<float>::Max();

	for (int32 Z = 0; Z < TacticalGrid->ElevationLevels; ++Z) {
		const int32 CandidateIdx = TacticalGrid->GetTileIndex3D(X, Y, Z);
		if (!TacticalGrid->Tiles.IsValidIndex(CandidateIdx)) {
			continue;
		}

		const FGridTile3D& Tile = TacticalGrid->Tiles[CandidateIdx];
		if (Tile.TileType == EMapTileType::EmptyAir) {
			continue;
		}

		const FVector TileCenter = TacticalGrid->GetTileWorldLocation(Tile);
		const float ZDiff = FMath::Abs(HitLocation.Z - TileCenter.Z);
		if (ZDiff < BestZDiff) {
			BestZDiff = ZDiff;
			BestIndex = CandidateIdx;
		}
	}

	return BestIndex;
}

void ATacticalPlayerController::HandleLeftClick() {
	AMatchGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMatchGameMode>() : nullptr;
	if (!GameMode || !GameMode->TurnManager || GameMode->MatchState != EMatchState::ActiveTurn) {
		return;
	}

	const int32 ActivePlayer = GameMode->TurnManager->ActivePlayerID;

	if (HoveredUnit && HoveredUnit->OwnerID == ActivePlayer && HoveredUnit->CurrentHP > 0) {
		SelectedUnit = HoveredUnit;
		return;
	}

	if (SelectedUnit && SelectedUnit->OwnerID == ActivePlayer && HoveredTileIndex != INDEX_NONE) {
		if (GameMode->TryMoveUnitToTile(SelectedUnit, HoveredTileIndex, 1)) {
			SelectedUnit = nullptr;
		}
	}
}

void ATacticalPlayerController::ClearSelection() {
	SelectedUnit = nullptr;
}