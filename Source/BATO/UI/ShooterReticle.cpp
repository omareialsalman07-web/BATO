// Fill out your copyright notice in the Description page of Project Settings.


#include "ShooterReticle.h"
#include "BATO/Character/Bato_Character.h"
#include "GameFramework/Pawn.h"
#include "BATO/Weapons/Weapon.h"


void UShooterReticle::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);

    ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwningPlayer()->GetPawn());
    if(!BatoCharacter) return;

    OnPossessedPawnChanged(nullptr, BatoCharacter); // in case the player controller has already possessed the pawn before we actuly bind or subscribe to the delegate.
}

void UShooterReticle::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
}

void UShooterReticle::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
    // unbind to old pawn that has combat component delegates when important things happen
    // bind to new pawn that has combat component delegates when important things happen
}

void UShooterReticle::OnWeaponFirstReplicated(AWeapon* Weapon)
{
    
}
