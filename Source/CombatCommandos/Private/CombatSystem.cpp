#include "CombatSystem.h"
#include "TacticalGrid.h"
#include "SoldierUnit.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

void UCombatSystem::Initialize(ATacticalGrid* InGrid) {
  TacticalGrid = InGrid;
}

EShotCoverImpact UCombatSystem::GetShotCoverImpact(const ASoldierUnit* Attacker, const ASoldierUnit* Target) const {
  if (!TacticalGrid || !Attacker || !Target) {
    return EShotCoverImpact::None;
  }

  if (!TacticalGrid->Tiles.IsValidIndex(Attacker->CurrentTileIndex) ||
    !TacticalGrid->Tiles.IsValidIndex(Target->CurrentTileIndex)) {
    return EShotCoverImpact::None;
  }

  const FGridTile3D& AttackerTile = TacticalGrid->Tiles[Attacker->CurrentTileIndex];
  const FGridTile3D& TargetTile = TacticalGrid->Tiles[Target->CurrentTileIndex];

  const FVector StartWorld = TacticalGrid->GetTileWorldLocation(AttackerTile);
  const FVector EndWorld = TacticalGrid->GetTileWorldLocation(TargetTile);

  const float Distance2D = FVector::Dist2D(StartWorld, EndWorld);
  const int32 Steps = FMath::Max(1, FMath::CeilToInt(Distance2D / (TacticalGrid->TileSize * 0.25f)));

  EShotCoverImpact HighestCover = EShotCoverImpact::None;

  for (int32 i = 1; i < Steps; ++i) {
    const float Alpha = static_cast<float>(i) / static_cast<float>(Steps);
    const FVector SamplePoint = FMath::Lerp(StartWorld, EndWorld, Alpha);

    const int32 GridX = FMath::FloorToInt((SamplePoint.X - TacticalGrid->GetActorLocation().X) / TacticalGrid->TileSize);
    const int32 GridY = FMath::FloorToInt((SamplePoint.Y - TacticalGrid->GetActorLocation().Y) / TacticalGrid->TileSize);

    const int32 TargetLevelIdx = TacticalGrid->GetTileIndex3D(GridX, GridY, TargetTile.ElevationZ);
    const int32 AttackerLevelIdx = TacticalGrid->GetTileIndex3D(GridX, GridY, AttackerTile.ElevationZ);

    const int32 CheckIndices[2] = { TargetLevelIdx, AttackerLevelIdx };
    for (int32 Idx : CheckIndices) {
      if (!TacticalGrid->Tiles.IsValidIndex(Idx)) {
        continue;
      }

      const FGridTile3D& Tile = TacticalGrid->Tiles[Idx];
      if (Tile.TileType == EMapTileType::FullCover) {
        return EShotCoverImpact::FullCover;
      }
      if (Tile.TileType == EMapTileType::HalfCover) {
        HighestCover = EShotCoverImpact::HalfCover;
      }
    }
  }

  return HighestCover;
}

float UCombatSystem::GetCoverMissChance(EShotCoverImpact CoverImpact) const {
  switch (CoverImpact) {
  case EShotCoverImpact::HalfCover:
    return 0.25f;
  case EShotCoverImpact::FullCover:
    return 0.50f;
  default:
    return 0.0f;
  }
}

int32 UCombatSystem::CalculateTileDistance(int32 TileAIndex, int32 TileBIndex) const {
  if (!TacticalGrid || !TacticalGrid->Tiles.IsValidIndex(TileAIndex) || !TacticalGrid->Tiles.IsValidIndex(TileBIndex)) {
    return INDEX_NONE;
  }

  const FGridTile3D& TileA = TacticalGrid->Tiles[TileAIndex];
  const FGridTile3D& TileB = TacticalGrid->Tiles[TileBIndex];

  return FMath::Abs(TileA.GridX - TileB.GridX) + FMath::Abs(TileA.GridY - TileB.GridY);
}

bool UCombatSystem::CheckLineOfSight(int32 FromTileIndex, int32 ToTileIndex) const {
  if (!TacticalGrid || !TacticalGrid->Tiles.IsValidIndex(FromTileIndex) || !TacticalGrid->Tiles.IsValidIndex(ToTileIndex)) {
    return false;
  }

  UWorld* World = TacticalGrid->GetWorld();
  if (!World) {
    return false;
  }

  const FGridTile3D& FromTile = TacticalGrid->Tiles[FromTileIndex];
  const FGridTile3D& ToTile = TacticalGrid->Tiles[ToTileIndex];

  const FVector EyeOffset(0.0f, 0.0f, TacticalGrid->ElevationStepHeight * 0.8f);
  const FVector Start = TacticalGrid->GetTileWorldLocation(FromTile) + EyeOffset;
  const FVector End = TacticalGrid->GetTileWorldLocation(ToTile) + EyeOffset;

  FCollisionQueryParams QueryParams;
  if (FromTile.OccupyingSoldier) {
    QueryParams.AddIgnoredActor(FromTile.OccupyingSoldier);
  }
  if (ToTile.OccupyingSoldier) {
    QueryParams.AddIgnoredActor(ToTile.OccupyingSoldier);
  }

  FHitResult Hit;
  const bool bBlocked = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams);
  return !bBlocked;
}

bool UCombatSystem::CanAttackTarget(ASoldierUnit* Attacker, ASoldierUnit* Target) const {
  if (!Attacker || !Target || !TacticalGrid) {
    return false;
  }

  if (Attacker->CurrentHP <= 0 || Target->CurrentHP <= 0 || Attacker->OwnerID == Target->OwnerID) {
    return false;
  }

  const int32 Dist = CalculateTileDistance(Attacker->CurrentTileIndex, Target->CurrentTileIndex);
  if (Dist == INDEX_NONE || Dist < Attacker->GetMinFiringRange() || Dist > Attacker->GetMaxFiringRange()) {
    return false;
  }

  return CheckLineOfSight(Attacker->CurrentTileIndex, Target->CurrentTileIndex);
}

bool UCombatSystem::ResolveAttack(ASoldierUnit* Attacker, ASoldierUnit* Target) {
  if (!Attacker || !Target || Attacker->CurrentHP <= 0 || Target->CurrentHP <= 0) {
    return false;
  }

  if (!CanAttackTarget(Attacker, Target)) {
    return false;
  }

  const EShotCoverImpact CoverImpact = GetShotCoverImpact(Attacker, Target);
  const float MissChance = GetCoverMissChance(CoverImpact);
  if (MissChance > 0.0f && FMath::FRand() < MissChance) {
    return true;
  }

  const float Damage = Attacker->GetBaseDamage();
  Target->CurrentHP = FMath::Max(0, Target->CurrentHP - FMath::RoundToInt(Damage));
  return true;
}

TArray<int32> UCombatSystem::GetGrenadeAffectedTiles(int32 TargetTileIndex, int32 Radius) const {
  TArray<int32> Affected;
  if (!TacticalGrid || !TacticalGrid->Tiles.IsValidIndex(TargetTileIndex)) {
    return Affected;
  }

  const FGridTile3D& Center = TacticalGrid->Tiles[TargetTileIndex];

  for (int32 DY = -Radius; DY <= Radius; ++DY) {
    for (int32 DX = -Radius; DX <= Radius; ++DX) {
      if (FMath::Abs(DX) + FMath::Abs(DY) > Radius) {
        continue;
      }

      const int32 CandidateIdx = TacticalGrid->GetTileIndex3D(Center.GridX + DX, Center.GridY + DY, Center.ElevationZ);
      if (TacticalGrid->Tiles.IsValidIndex(CandidateIdx) && TacticalGrid->Tiles[CandidateIdx].TileType != EMapTileType::EmptyAir) {
        Affected.Add(CandidateIdx);
      }
    }
  }

  return Affected;
}

bool UCombatSystem::ResolveGrenade(ASoldierUnit* Thrower, int32 TargetTileIndex) {
  if (!Thrower || !TacticalGrid || Thrower->CurrentHP <= 0 || Thrower->RemainingGrenades <= 0) {
    return false;
  }

  const int32 Dist = CalculateTileDistance(Thrower->CurrentTileIndex, TargetTileIndex);
  if (Dist == INDEX_NONE || Dist > Thrower->GetMaxFiringRange()) {
    return false;
  }

  const TArray<int32> AffectedTiles = GetGrenadeAffectedTiles(TargetTileIndex, Thrower->GetGrenadeRadius());
  if (AffectedTiles.Num() == 0) {
    return false;
  }

  Thrower->RemainingGrenades = FMath::Max(0, Thrower->RemainingGrenades - 1);

  for (const int32 TileIdx : AffectedTiles) {
    ASoldierUnit* Victim = TacticalGrid->Tiles[TileIdx].OccupyingSoldier;
    if (Victim && Victim->CurrentHP > 0) {
      Victim->TakeDamageAmount(Thrower->GetBaseDamage());
    }
  }

  return true;
}