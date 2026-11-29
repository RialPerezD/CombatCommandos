#include "SoldierUnit.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

ASoldierUnit::ASoldierUnit() {
	PrimaryActorTick.bCanEverTick = false;

	UnitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UnitMesh"));
	SetRootComponent(UnitMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded()) {
		UnitMesh->SetStaticMesh(CubeMesh.Object);
		UnitMesh->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.2f));
	}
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

	if (UnitMesh) {
		const float ZOffset = (UnitMesh->GetStaticMesh() ? 60.0f : 0.0f);
		UnitMesh->SetRelativeLocation(FVector(0.0f, 0.0f, ZOffset));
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

void ASoldierUnit::MoveToTile(int32 NewTileIndex, const FVector& NewWorldLocation) {
	CurrentTileIndex = NewTileIndex;
	SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
}