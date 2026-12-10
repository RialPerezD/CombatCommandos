#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DataAssets/MapData.h"
#include "TacticalGrid.generated.h"

class ASoldierUnit;

USTRUCT(BlueprintType)
struct FGridTile3D {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Index = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridX = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 GridY = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 ElevationZ = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EMapTileType TileType = EMapTileType::EmptyAir;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsHillZone = false;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ASoldierUnit> OccupyingSoldier = nullptr;

	bool IsWalkable() const {
		return OccupyingSoldier == nullptr &&
			(TileType == EMapTileType::Walkable ||
				TileType == EMapTileType::HalfCover ||
				TileType == EMapTileType::FullCover);
	}
};

UCLASS()
class COMBATCOMMANDOS_API ATacticalGrid : public AActor {
	GENERATED_BODY()

public:
	bool bDebugMode = false;

	ATacticalGrid();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UMapData> MapAsset;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 GridWidth = 21;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 GridHeight = 21;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 ElevationLevels = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float TileSize = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	float ElevationStepHeight = 100.0f;

	UPROPERTY(BlueprintReadOnly)
	TArray<FGridTile3D> Tiles;

	UFUNCTION(BlueprintCallable)
	void LoadFromMapData(UMapData* InMapData);

	UFUNCTION(BlueprintCallable)
	int32 GetTileIndex3D(int32 X, int32 Y, int32 Z) const;

	UFUNCTION(BlueprintCallable)
	FVector GetTileWorldLocation(const FGridTile3D& Tile) const;

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetValidNeighbors3D(int32 TileIndex, int32 MaxStepHeight, bool bCheckHeadroom = true) const;

	UFUNCTION(BlueprintCallable)
	void DrawDebugTiles(float Duration = 15.0f) const;

	UFUNCTION(BlueprintCallable)
	TArray<int32> GetReachableTiles(int32 StartTileIndex, int32 MaxMoveRange, int32 MaxStepHeight = 1) const;

	UFUNCTION(BlueprintCallable)
	TArray<int32> FindPath(int32 StartTileIndex, int32 GoalTileIndex, int32 MaxMoveRange, int32 MaxStepHeight = 1) const;

	UFUNCTION(BlueprintCallable)
	bool IsTileTypeWalkable(EMapTileType TileType) const;
};