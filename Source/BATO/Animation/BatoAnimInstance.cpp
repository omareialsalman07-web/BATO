// Fill out your copyright notice in the Description page of Project Settings.


#include "BatoAnimInstance.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Player/Bato_PlayerController.h"
#include "BATO/Weapons/Weapon.h"
#include "Containers/AnsiString.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Math/Color.h"
#include "Math/MathFwd.h"
#include "Math/UnrealMathUtility.h"
#include "UObject/Linker.h"
#include "UObject/Object.h"
#include "BATO/Player/Bato_PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"

void UBatoAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();

    BatoCharacter = Cast<ABato_Character>(TryGetPawnOwner());
}
void UBatoAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    if (!IsValid(BatoCharacter)) 
    {
        UE_LOG(LogTemp, Warning, TEXT("Can't get BatoCharacter from owning pawn"));
        return;
    }
    
    CombatCompenent = BatoCharacter->GetCombatComponent();
    if (!IsValid(CombatCompenent)) return;

    CurrentWeapon = CombatCompenent->GetCurrentWeapon();
    if (!IsValid(CurrentWeapon)) return;
    
    CurrentWeaponType = CurrentWeapon->GetWeaponType();
    bAim = CombatCompenent->GetIsAim();

    FVector Velocity = BatoCharacter->GetVelocity();
    Velocity.Z = 0;
    Speed = Velocity.Length();
    bIsMoving = Speed > 0;

    if(bIsMoving)
    {
        FRotator Rotation = BatoCharacter->GetActorRotation();
        MovementOffsetYaw = FMath::FindDeltaAngleDegrees(Velocity.Rotation().Yaw, Rotation.Yaw);   
    }

    ABato_PlayerController* BatoConstroller = Cast<ABato_PlayerController>(BatoCharacter->GetController());
    if(BatoConstroller)
        bSprint = BatoConstroller->GetIsSprinting();


    bInAir = BatoCharacter->GetCharacterMovement()->IsFalling();
    bCrouch = BatoCharacter->IsCrouched();
}