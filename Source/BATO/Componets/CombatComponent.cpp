
#include "CombatComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Weapons/Weapon.h"
#include "BATO/Data/WeaponData.h"
#include "Chaos/ChaosEngineInterface.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "Engine/TimerHandle.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Templates/Casts.h"
#include "UObject/Linker.h"
#include "UObject/Object.h"
#include "Net/UnrealNetwork.h"
#include "UObject/UObjectBaseUtility.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const 
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCombatComponent, Inventory);
	DOREPLIFETIME(UCombatComponent, CurrentWeapon);
	DOREPLIFETIME_CONDITION(UCombatComponent, bAim, COND_SkipOwner);
}

void UCombatComponent::OnRep_CurrentWeapon(AWeapon* lastWeapon)
{	
	if(!IsValid(CurrentWeapon)) return;

	InitializeWeaponWidgets();
	CurrentWeapon->AttachToOwningPawn();
}

void UCombatComponent::Initial_Fire_Weapon_Pressed()
{
	if(!IsValid(CurrentWeapon)) return;

	if(CurrentWeapon->GetCurrentAmmo() > 0)
	{
		bFireButtonTriggred = true;
    	LocalFire();
	}
	// else if (player has ammo) auto reload <TODO>
	// else Dry fire
}

void UCombatComponent::Initial_Fire_Weapon_Released()
{
	bFireButtonTriggred = false;
}

void UCombatComponent::Initial_Aim_Weapon_Pressed()
{
	LocalAim(true);
	Server_Aim(true);
}

void UCombatComponent::Initial_Aim_Weapon_Released()
{
	LocalAim(false);
	Server_Aim(false);
}

void UCombatComponent::Initial_Cycle_Weapon_Pressed()
{
	if(GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.5f, FColor::Black, "Cycle Weapon Pressed", false);
	}
}

void UCombatComponent::Initial_Reload_Weapon_Pressed()
{
	if(GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.5f, FColor::Black, "Reload Weapon Pressed", false);
	}
}

void UCombatComponent::SpawnInventory()
{
	if(GetOwner()->GetLocalRole() < ROLE_Authority) return;

	for(const TSubclassOf<AWeapon>& weaponClass : DefaultWeapons) 
	{
		AWeapon* WeaponToSpawn = SpawnWeapon(weaponClass);
		Inventory.AddUnique(WeaponToSpawn);
	}

	EquipItem(0);
}

void UCombatComponent::EquipItem(int inventoryItemIndex)
{
	inventoryItemIndex = inventoryItemIndex % 2; // to make from 0 to 1
	if(Inventory.Num() > inventoryItemIndex)
	{
		CurrentWeapon = Inventory[inventoryItemIndex];
		CurrentWeapon->AttachToOwningPawn();
		InitializeWeaponWidgets();
	}
}

void UCombatComponent::DestroyInventory()
{
	// TODO: Destroy the inventory once we have one.
}

AWeapon* UCombatComponent::GetCurrentWeapon() const
{
	return CurrentWeapon;
}

bool UCombatComponent::HasCurrentWeapon() const
{
	return CurrentWeapon != nullptr;
}

bool UCombatComponent::GetIsAim() const
{
	return bAim;
}

AWeapon* UCombatComponent::SpawnWeapon(TSubclassOf<AWeapon> weaponToSpawn) const
{
	if(!IsValid(weaponToSpawn)) return nullptr;

	AActor* OwningActor = GetOwner();
	if (!IsValid(OwningActor)) return nullptr;
	if (OwningActor->GetLocalRole() < ROLE_Authority) return nullptr;
	
	FActorSpawnParameters SpawnInfo;
	SpawnInfo.Instigator = Cast<APawn>(OwningActor);
	SpawnInfo.Owner = OwningActor;
	SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	
	return GetWorld()->SpawnActor<AWeapon>(weaponToSpawn, SpawnInfo);
}

void UCombatComponent::Server_Aim_Implementation(bool bPressed)
{
	bAim = bPressed;
}

void UCombatComponent::LocalAim(bool bPressed)
{
	bAim = bPressed;
	OnAimingStatusChanged.Broadcast(bAim);
}

void UCombatComponent::LocalFire()
{
	if (!IsValid(WeaponData) || !IsValid(CurrentWeapon))
        return;

    const auto* FPSMontageData =
        WeaponData->FPS_Montages.Find(CurrentWeapon->GetWeaponType());

    if (!FPSMontageData)
	{
		UE_LOG(LogTemp, Warning, TEXT("Faild to load FPS or Weapon Montages from local fire!"));
        return;
	}
    UAnimMontage* FPS_FireAnimMontage = FPSMontageData->FireMontage;
    if (!IsValid(FPS_FireAnimMontage))
        return;

    ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwner());
    if (!IsValid(BatoCharacter))
        return;

    USkeletalMeshComponent* FPSMesh = BatoCharacter->GetMesh1P();
    if (!IsValid(FPSMesh))
        return;

    UAnimInstance* FPSAnimInstance = FPSMesh->GetAnimInstance();

    if (!IsValid(FPSAnimInstance))
        return;

	FHitResult OutHit;
	CurrentWeapon->WeaponTrace(OutHit);
	CurrentWeapon->Local_Fire(OutHit, true);
	
    FPSAnimInstance->Montage_Play(FPS_FireAnimMontage);

	ServerFire(OutHit);
	OnRoundFired.Broadcast(CurrentWeapon->GetCurrentAmmo());
	
	GetWorld()->GetTimerManager().SetTimer(InTimerHandle, this, &UCombatComponent::LocalFire_Finished, CurrentWeapon->GetFireRate());
}

void UCombatComponent::LocalFire_Finished()
{
	if(!IsValid(CurrentWeapon)) return;

	if(!bFireButtonTriggred || CurrentWeapon->GetFireType() != EFireType::Auto || CurrentWeapon->GetCurrentAmmo() <= 0) // else make auto firing
		return;
	
	LocalFire();
}

void UCombatComponent::InitializeWeaponWidgets() const
{
	if (IsValid(CurrentWeapon))
	{
		OnReticleChanged.Broadcast(CurrentWeapon->GetReticleDynamicMaterialInstance(), CurrentWeapon->GetReticleParams());
		OnAmmoCounterChanged.Broadcast(CurrentWeapon->GetAmmoCounterDynamicMaterialInstance(), CurrentWeapon->GetCurrentAmmo(), CurrentWeapon->GetMagCapacity());
		OnWeaponWidgetChanged.Broadcast(CurrentWeapon->GetWeaponIcon(), CurrentWeapon->GetCurrentAmmo(), CurrentWeapon->CarriedAmmo);
	}
}

void UCombatComponent::ServerFire_Implementation(const FHitResult& OutHit)
{
	CurrentWeapon->TakeBullet();
	MulticastFire(OutHit);
}

void UCombatComponent::MulticastFire_Implementation(const FHitResult& OutHit)
{
	APawn* OwningPawn = Cast<APawn>(GetOwner());
	if(OwningPawn->IsLocallyControlled())
	{
		
	}
	else
	{
		if (!IsValid(WeaponData) || !IsValid(CurrentWeapon))
        	return;

    	const auto* TPS_MontageData =
        WeaponData->TPS_Montages.Find(CurrentWeapon->GetWeaponType());

    	if (!TPS_MontageData)
		{
			UE_LOG(LogTemp, Warning, TEXT("Faild to load FPS or Weapon Montages from local fire!"));
    	    return;
		}

    	UAnimMontage* TPS_FireAnimMontage = TPS_MontageData->FireMontage;

    	if (!IsValid(TPS_FireAnimMontage))
   	     return;

    	ABato_Character* BatoCharacter = Cast<ABato_Character>(GetOwner());

    	if (!IsValid(BatoCharacter))
        	return;

    	USkeletalMeshComponent* TPSMesh = BatoCharacter->GetMesh3P();

    	if (!IsValid(TPSMesh))
       		return;

		UAnimInstance* TPSAnimInstance = TPSMesh->GetAnimInstance();

    	if (!IsValid(TPSAnimInstance))
        	return;

		CurrentWeapon->Local_Fire(OutHit, false);
    	TPSAnimInstance->Montage_Play(TPS_FireAnimMontage);
	}
}