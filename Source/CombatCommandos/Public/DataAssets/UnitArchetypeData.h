#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Engine/StaticMesh.h"
#include "UnitArchetypeData.generated.h"

class ASoldierUnit;

UENUM(BlueprintType)
enum class ESoldierClass : uint8 {
	Sniper,
	StandardSoldier,
	Assault
};

UCLASS(BlueprintType)
class COMBATCOMMANDOS_API UUnitArchetypeData : public UDataAsset {
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ESoldierClass SoldierClass = ESoldierClass::StandardSoldier;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<ASoldierUnit> UnitBlueprintClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FVector MeshScale = FVector(1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 BaseHP = 100;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MovementRange = 4;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MinFiringRange = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 MaxFiringRange = 6;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 BaseDamage = 35;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 GrenadeCharges = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 GrenadeRadius = 1;
};