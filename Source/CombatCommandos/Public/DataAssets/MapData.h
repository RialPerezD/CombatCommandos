#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DataAssets/UnitArchetypeData.h"
#include "MapData.generated.h"

UENUM(BlueprintType)
enum class EMapTileType : uint8 {
	EmptyAir,
	Walkable,
	Ramp,
	Lake,
	HalfCover,
	FullCover,
	Impassable
};

USTRUCT(BlueprintType)
struct FMapTileConfig {
	GENERATED_BODY()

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
};

USTRUCT(BlueprintType)
struct FSquadSpawnEntry {
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PlayerID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpawnGridX = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpawnGridY = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SpawnElevationZ = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UUnitArchetypeData> Archetype = nullptr;
};

UCLASS(BlueprintType)
class COMBATCOMMANDOS_API UMapData : public UDataAsset {
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString MapId = TEXT("Map_3D_01");

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText MapName = FText::FromString(TEXT("Arena 3D 01"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 HillTargetTurns = 3;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 GridWidth = 21;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 GridHeight = 21;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ElevationLevels = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FMapTileConfig> Tiles;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FSquadSpawnEntry> Player1Spawns;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TArray<FSquadSpawnEntry> Player2Spawns;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FString MapTextFilePath = TEXT("Data/Map/TextMap.txt");

	UFUNCTION(CallInEditor, Category = "Map")
	void ImportMapFromTextFile();
};