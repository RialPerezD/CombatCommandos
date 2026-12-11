#include "TacticalPlayerController.h"
#include "EngineUtils.h"
#include "TacticalGrid.h"
#include "SoldierUnit.h"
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
  const FVector BaseZOffset(0.0f, 0.0f, 5.0f);
  const FVector Layer0ExtraOffset(0.0f, 0.0f, 20.0f);

  auto GetTileFeedbackLocation = [&](int32 TileIdx) -> FVector {
    const FGridTile3D& Tile = TacticalGrid->Tiles[TileIdx];
    const FVector Extra = (Tile.ElevationZ == 0) ? Layer0ExtraOffset : FVector::ZeroVector;
    return TacticalGrid->GetTileWorldLocation(Tile) + BaseZOffset + Extra;
    };

  auto GetUnitAimLocation = [&](const ASoldierUnit* Unit) -> FVector {
    FVector BaseLoc = Unit->GetActorLocation();
    if (TacticalGrid->Tiles.IsValidIndex(Unit->CurrentTileIndex)) {
      const FGridTile3D& UnitTile = TacticalGrid->Tiles[Unit->CurrentTileIndex];
      const FVector Extra = (UnitTile.ElevationZ == 0) ? Layer0ExtraOffset : FVector::ZeroVector;
      BaseLoc = TacticalGrid->GetTileWorldLocation(UnitTile) + BaseZOffset + Extra;
    }
    return BaseLoc + FVector(0.0f, 0.0f, TacticalGrid->ElevationStepHeight * 0.6f);
    };

  if (CurrentActionMode == ETacticalActionMode::Move) {
    DrawMoveFeedback(World, BoxExtent, GetTileFeedbackLocation);
  } else if (CurrentActionMode == ETacticalActionMode::Shoot) {
    if (HoveredUnit && HoveredUnit->OwnerID != SelectedUnit->OwnerID) {
      DrawAimFeedback(World, GameMode, HoveredUnit);
    }
  } else if (CurrentActionMode == ETacticalActionMode::Grenade) {
    if (HoveredTileIndex != INDEX_NONE && GameMode->CombatSystem && SelectedUnit->RemainingGrenades > 0) {
      const TArray<int32> Affected = GameMode->CombatSystem->GetGrenadeAffectedTiles(HoveredTileIndex, SelectedUnit->GetGrenadeRadius());
      for (const int32 TileIdx : Affected) {
        if (TacticalGrid->Tiles.IsValidIndex(TileIdx)) {
          DrawDebugBox(World, GetTileFeedbackLocation(TileIdx), BoxExtent, FColor::Orange, false, -1.0f, 0, 2.5f);
        }
      }
    }
  }
}

void ATacticalPlayerController::DrawAimFeedback(UWorld* World, AMatchGameMode* GameMode, ASoldierUnit* TargetUnit) const {
  if (!World || !GameMode || !GameMode->CombatSystem || !SelectedUnit || !TargetUnit) {
    return;
  }

  const bool bCanHit = GameMode->CombatSystem->CanAttackTarget(SelectedUnit, TargetUnit);
  const EShotCoverImpact CoverImpact = GameMode->CombatSystem->GetShotCoverImpact(SelectedUnit, TargetUnit);

  const float AimHeightOffset = TacticalGrid ? (TacticalGrid->ElevationStepHeight * 0.6f) : 60.0f;
  const FVector Start = SelectedUnit->GetActorLocation() + FVector(0.0f, 0.0f, AimHeightOffset);
  const FVector End = TargetUnit->GetActorLocation() + FVector(0.0f, 0.0f, AimHeightOffset);

  FVector LineEnd = End;
  bool bBlockedByObstacle = false;

  FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(TacticalAimTrace), true);
  TraceParams.AddIgnoredActor(SelectedUnit);
  TraceParams.AddIgnoredActor(TargetUnit);

  FHitResult BlockHit;
  if (World->LineTraceSingleByChannel(BlockHit, Start, End, ECC_Visibility, TraceParams)) {
    if (BlockHit.bBlockingHit) {
      LineEnd = BlockHit.ImpactPoint;
      bBlockedByObstacle = true;
    }
  }

  if (bCanHit) {
    const FColor HitColor = (CoverImpact != EShotCoverImpact::None) ? FColor::Blue : FColor::Green;
    const float HitWidth = (CoverImpact != EShotCoverImpact::None) ? 3.0f : 1.5f;
    DrawDebugLine(World, Start, End, HitColor, false, -1.0f, 0, HitWidth);
  } else {
    const float ThickLineWidth = 6.0f;
    DrawDebugLine(World, Start, LineEnd, FColor::Red, false, -1.0f, 0, ThickLineWidth);

    if (bBlockedByObstacle) {
      DrawDebugPoint(World, LineEnd, 10.0f, FColor::Red, false, -1.0f, 0);
    }
  }
}

void ATacticalPlayerController::DrawMoveFeedback(UWorld* World, const FVector& BoxExtent, const TFunctionRef<FVector(int32)>& GetTileFeedbackLocation) const {
  if (!World || !TacticalGrid || !SelectedUnit) {
    return;
  }

  const TArray<int32> Reachable = TacticalGrid->GetReachableTiles(SelectedUnit->CurrentTileIndex, SelectedUnit->GetMovementRange(), 1);
  for (const int32 TileIdx : Reachable) {
    if (TacticalGrid->Tiles.IsValidIndex(TileIdx)) {
      DrawDebugBox(World, GetTileFeedbackLocation(TileIdx), BoxExtent, FColor::Green, false, -1.0f, 0, 2.0f);
    }
  }

  if (Reachable.Contains(HoveredTileIndex) &&
    TacticalGrid->Tiles.IsValidIndex(HoveredTileIndex) &&
    TacticalGrid->Tiles.IsValidIndex(SelectedUnit->CurrentTileIndex)) {
    DrawDebugBox(World, GetTileFeedbackLocation(HoveredTileIndex), BoxExtent * 1.1f, FColor::Blue, false, -1.0f, 0, 3.0f);

    const FGridTile3D& StartTile = TacticalGrid->Tiles[SelectedUnit->CurrentTileIndex];
    const FGridTile3D& GoalTile = TacticalGrid->Tiles[HoveredTileIndex];

    const int32 DeltaX = GoalTile.GridX - StartTile.GridX;
    const int32 DeltaY = GoalTile.GridY - StartTile.GridY;
    const int32 Steps = FMath::Max(FMath::Abs(DeltaX), FMath::Abs(DeltaY));
    const FVector PathZLift(0.0f, 0.0f, 10.0f);

    FVector PrevLoc = GetTileFeedbackLocation(SelectedUnit->CurrentTileIndex) + PathZLift;

    for (int32 Step = 1; Step <= Steps; ++Step) {
      const float Alpha = static_cast<float>(Step) / static_cast<float>(Steps);
      const int32 CurrX = FMath::RoundToInt(StartTile.GridX + DeltaX * Alpha);
      const int32 CurrY = FMath::RoundToInt(StartTile.GridY + DeltaY * Alpha);
      const int32 CurrZ = FMath::RoundToInt(FMath::Lerp(static_cast<float>(StartTile.ElevationZ), static_cast<float>(GoalTile.ElevationZ), Alpha));

      const int32 StepTileIdx = TacticalGrid->GetTileIndex3D(CurrX, CurrY, CurrZ);
      if (!TacticalGrid->Tiles.IsValidIndex(StepTileIdx)) {
        continue;
      }

      const FVector CurrLoc = GetTileFeedbackLocation(StepTileIdx) + PathZLift;
      DrawDebugLine(World, PrevLoc, CurrLoc, FColor::Cyan, false, -1.0f, 0, 3.0f);
      if (Step < Steps) {
        DrawDebugSphere(World, CurrLoc, 10.0f, 8, FColor::Cyan, false, -1.0f, 0, 1.5f);
      }
      PrevLoc = CurrLoc;
    }
  }
}