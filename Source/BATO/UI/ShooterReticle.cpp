// Fill out your copyright notice in the Description page of Project Settings.


#include "ShooterReticle.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Interfaces/PlayerInterface.h"
#include "BATO/Weapons/Weapon.h"
#include "GameFramework/Pawn.h"
#include "BATO/Weapons/Weapon.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Templates/Casts.h"
#include "Components/Image.h"
#include "UObject/Object.h"


void UShooterReticle::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);

    ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwningPlayer()->GetPawn());
    if(!BatoCharacter) return;

    OnPossessedPawnChanged(nullptr, BatoCharacter); // in case the player controller has already possessed the pawn before we actuly bind or subscribe to the delegate.
    
    UCombatComponent* CombatComponent = BatoCharacter->GetCombatComponent();
    if(CombatComponent && CombatComponent->HasCurrentWeapon()) // in case combat component has got valid weapon before we acully register with the delegates 
    {
        AWeapon* CurrentWeapon = CombatComponent->GetCurrentWeapon();

        OnReticleChanged(CurrentWeapon->GetReticleDynamicMaterialInstance());
        OnAmmoCounterChanged(CurrentWeapon->GetAmmoCounterDynamicMaterialInstance(), CurrentWeapon->GetCurrentAmmo(), CurrentWeapon->GetMagCapacity());
    }
}

void UShooterReticle::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    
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
    }
}

void UShooterReticle::OnReticleChanged(UMaterialInstanceDynamic* ReticleDynamicMaterial)
{
    if(!IsValid(Image_Reticle)) return;

    FSlateBrush Brush = Image_Reticle->GetBrush();
    Brush.SetResourceObject(ReticleDynamicMaterial);
    Image_Reticle->SetBrush(Brush);
    
}

void UShooterReticle::OnAmmoCounterChanged(UMaterialInstanceDynamic* AmmoCounterDynamicMaterial, int32 CurrentAmmo, int32 MaxAmmo)
{
    if(!IsValid(Image_AmmoCounter)) return;

    FSlateBrush Brush = Image_AmmoCounter->GetBrush();
    Brush.SetResourceObject(AmmoCounterDynamicMaterial);
    Image_AmmoCounter->SetBrush(Brush);
}

