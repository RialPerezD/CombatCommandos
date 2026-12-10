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
      if (FMath::Abs(NZ - Current.ElevationZ) > MaxStepHeight) {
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

      if (bCheckHeadroom) {
        const int32 AboveIdx = GetTileIndex3D(NX, NY, NZ + 1);
        if (Tiles.IsValidIndex(AboveIdx) && Tiles[AboveIdx].TileType != EMapTileType::EmptyAir) {
          continue;
        }
      }

      Neighbors.Add(CandidateIdx);
    }
  }

  return Neighbors;
}

TArray<int32> ATacticalGrid::GetReachableTiles(int32 StartTileIndex, int32 MaxMoveRange, int32 MaxStepHeight) const {
  TArray<int32> Reachable;
  if (!Tiles.IsValidIndex(StartTileIndex) || MaxMoveRange <= 0) {
    return Reachable;
  }

  TMap<int32, int32> DistanceMap;
  TQueue<int32> Frontier;

  DistanceMap.Add(StartTileIndex, 0);
  Frontier.Enqueue(StartTileIndex);

  int32 CurrentIdx = INDEX_NONE;
  while (Frontier.Dequeue(CurrentIdx)) {
    const int32 CurrentDist = DistanceMap[CurrentIdx];
    if (CurrentDist >= MaxMoveRange) {
      continue;
    }

    const TArray<int32> Neighbors = GetValidNeighbors3D(CurrentIdx, MaxStepHeight, true);
    for (const int32 NeighborIdx : Neighbors) {
      if (!DistanceMap.Contains(NeighborIdx)) {
        DistanceMap.Add(NeighborIdx, CurrentDist + 1);
        Frontier.Enqueue(NeighborIdx);
        Reachable.Add(NeighborIdx);
      }
    }
  }

  return Reachable;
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