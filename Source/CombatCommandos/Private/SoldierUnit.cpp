#include "SoldierUnit.h"

ASoldierUnit::ASoldierUnit() {
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
}

void ASoldierUnit::BeginPlay() {
	Super::BeginPlay();

	if (Archetype) {
		CurrentHP = Archetype->BaseHP;
		RemainingGrenades = Archetype->GrenadeCharges;
	}
}

void ASoldierUnit::InitializeFromArchetype(UUnitArchetypeData* InArchetype, int32 InOwnerID, int32 StartTileIndex) {
	Archetype = InArchetype;
	OwnerID = InOwnerID;
	CurrentTileIndex = StartTileIndex;

	if (Archetype) {
		CurrentHP = Archetype->BaseHP;
		RemainingGrenades = Archetype->GrenadeCharges;
	}
}

int32 ASoldierUnit::GetMovementRange() const {
	return Archetype ? Archetype->MovementRange : 0;
}

int32 ASoldierUnit::GetMinFiringRange() const {
	return Archetype ? Archetype->MinFiringRange : 0;
}

int32 ASoldierUnit::GetMaxFiringRange() const {
	return Archetype ? Archetype->MaxFiringRange : 0;
}

int32 ASoldierUnit::GetBaseDamage() const {
	return Archetype ? Archetype->BaseDamage : 0;
}

int32 ASoldierUnit::GetGrenadeRadius() const {
	return Archetype ? Archetype->GrenadeRadius : 0;
}

void ASoldierUnit::TakeDamageAmount(int32 Amount) {
	if (Amount <= 0) {
		return;
	}

	CurrentHP = FMath::Max(0, CurrentHP - Amount);
}

void ASoldierUnit::MoveToWorldLocationImmediate(const FVector& NewWorldLocation, int32 NewTileIndex) {
	CurrentTileIndex = NewTileIndex;
	SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ASoldierUnit::MoveToTile(int32 NewTileIndex, const FVector& NewWorldLocation) {
	CurrentTileIndex = NewTileIndex;
	SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
}