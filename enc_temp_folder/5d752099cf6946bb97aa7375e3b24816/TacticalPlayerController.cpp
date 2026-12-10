#include "TacticalPlayerController.h"
#include "EngineUtils.h"
#include "TacticalGrid.h"
#include "SoldierUnit.h"
#include "MatchGameMode.h"
#include "TurnManager.h"
#include "CombatSystem.h"
#include "DrawDebugHelpers.h"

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

  if (IsLocalController() && HUDWidgetClass) {
    HUDWidgetInstance = CreateWidget<UTacticalHUD>(this, HUDWidgetClass);
    if (HUDWidgetInstance) {
      HUDWidgetInstance->AddToViewport();
    }
  }
}

void ATacticalPlayerController::Tick(float DeltaSeconds) {
  Super::Tick(DeltaSeconds);
  UpdateCursorHover();
  DrawActionFeedback();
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

void ATacticalPlayerController::ClearSelection() {
  SelectedUnit = nullptr;
}

void ATacticalPlayerController::SetActionMode(ETacticalActionMode NewMode) {
  CurrentActionMode = NewMode;
}

void ATacticalPlayerController::HandleLeftClick() {
  AMatchGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AMatchGameMode>() : nullptr;
  if (!GameMode || !GameMode->TurnManager || GameMode->MatchState != EMatchState::ActiveTurn) {
    return;
  }

  if (!HoveredUnit) {
    FHitResult ClickHit;
    if (GetHitResultUnderCursorByChannel(UEngineTypes::ConvertToTraceType(ECC_Visibility), true, ClickHit)) {
      HoveredUnit = Cast<ASoldierUnit>(ClickHit.GetActor());
      if (HoveredUnit) {
        HoveredTileIndex = HoveredUnit->CurrentTileIndex;
      }
    }
  }

  const int32 ActivePlayer = GameMode->TurnManager->ActivePlayerID;

  if (HoveredUnit && HoveredUnit->OwnerID == ActivePlayer && HoveredUnit->CurrentHP > 0) {
    SelectedUnit = HoveredUnit;
    CurrentActionMode = ETacticalActionMode::Move;
    return;
  }

  if (!SelectedUnit || SelectedUnit->OwnerID != ActivePlayer) {
    return;
  }

  if (CurrentActionMode == ETacticalActionMode::Move && HoveredTileIndex != INDEX_NONE) {
    if (GameMode->TryMoveUnitToTile(SelectedUnit, HoveredTileIndex, 1)) {
      SelectedUnit = nullptr;
    }
  } else if (CurrentActionMode == ETacticalActionMode::Shoot && HoveredUnit && HoveredUnit->OwnerID != ActivePlayer) {
    if (GameMode->TryAttackTarget(SelectedUnit, HoveredUnit)) {
      SelectedUnit = nullptr;
      CurrentActionMode = ETacticalActionMode::Move;
    }
  } else if (CurrentActionMode == ETacticalActionMode::Grenade && HoveredTileIndex != INDEX_NONE) {
    if (GameMode->TryThrowGrenade(SelectedUnit, HoveredTileIndex)) {
      SelectedUnit = nullptr;
      CurrentActionMode = ETacticalActionMode::Move;
    }
  }
}

void ATacticalPlayerController::DrawActionFeedback() {
  UWorld* World = GetWorld();
  AMatchGameMode* GameMode = World ? World->GetAuthGameMode<AMatchGameMode>() : nullptr;
  if (!World || !GameMode || !GameMode->TurnManager || !TacticalGrid || !SelectedUnit) {
    return;
  }

  if (GameMode->MatchState != EMatchState::ActiveTurn || SelectedUnit->OwnerID != GameMode->TurnManager->ActivePlayerID) {
    return;
  }

  const FVector BoxExtent(TacticalGrid->TileSize * 0.4f, TacticalGrid->TileSize * 0.4f, TacticalGrid->ElevationStepHeight * 0.08f);

  if (CurrentActionMode == ETacticalActionMode::Move) {
    const TArray<int32> Reachable = TacticalGrid->GetReachableTiles(SelectedUnit->CurrentTileIndex, SelectedUnit->GetMovementRange(), 1);
    for (const int32 TileIdx : Reachable) {
      if (TacticalGrid->Tiles.IsValidIndex(TileIdx)) {
        const FVector Loc = TacticalGrid->GetTileWorldLocation(TacticalGrid->Tiles[TileIdx]);
        DrawDebugBox(World, Loc, BoxExtent, FColor::Green, false, -1.0f, 0, 2.0f);
      }
    }

    if (Reachable.Contains(HoveredTileIndex) && TacticalGrid->Tiles.IsValidIndex(HoveredTileIndex)) {
      const FVector HoverLoc = TacticalGrid->GetTileWorldLocation(TacticalGrid->Tiles[HoveredTileIndex]);
      DrawDebugBox(World, HoverLoc, BoxExtent * 1.1f, FColor::Blue, false, -1.0f, 0, 3.0f);
    }
  } else if (CurrentActionMode == ETacticalActionMode::Shoot) {
    if (HoveredUnit && HoveredUnit->OwnerID != SelectedUnit->OwnerID && GameMode->CombatSystem) {
      const bool bCanHit = GameMode->CombatSystem->CanAttackTarget(SelectedUnit, HoveredUnit);
      const FVector Start = SelectedUnit->GetActorLocation() + FVector(0.0f, 0.0f, TacticalGrid->ElevationStepHeight * 0.6f);
      const FVector End = HoveredUnit->GetActorLocation() + FVector(0.0f, 0.0f, TacticalGrid->ElevationStepHeight * 0.6f);
      DrawDebugLine(World, Start, End, bCanHit ? FColor::Red : FColor::Silver, false, -1.0f, 0, 3.0f);
    }
  } else if (CurrentActionMode == ETacticalActionMode::Grenade) {
    if (HoveredTileIndex != INDEX_NONE && GameMode->CombatSystem && SelectedUnit->RemainingGrenades > 0) {
      const TArray<int32> Affected = GameMode->CombatSystem->GetGrenadeAffectedTiles(HoveredTileIndex, SelectedUnit->GetGrenadeRadius());
      for (const int32 TileIdx : Affected) {
        if (TacticalGrid->Tiles.IsValidIndex(TileIdx)) {
          const FVector Loc = TacticalGrid->GetTileWorldLocation(TacticalGrid->Tiles[TileIdx]);
          DrawDebugBox(World, Loc, BoxExtent, FColor::Orange, false, -1.0f, 0, 2.5f);
        }
      }
    }
  }
}