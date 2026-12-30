#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "Bato/BatoTypes/BatoTypes.h"
#include "ShooterReticle.generated.h"

class APawn;
class AWeapon;
class UImage;
class UMaterialInstanceDynamic;

UCLASS()
class BATO_API UShooterReticle : public UUserWidget
{
	GENERATED_BODY()
public:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_Reticle;
	
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Image_AmmoCounter;
private:
	TWeakObjectPtr<UMaterialInstanceDynamic> CurrentDynReticleMaterial;
	TWeakObjectPtr<UMaterialInstanceDynamic> CurrentDynAmmoCounterMaterial;
	FReticleParams CurrentReticleParams;
	float BaseCornerScaleFactor;
	float BaseShapeCutFactor;

	float BaseCornerScaleFactor_Fire;
	float BaseShapeCutFactor_Fire;
	float BaseCornerScaleFactor_Aim;
	float BaseShapeCutFactor_Aim;
	bool bAiming;
	float BaseCornerScaleFactor_MaxMovementSpeed;
	float BaseShapeCutFactor_MaxMovementSpeed;
	
	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	
	UFUNCTION()
	void OnReticleChanged(UMaterialInstanceDynamic* ReticleDynamicMaterial, const FReticleParams& ReticleParams);
	
	UFUNCTION()
	void OnAmmoCounterChanged(UMaterialInstanceDynamic* AmmoCounterDynamicMaterial, int32 CurrentAmmo, int32 MaxAmmo);

	UFUNCTION()
	void OnRoundFired(int32 CurrentRounds);

	UFUNCTION()
	void OnAimingStatusChanged(bool bIsAiming);
};