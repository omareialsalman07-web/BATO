// Fill out your copyright notice in the Description page of Project Settings.


#include "ShooterReticle.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Interfaces/PlayerInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "BATO/Weapons/Weapon.h"
#include "GameFramework/Pawn.h"
#include "BATO/Weapons/Weapon.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Math/UnrealMathUtility.h"
#include "Templates/Casts.h"
#include "Components/Image.h"
#include "UObject/NameTypes.h"
#include "UObject/Object.h"

namespace Ammo
{
    const FName Rounds_Current = FName("Rounds_Current");
    const FName Rounds_Max = FName("Rounds_Max");
}

namespace Reticle
{
    const FName RoundedCornerScale = FName("RoundedCornerScale");
    const FName ShapeCutThickness = FName("ShapeCutThickness");
}

void UShooterReticle::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    BaseCornerScaleFactor = 0.f;
	BaseShapeCutFactor = 0.f;
	BaseCornerScaleFactor_Fire = 0;
	BaseShapeCutFactor_Fire = 0;
	BaseCornerScaleFactor_Aim = 0;
	BaseShapeCutFactor_Aim = 0;
    bAiming = false;
    BaseCornerScaleFactor_MaxMovementSpeed = 0;
	BaseShapeCutFactor_MaxMovementSpeed = 0;


    GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);

    ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwningPlayer()->GetPawn());
    if(!BatoCharacter) return;

    OnPossessedPawnChanged(nullptr, BatoCharacter); // in case the player controller has already possessed the pawn before we actuly bind or subscribe to the delegate.
    
    UCombatComponent* CombatComponent = BatoCharacter->GetCombatComponent();
    if(CombatComponent && CombatComponent->HasCurrentWeapon()) // in case combat component has got valid weapon before we acully register with the delegates 
    {
        AWeapon* CurrentWeapon = CombatComponent->GetCurrentWeapon();

        OnReticleChanged(CurrentWeapon->GetReticleDynamicMaterialInstance(), CurrentWeapon->GetReticleParams());
        OnAmmoCounterChanged(CurrentWeapon->GetAmmoCounterDynamicMaterialInstance(), CurrentWeapon->GetCurrentAmmo(), CurrentWeapon->GetMagCapacity());
    }
}

void UShooterReticle::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);

    BaseCornerScaleFactor_Fire = FMath::FInterpTo(BaseCornerScaleFactor_Fire, 0, InDeltaTime, CurrentReticleParams.RoundFiredInterpSpeed);
    BaseShapeCutFactor_Fire = FMath::FInterpTo(BaseShapeCutFactor_Fire, 0, InDeltaTime, CurrentReticleParams.RoundFiredInterpSpeed);

    float _AimScaler = bAiming? CurrentReticleParams.ScaleFactor_Aim_Base : CurrentReticleParams.ScaleFactor_NotAim_Base;
    BaseCornerScaleFactor_Aim = FMath::FInterpTo(BaseCornerScaleFactor_Aim, _AimScaler, InDeltaTime, CurrentReticleParams.AimInterpSpeed);
    float _AimCutShape = bAiming? CurrentReticleParams.ShapeCutFactor_Aim_Base : CurrentReticleParams.ShapeCutFactor_NotAim_Base;
    BaseShapeCutFactor_Aim = FMath::FInterpTo(BaseShapeCutFactor_Aim, _AimCutShape, InDeltaTime, CurrentReticleParams.AimInterpSpeed);

    APawn* OwningPawn = GetOwningPlayer()->GetPawn();
    if(!IsValid(OwningPawn) || !OwningPawn->Implements<UPlayerInterface>()) return;
    IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(OwningPawn);
    if(!PlayerInterface) return;

    BaseCornerScaleFactor_MaxMovementSpeed = FMath::FInterpTo(BaseCornerScaleFactor_MaxMovementSpeed, CurrentReticleParams.ScaleFactor_MaxMovementSpeed * PlayerInterface->GetMovementFactor(), InDeltaTime, CurrentReticleParams.MaxMovementSpeedInterpSpeed);

    BaseShapeCutFactor_MaxMovementSpeed = FMath::FInterpTo(BaseShapeCutFactor_MaxMovementSpeed, CurrentReticleParams.ShapeCutFactor_MaxMovementSpeed, InDeltaTime, CurrentReticleParams.MaxMovementSpeedInterpSpeed) * PlayerInterface->GetMovementFactor();

    BaseCornerScaleFactor = BaseCornerScaleFactor_Fire + BaseCornerScaleFactor_Aim + BaseCornerScaleFactor_MaxMovementSpeed;
    BaseShapeCutFactor = BaseShapeCutFactor_Fire + BaseShapeCutFactor_Aim + BaseShapeCutFactor_MaxMovementSpeed;

    if(CurrentDynReticleMaterial.IsValid())
    {
        CurrentDynReticleMaterial->SetScalarParameterValue(Reticle::RoundedCornerScale, BaseCornerScaleFactor);
        CurrentDynReticleMaterial->SetScalarParameterValue(Reticle::ShapeCutThickness, BaseShapeCutFactor);
    }
}

void UShooterReticle::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
    // unbind to old pawn that has combat component delegates when important things happen
    if(OldPawn && OldPawn->Implements<UPlayerInterface>())
    {
        IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(OldPawn);     
        if(!PlayerInterface) return;
        
        UCombatComponent* CombatoComponent = PlayerInterface->GetCombatComponent();
        if(!CombatoComponent) return;

        CombatoComponent->OnReticleChanged.RemoveDynamic(this, &ThisClass::OnReticleChanged);
        CombatoComponent->OnAmmoCounterChanged.RemoveDynamic(this, &ThisClass::OnAmmoCounterChanged);
        CombatoComponent->OnRoundFired.RemoveDynamic(this, &ThisClass::OnRoundFired);
        CombatoComponent->OnAimingStatusChanged.RemoveDynamic(this, &ThisClass::OnAimingStatusChanged);
    }
    // bind to new pawn that has combat component delegates when important things happen
    if(NewPawn && NewPawn->Implements<UPlayerInterface>())
    {
        IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(NewPawn);     
        if(!PlayerInterface) return;
        
        UCombatComponent* CombatoComponent = PlayerInterface->GetCombatComponent();
        if(!CombatoComponent) return;

        CombatoComponent->OnReticleChanged.AddDynamic(this, &ThisClass::OnReticleChanged);
        CombatoComponent->OnAmmoCounterChanged.AddDynamic(this, &ThisClass::OnAmmoCounterChanged);
        CombatoComponent->OnRoundFired.AddDynamic(this, &ThisClass::OnRoundFired);
        CombatoComponent->OnAimingStatusChanged.AddDynamic(this, &ThisClass::OnAimingStatusChanged);
    }
}

void UShooterReticle::OnReticleChanged(UMaterialInstanceDynamic* ReticleDynamicMaterial, const FReticleParams& ReticleParams)
{
    CurrentReticleParams = ReticleParams;
    if(!IsValid(Image_Reticle)) return;

    CurrentDynReticleMaterial = ReticleDynamicMaterial;

    FSlateBrush Brush = Image_Reticle->GetBrush();
    Brush.SetResourceObject(ReticleDynamicMaterial);
    Image_Reticle->SetBrush(Brush);
    
}

void UShooterReticle::OnAmmoCounterChanged(UMaterialInstanceDynamic* AmmoCounterDynamicMaterial, int32 CurrentAmmo, int32 MaxAmmo)
{
    if(!IsValid(Image_AmmoCounter)) return;

    AmmoCounterDynamicMaterial->SetScalarParameterValue(Ammo::Rounds_Current, CurrentAmmo);
    AmmoCounterDynamicMaterial->SetScalarParameterValue(Ammo::Rounds_Max, MaxAmmo);
    CurrentDynAmmoCounterMaterial = AmmoCounterDynamicMaterial;

    FSlateBrush Brush = Image_AmmoCounter->GetBrush();
    Brush.SetResourceObject(AmmoCounterDynamicMaterial);
    Image_AmmoCounter->SetBrush(Brush);
}

void UShooterReticle::OnRoundFired(int32 CurrentRounds)
{
    if(!CurrentDynAmmoCounterMaterial.IsValid()) return;

    BaseCornerScaleFactor_Fire += CurrentReticleParams.ScaleFactor_RoundFired;
    BaseShapeCutFactor_Fire += CurrentReticleParams.ShapeCutFactor_RoundFired;

    CurrentDynAmmoCounterMaterial->SetScalarParameterValue(Ammo::Rounds_Current, CurrentRounds);
}

void UShooterReticle::OnAimingStatusChanged(bool bIsAiming)
{
    bAiming = bIsAiming;

    // TODO : I'd like to hide the reticle and ammo counter on aiming and relay on the weapon's reticle (the one on the weapon's mesh) but I'm not gonna do it now because I need to fix the aiming animation for my weapons; 
}