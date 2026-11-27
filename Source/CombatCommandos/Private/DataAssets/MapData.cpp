#include "DataAssets/MapData.h"

void UMapData::GenerateDefaultGrid() {
	Tiles.Reset();
	Tiles.Reserve(GridWidth * GridHeight * ElevationLevels);

	const int32 CenterX = GridWidth / 2;
	const int32 CenterY = GridHeight / 2;

	for (int32 Z = 0; Z < ElevationLevels; ++Z) {
		for (int32 Y = 0; Y < GridHeight; ++Y) {
			for (int32 X = 0; X < GridWidth; ++X) {
				FMapTileConfig Entry;
				Entry.GridX = X;
				Entry.GridY = Y;
				Entry.ElevationZ = Z;
				Entry.TileType = (Z == 0) ? EMapTileType::Walkable : EMapTileType::EmptyAir;
				Entry.bIsHillZone = (Z == 0 && FMath::Abs(X - CenterX) <= 1 && FMath::Abs(Y - CenterY) <= 1);
				Tiles.Add(Entry);
			}
		}
	}
}