#include "SoldierUnit.h"
#include "Components/WidgetComponent.h"

ASoldierUnit::ASoldierUnit() {
  PrimaryActorTick.bCanEverTick = false;
  AutoPossessAI = EAutoPossessAI::Disabled;

  HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComponent"));
  HealthBarWidgetComponent->SetupAttachment(RootComponent);
  HealthBarWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
  HealthBarWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
  HealthBarWidgetComponent->SetDrawSize(FVector2D(120.0f, 16.0f));
  HealthBarWidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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

  if (USkeletalMeshComponent* MeshComp = FindComponentByClass<USkeletalMeshComponent>()) {
    const TArray<FName> SlotNames = MeshComp->GetMaterialSlotNames();
    FLinearColor TeamColor = FLinearColor::White;
    bool bHasTeamColor = false;

    if (OwnerID == 1) {
      TeamColor = FLinearColor::Blue;
      bHasTeamColor = true;
    } else if (OwnerID == 2) {
      TeamColor = FLinearColor::Red;
      bHasTeamColor = true;
    }

    if (bHasTeamColor) {
      for (int32 SlotIndex = 0; SlotIndex < SlotNames.Num(); ++SlotIndex) {
        if (SlotNames[SlotIndex].ToString().Contains(TEXT("shirt"), ESearchCase::IgnoreCase)) {
          if (UMaterialInstanceDynamic* DynMat = MeshComp->CreateDynamicMaterialInstance(SlotIndex)) {
            DynMat->SetVectorParameterValue(TEXT("Color"), TeamColor);
          }
        }
      }
    }
  }

  NotifyHealthChanged();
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

float ASoldierUnit::GetHealthPercent() const {
  const int32 MaxHP = Archetype ? Archetype->BaseHP : 0;
  if (MaxHP <= 0) {
    return 0.0f;
  }

  return FMath::Clamp(static_cast<float>(CurrentHP) / static_cast<float>(MaxHP), 0.0f, 1.0f);
}

void ASoldierUnit::TakeDamageAmount(int32 Amount) {
  if (Amount <= 0) {
    return;
  }

  CurrentHP = FMath::Max(0, CurrentHP - Amount);
  NotifyHealthChanged();
}

void ASoldierUnit::MoveToWorldLocationImmediate(const FVector& NewWorldLocation, int32 NewTileIndex) {
  CurrentTileIndex = NewTileIndex;
  SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ASoldierUnit::MoveToTile(int32 NewTileIndex, const FVector& NewWorldLocation) {
  CurrentTileIndex = NewTileIndex;
  SetActorLocation(NewWorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ASoldierUnit::NotifyHealthChanged() {
  const int32 MaxHP = Archetype ? Archetype->BaseHP : CurrentHP;
  OnHealthChanged(CurrentHP, MaxHP);
}