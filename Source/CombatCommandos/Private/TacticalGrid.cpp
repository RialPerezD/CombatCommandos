#include "TacticalGrid.h"

ATacticalGrid::ATacticalGrid() {
  PrimaryActorTick.bCanEverTick = false;
}

void ATacticalGrid::LoadFromMapData(UMapData* InMapData) {
  MapAsset = InMapData;
  if (!MapAsset) {
    return;
  }

  GridWidth = MapAsset->GridWidth;
  GridHeight = MapAsset->GridHeight;
  ElevationLevels = MapAsset->ElevationLevels;

  Tiles.Reset();
  Tiles.Reserve(GridWidth * GridHeight * ElevationLevels);

  for (int32 Z = 0; Z < ElevationLevels; ++Z) {
    for (int32 Y = 0; Y < GridHeight; ++Y) {
      for (int32 X = 0; X < GridWidth; ++X) {
        FGridTile3D Tile;
        Tile.Index = GetTileIndex3D(X, Y, Z);
        Tile.GridX = X;
        Tile.GridY = Y;
        Tile.ElevationZ = Z;
        Tile.TileType = EMapTileType::EmptyAir;
        Tile.bIsHillZone = false;
        Tile.OccupyingSoldier = nullptr;
        Tiles.Add(Tile);
      }
    }
  }

  for (const FMapTileConfig& Config : MapAsset->Tiles) {
    const int32 Idx = GetTileIndex3D(Config.GridX, Config.GridY, Config.ElevationZ);
    if (Tiles.IsValidIndex(Idx)) {
      Tiles[Idx].TileType = Config.TileType;
      Tiles[Idx].bIsHillZone = Config.bIsHillZone;
    }
  }

  if (bDebugMode) {
    DrawDebugTiles(300.0f);
  }
}

void ATacticalGrid::DrawDebugTiles(float Duration) const {
  UWorld* World = GetWorld();
  if (!World) {
    return;
  }

  const FVector BoxExtent(TileSize * 0.40f, TileSize * 0.40f, ElevationStepHeight * 0.4f);

  for (const FGridTile3D& Tile : Tiles) {
    if (Tile.TileType == EMapTileType::EmptyAir) {
      continue;
    }

    const FVector Center = GetTileWorldLocation(Tile);
    FColor Color = FColor::Cyan;

    if (Tile.bIsHillZone) {
      Color = FColor::Yellow;
    } else if (Tile.TileType == EMapTileType::HalfCover) {
      Color = FColor::Green;
    } else if (Tile.TileType == EMapTileType::FullCover) {
      Color = FColor::Orange;
    } else if (Tile.TileType == EMapTileType::Impassable) {
      Color = FColor::Red;
    } else if (Tile.TileType == EMapTileType::Ramp) {
      Color = FColor::Magenta;
    } else if (Tile.TileType == EMapTileType::Lake) {
      Color = FColor::Blue;
    }

    FColor SolidColor = Color;
    SolidColor.A = 110;

    DrawDebugSolidBox(World, Center, BoxExtent, SolidColor, false, Duration, 0);
    DrawDebugBox(World, Center, BoxExtent, Color, false, Duration, 0, 1.5f);
  }
}

int32 ATacticalGrid::GetTileIndex3D(int32 X, int32 Y, int32 Z) const {
  if (X < 0 || X >= GridWidth || Y < 0 || Y >= GridHeight || Z < 0 || Z >= ElevationLevels) {
    return INDEX_NONE;
  }
  return Z * (GridWidth * GridHeight) + Y * GridWidth + X;
}

FVector ATacticalGrid::GetTileWorldLocation(const FGridTile3D& Tile) const {
  const FVector Origin = GetActorLocation();
  const float WorldX = Origin.X + (Tile.GridX + 0.5f) * TileSize;
  const float WorldY = Origin.Y + (Tile.GridY + 0.5f) * TileSize;
  const float WorldZ = Origin.Z + Tile.ElevationZ * ElevationStepHeight;
  return FVector(WorldX, WorldY, WorldZ);
}

TArray<int32> ATacticalGrid::GetValidNeighbors3D(int32 TileIndex, int32 MaxStepHeight, bool bCheckHeadroom) const {
  TArray<int32> Neighbors;
  if (!Tiles.IsValidIndex(TileIndex)) {
    return Neighbors;
  }

  const FGridTile3D& Current = Tiles[TileIndex];
  const int32 DeltaX[4] = { 1, -1, 0, 0 };
  const int32 DeltaY[4] = { 0, 0, 1, -1 };

  for (int32 i = 0; i < 4; ++i) {
    const int32 NX = Current.GridX + DeltaX[i];
    const int32 NY = Current.GridY + DeltaY[i];

    for (int32 NZ = 0; NZ < ElevationLevels; ++NZ) {
      const int32 DeltaZ = NZ - Current.ElevationZ;
      if (FMath::Abs(DeltaZ) > MaxStepHeight) {
        continue;
      }

      const int32 CandidateIdx = GetTileIndex3D(NX, NY, NZ);
      if (!Tiles.IsValidIndex(CandidateIdx)) {
        continue;
      }

      const FGridTile3D& Candidate = Tiles[CandidateIdx];
      if (!Candidate.IsWalkable()) {
        continue;
      }

      const bool bInvolvesRamp =
        (Current.TileType == EMapTileType::Ramp) || (Candidate.TileType == EMapTileType::Ramp);

      if (DeltaZ != 0 && !bInvolvesRamp && FMath::Abs(DeltaZ) > 1) {
        continue;
      }

      if (bCheckHeadroom) {
        const int32 AboveIdx = GetTileIndex3D(NX, NY, NZ + 1);
        const bool bIsSteppingDownToRamp =
          (DeltaZ < 0) && (Candidate.TileType == EMapTileType::Ramp) && ((NZ + 1) == Current.ElevationZ);

        if (!bIsSteppingDownToRamp && Tiles.IsValidIndex(AboveIdx) &&
          Tiles[AboveIdx].TileType != EMapTileType::EmptyAir) {
          continue;
        }
      }

      Neighbors.Add(CandidateIdx);
    }
  }

  return Neighbors;
}

TArray<int32> ATacticalGrid::GetReachableTiles(int32 StartTileIndex, int32 MaxMoveSteps, int32 MaxStepHeight) const {
  TArray<int32> ReachableTiles;
  if (!Tiles.IsValidIndex(StartTileIndex) || MaxMoveSteps <= 0) {
    return ReachableTiles;
  }

  TMap<int32, int32> CostSoFar;
  TQueue<int32> Frontier;

  CostSoFar.Add(StartTileIndex, 0);
  Frontier.Enqueue(StartTileIndex);

  const int32 DX[4] = { 1, -1, 0, 0 };
  const int32 DY[4] = { 0, 0, 1, -1 };

  while (!Frontier.IsEmpty()) {
    int32 CurrentIdx = INDEX_NONE;
    Frontier.Dequeue(CurrentIdx);

    if (!Tiles.IsValidIndex(CurrentIdx)) {
      continue;
    }

    const int32 CurrentCost = CostSoFar[CurrentIdx];
    if (CurrentCost >= MaxMoveSteps) {
      continue;
    }

    const FGridTile3D& CurrentTile = Tiles[CurrentIdx];

    for (int32 Dir = 0; Dir < 4; ++Dir) {
      const int32 NextX = CurrentTile.GridX + DX[Dir];
      const int32 NextY = CurrentTile.GridY + DY[Dir];

      int32 BestNeighborIdx = INDEX_NONE;
      for (int32 Z = 0; Z < ElevationLevels; ++Z) {
        const int32 CandidateIdx = GetTileIndex3D(NextX, NextY, Z);
        if (!Tiles.IsValidIndex(CandidateIdx)) {
          continue;
        }

        const FGridTile3D& CandidateTile = Tiles[CandidateIdx];
        if (!IsTileTypeWalkable(CandidateTile.TileType)) {
          continue;
        }

        if (CandidateTile.OccupyingSoldier != nullptr && CandidateIdx != StartTileIndex) {
          continue;
        }

        const int32 HeightDiff = FMath::Abs(CandidateTile.ElevationZ - CurrentTile.ElevationZ);
        if (HeightDiff <= MaxStepHeight) {
          BestNeighborIdx = CandidateIdx;
          break;
        }
      }

      if (BestNeighborIdx == INDEX_NONE) {
        continue;
      }

      const int32 NewCost = CurrentCost + 1;
      const int32* ExistingCost = CostSoFar.Find(BestNeighborIdx);
      if (!ExistingCost || NewCost < *ExistingCost) {
        CostSoFar.Add(BestNeighborIdx, NewCost);
        Frontier.Enqueue(BestNeighborIdx);
        ReachableTiles.AddUnique(BestNeighborIdx);
      }
    }
  }

  return ReachableTiles;
}

TArray<int32> ATacticalGrid::FindPath(int32 StartTileIndex, int32 GoalTileIndex, int32 MaxMoveRange, int32 MaxStepHeight) const {
  TArray<int32> Path;
  if (!Tiles.IsValidIndex(StartTileIndex) || !Tiles.IsValidIndex(GoalTileIndex) || StartTileIndex == GoalTileIndex) {
    return Path;
  }

  TMap<int32, int32> CameFrom;
  TMap<int32, int32> DistanceMap;
  TQueue<int32> Frontier;

  CameFrom.Add(StartTileIndex, INDEX_NONE);
  DistanceMap.Add(StartTileIndex, 0);
  Frontier.Enqueue(StartTileIndex);

  bool bFound = false;
  int32 CurrentIdx = INDEX_NONE;

  while (Frontier.Dequeue(CurrentIdx)) {
    if (CurrentIdx == GoalTileIndex) {
      bFound = true;
      break;
    }

    const int32 CurrentDist = DistanceMap[CurrentIdx];
    if (CurrentDist >= MaxMoveRange) {
      continue;
    }

    const TArray<int32> Neighbors = GetValidNeighbors3D(CurrentIdx, MaxStepHeight, true);
    for (const int32 NeighborIdx : Neighbors) {
      if (!Tiles.IsValidIndex(NeighborIdx)) {
        continue;
      }

      if (Tiles[NeighborIdx].OccupyingSoldier != nullptr && NeighborIdx != GoalTileIndex) {
        continue;
      }

      if (!DistanceMap.Contains(NeighborIdx)) {
        DistanceMap.Add(NeighborIdx, CurrentDist + 1);
        CameFrom.Add(NeighborIdx, CurrentIdx);
        Frontier.Enqueue(NeighborIdx);
      }
    }
  }

  if (!bFound) {
    return Path;
  }

  int32 TraceIdx = GoalTileIndex;
  while (TraceIdx != INDEX_NONE && TraceIdx != StartTileIndex) {
    Path.Add(TraceIdx);
    TraceIdx = CameFrom[TraceIdx];
  }

  Algo::Reverse(Path);
  return Path;
}

bool ATacticalGrid::IsTileTypeWalkable(EMapTileType TileType) const {
  return TileType == EMapTileType::Walkable || TileType == EMapTileType::Ramp;
}