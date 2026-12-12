
#include "CombatComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BATO/Character/Bato_Character.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Weapons/Weapon.h"
#include "BATO/Data/WeaponData.h"
#include "Chaos/ChaosEngineInterface.h"
#include "Engine/Engine.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Templates/Casts.h"
#include "UObject/Object.h"
#include "Net/UnrealNetwork.h"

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
	CurrentWeapon->AttachToCharacter(GetOwner());
}

void UCombatComponent::Initial_Fire_Weapon_Pressed()
{
    LocalFire(true);
}

void UCombatComponent::Initial_Fire_Weapon_Released()
{
	if(GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 0.5f, FColor::Black, "Fire Weapon Releaced", false);
	}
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

	SelectItem(0);
}

void UCombatComponent::DestroyInventory()
{
	// TODO: Destroy the inventory once we have one.
}

const AWeapon* UCombatComponent::GetCurrentWeapon() const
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

void UCombatComponent::SelectItem(int inventoryItemIndex)
{
	inventoryItemIndex = inventoryItemIndex % 1; // to make from 0 to 1
	if(Inventory.Num() > inventoryItemIndex)
	{
		CurrentWeapon = Inventory[inventoryItemIndex];
		CurrentWeapon->AttachToCharacter(GetOwner());
	}
}

void UCombatComponent::Server_Aim_Implementation(bool bPressed)
{
	bAim = bPressed;
}

void UCombatComponent::LocalAim(bool bPressed)
{
	bAim = bPressed;
}

void UCombatComponent::LocalFire(bool bPressed)
{
	if (!IsValid(WeaponData) || !IsValid(CurrentWeapon))
        return;

    const auto* FPSMontageData =
        WeaponData->FPS_Montages.Find(CurrentWeapon->GetWeaponType());

    const auto* WeaponMontageData =
        WeaponData->Weapon_Montages.Find(CurrentWeapon->GetSpecialWeaponType());

    if (!FPSMontageData || !WeaponMontageData)
	{
		UE_LOG(LogTemp, Warning, TEXT("Faild to load FPS or Weapon Montages from local fire!"));
        return;
	}
    UAnimMontage* FPS_FireAnimMontage = FPSMontageData->FireMontage;
    UAnimMontage* WeaponFireAnimMontage = WeaponMontageData->FireMontage;

    if (!IsValid(FPS_FireAnimMontage) ||
        !IsValid(WeaponFireAnimMontage))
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
}

void UCombatComponent::ServerFire_Implementation(const FHitResult& OutHit)
{
	MulticastFire(OutHit);
}

void UCombatComponent::MulticastFire_Implementation(const FHitResult& OutHit)
{
	if (!IsValid(WeaponData) || !IsValid(CurrentWeapon))
        return;

    const auto* TPS_MontageData =
        WeaponData->TPS_Montages.Find(CurrentWeapon->GetWeaponType());

    const auto* WeaponMontageData =
        WeaponData->Weapon_Montages.Find(CurrentWeapon->GetSpecialWeaponType());

    if (!TPS_MontageData || !WeaponMontageData)
	{
		UE_LOG(LogTemp, Warning, TEXT("Faild to load FPS or Weapon Montages from local fire!"));
        return;
	}

    UAnimMontage* TPS_FireAnimMontage = TPS_MontageData->FireMontage;
    UAnimMontage* WeaponFireAnimMontage = WeaponMontageData->FireMontage;

    if (!IsValid(TPS_FireAnimMontage) ||
        !IsValid(WeaponFireAnimMontage))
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