#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "UnitArchetypeData.generated.h"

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