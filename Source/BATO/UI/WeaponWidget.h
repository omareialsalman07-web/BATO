// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UObject/Class.h"
#include "UObject/ObjectMacros.h"
#include "WeaponWidget.generated.h"

class UImage;
class UTextBlock;

UCLASS()
class BATO_API UWeaponWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_WeaponIcon;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Ammo;

private:
	int CurrentCarriedAmmo;

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void OnRoundFired(int32 CurrentRounds);

	UFUNCTION()
	void OnAmmoChanged(int32 AmmoInWeapon, int32 CarriedAmmo); // example of reloading the weaopn

	UFUNCTION()
	void OnWeaponWidgetChanged(UTexture* WeaponIcon, int32 AmmoInWeapon, int32 CarriedAmmo); // example of swapping the weapon
};
