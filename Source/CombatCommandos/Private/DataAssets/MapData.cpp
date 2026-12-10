#include "DataAssets/MapData.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/SavePackage.h"

namespace {
	EMapTileType CharToTileType(TCHAR Ch) {
		switch (FChar::ToLower(Ch)) {
		case TEXT('.'):
		case TEXT('e'):
			return EMapTileType::EmptyAir;
		case TEXT('d'):
		case TEXT('w'):
			return EMapTileType::Walkable;
		case TEXT('r'):
			return EMapTileType::Ramp;
		case TEXT('h'):
			return EMapTileType::HalfCover;
		case TEXT('f'):
			return EMapTileType::FullCover;
		case TEXT('l'):
			return EMapTileType::Lake;
		case TEXT('x'):
		case TEXT('#'):
			return EMapTileType::Impassable;
		default:
			return EMapTileType::Walkable;
		}
	}
}

void UMapData::ImportMapFromTextFile() {
	FString FullPath = MapTextFilePath;
	if (FPaths::IsRelative(FullPath)) {
		FullPath = FPaths::Combine(FPaths::ProjectContentDir(), MapTextFilePath);
	}

	FString FileContent;
	if (!FFileHelper::LoadFileToString(FileContent, *FullPath)) {
		return;
	}

	FileContent.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
	FileContent.ReplaceInline(TEXT("\r"), TEXT("\n"));

	TArray<FString> RawLayers;
	FileContent.ParseIntoArray(RawLayers, TEXT("---"), false);

	TArray<TArray<FString>> ParsedLayers;
	for (const FString& RawLayer : RawLayers) {
		TArray<FString> Lines;
		RawLayer.ParseIntoArray(Lines, TEXT("\n"), true);

		TArray<FString> CleanLines;
		for (FString& Line : Lines) {
			Line.TrimStartAndEndInline();
			if (!Line.IsEmpty()) {
				CleanLines.Add(Line);
			}
		}

		if (CleanLines.Num() > 0) {
			ParsedLayers.Add(CleanLines);
		}
	}

	if (ParsedLayers.Num() == 0) {
		return;
	}

	ElevationLevels = ParsedLayers.Num();
	GridHeight = ParsedLayers[0].Num();

	int32 DetectedWidth = 0;
	for (const TArray<FString>& LayerLines : ParsedLayers) {
		for (const FString& Line : LayerLines) {
			TArray<FString> Cells;
			Line.ParseIntoArray(Cells, TEXT(","), true);
			DetectedWidth = FMath::Max(DetectedWidth, Cells.Num());
		}
	}
	if (DetectedWidth > 0) {
		GridWidth = DetectedWidth;
	}

	Tiles.Reset();
	Tiles.Reserve(GridWidth * GridHeight * ElevationLevels);

	for (int32 Z = 0; Z < ElevationLevels; ++Z) {
		const TArray<FString>& LayerLines = ParsedLayers[Z];
		for (int32 Y = 0; Y < GridHeight; ++Y) {
			TArray<FString> Cells;
			if (LayerLines.IsValidIndex(Y)) {
				LayerLines[Y].ParseIntoArray(Cells, TEXT(","), true);
			}

			for (int32 X = 0; X < GridWidth; ++X) {
				FMapTileConfig Config;
				Config.GridX = X;
				Config.GridY = Y;
				Config.ElevationZ = Z;
				Config.bIsHillZone = false;

				if (Cells.IsValidIndex(X)) {
					const FString Token = Cells[X].TrimStartAndEnd();
					Config.TileType = Token.IsEmpty() ? EMapTileType::EmptyAir : CharToTileType(Token[0]);
				} else {
					Config.TileType = EMapTileType::EmptyAir;
				}

				Tiles.Add(Config);
			}
		}
	}

	Modify();
	MarkPackageDirty();
}