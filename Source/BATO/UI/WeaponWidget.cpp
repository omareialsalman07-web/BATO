// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponWidget.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Interfaces/PlayerInterface.h"
#include "Engine/Texture.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Internationalization/Text.h"
#include "Logging/LogVerbosity.h"
#include "UObject/Object.h"

void UWeaponWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    CurrentCarriedAmmo = 0;

    GetOwningPlayer()->OnPossessedPawnChanged.AddDynamic(this, &ThisClass::OnPossessedPawnChanged);

    ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwningPlayer()->GetPawn());
    if(!BatoCharacter) return;

    OnPossessedPawnChanged(nullptr, BatoCharacter); // in case the player controller has already possessed the pawn before we actuly bind or subscribe to the delegate.
    
    UCombatComponent* CombatComponent = BatoCharacter->GetCombatComponent();
    if(CombatComponent && CombatComponent->HasCurrentWeapon()) // in case combat component has got valid weapon before we acully register with the delegates 
    {
        AWeapon* CurrentWeapon = CombatComponent->GetCurrentWeapon();

        OnWeaponWidgetChanged(CurrentWeapon->GetWeaponIcon(), CurrentWeapon->GetCurrentAmmo(), CurrentWeapon->CarriedAmmo);
    }
}

void UWeaponWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
    Super::NativeTick(MyGeometry, InDeltaTime);
    
}

void UWeaponWidget::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
    // unbind to old pawn that has combat component delegates when important things happen
    if(OldPawn && OldPawn->Implements<UPlayerInterface>())
    {
        IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(OldPawn);     
        if(!PlayerInterface) return;
        
        UCombatComponent* CombatoComponent = PlayerInterface->GetCombatComponent();
        if(!CombatoComponent) return;

        CombatoComponent->OnRoundFired.RemoveDynamic(this, &ThisClass::OnRoundFired);
        CombatoComponent->OnAmmoChanged.RemoveDynamic(this, &ThisClass::OnAmmoChanged);
        CombatoComponent->OnWeaponWidgetChanged.RemoveDynamic(this, &ThisClass::OnWeaponWidgetChanged);
    }
    // bind to new pawn that has combat component delegates when important things happen
    if(NewPawn && NewPawn->Implements<UPlayerInterface>())
    {
        IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(NewPawn);     
        if(!PlayerInterface) return;
        
        UCombatComponent* CombatoComponent = PlayerInterface->GetCombatComponent();
        if(!CombatoComponent) return;

        CombatoComponent->OnRoundFired.AddDynamic(this, &ThisClass::OnRoundFired);
        CombatoComponent->OnAmmoChanged.AddDynamic(this, &ThisClass::OnAmmoChanged);
        CombatoComponent->OnWeaponWidgetChanged.AddDynamic(this, &ThisClass::OnWeaponWidgetChanged);
    }
}

void UWeaponWidget::OnRoundFired(int32 CurrentRounds)
{
    UE_LOG(LogTemp, Warning, TEXT("Rounded fire on weapon widget"));
    
    FString AmmoToShow = FString::Printf(TEXT("%d/%d"), CurrentRounds, CurrentCarriedAmmo);
    Text_Ammo->SetText(FText::FromString(AmmoToShow));
}

void UWeaponWidget::OnAmmoChanged(int32 AmmoInWeapon, int32 CarriedAmmo)
{
    CurrentCarriedAmmo = CarriedAmmo;

    if(IsValid(Text_Ammo))
    {
        FString AmmoToShow = FString::Printf(TEXT("%d/%d"), AmmoInWeapon, CurrentCarriedAmmo);
        Text_Ammo->SetText(FText::FromString(AmmoToShow));

    }
}

void UWeaponWidget::OnWeaponWidgetChanged(UTexture* WeaponIcon, int32 AmmoInWeapon, int32 CarriedAmmo)
{
    CurrentCarriedAmmo = CarriedAmmo;

    if(IsValid(Text_Ammo))
    {
        FString AmmoToShow = FString::Printf(TEXT("%d/%d"), AmmoInWeapon, CurrentCarriedAmmo);
        Text_Ammo->SetText(FText::FromString(AmmoToShow));
    }

    if(IsValid(Image_WeaponIcon))
    {
        FSlateBrush Brush = Image_WeaponIcon->GetBrush();
        Brush.SetResourceObject(WeaponIcon);
        Image_WeaponIcon->SetBrush(Brush);
    }
}