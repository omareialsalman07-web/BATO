// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Components/SceneComponent.h"
#include "Containers/Array.h"
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Delegates/DelegateCombinations.h"
#include "UObject/Class.h"
#include "UObject/ObjectMacros.h"
#include "UObject/ObjectPtr.h"
#include "BATO/BatoTypes/BatoTypes.h"

#include "CombatComponent.generated.h"

class UMaterialInstanceDynamic;
class UWeaponData;
class AWeapon;
class UTexture;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FReticleChanged, UMaterialInstanceDynamic*, ReticleDynMatInst, const FReticleParams&, ReticleParams);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FAmmoCounterChanged, UMaterialInstanceDynamic*, AmmoCounterDynMatInst, int32, CurrentAmmo, int32, MaxAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRoundFired, int32, RoundsCurrent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAimingStatusChanged, bool, bAiming);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAmmoChanged, int32, AmmoInWeapon, int32, CarriedAmmo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWeaponWidgetChanged, UTexture*, WeaponIcon, int32, AmmoInWeapon, int32, CarriedAmmo);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class BATO_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UCombatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UWeaponData> WeaponData;
	
	void Initial_Fire_Weapon_Pressed();
	void Initial_Fire_Weapon_Released();

	void Initial_Aim_Weapon_Pressed();
	void Initial_Aim_Weapon_Released();

	void Initial_Cycle_Weapon_Pressed();
	void Initial_Reload_Weapon_Pressed();

	void SpawnInventory();
	void DestroyInventory();

	AWeapon* GetCurrentWeapon() const;
	
	UFUNCTION(BlueprintCallable)
	bool HasCurrentWeapon() const;

	bool GetIsAim() const;

	UPROPERTY(BlueprintAssignable)
	FReticleChanged OnReticleChanged;
	
	UPROPERTY(BlueprintAssignable)
	FAmmoCounterChanged OnAmmoCounterChanged;

	UPROPERTY(BlueprintAssignable)
	FRoundFired OnRoundFired;
	
	UPROPERTY(BlueprintAssignable)
	FAimingStatusChanged OnAimingStatusChanged; 

	UPROPERTY(BlueprintAssignable)
	FAmmoChanged OnAmmoChanged; 

	UPROPERTY(BlueprintAssignable)
	FWeaponWidgetChanged OnWeaponWidgetChanged;
	
protected:
	virtual void BeginPlay() override;
	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_CurrentWeapon(AWeapon* lastWeapon);

	UPROPERTY(ReplicatedUsing = OnRep_CurrentWeapon, BlueprintReadOnly)
	AWeapon* CurrentWeapon;

	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bAim;
	UFUNCTION(Server, Reliable)
	void Server_Aim(bool bPressed);

private:
	UPROPERTY(EditAnywhere, Category = "Bato|Weapon")
	TArray<TSubclassOf<AWeapon>> DefaultWeapons;
	AWeapon* SpawnWeapon(TSubclassOf<AWeapon> weaponToSpawn) const;

	UPROPERTY(Replicated)
	TArray<AWeapon*> Inventory;

	void EquipItem(int inventoryItemIndex);

	void LocalAim(bool bPressed);

	void LocalFire();
	void LocalFire_Finished();

	UFUNCTION(Server, Reliable)
	void ServerFire(const FHitResult& OutHit);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FHitResult& OutHit);

	bool bFireButtonTriggred;
	FTimerHandle InTimerHandle;

	void InitializeWeaponWidgets() const;
};
