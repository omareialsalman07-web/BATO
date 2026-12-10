// Fill out your copyright notice in the Description page of Project Settings.


#include "Bato_Character.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BATO/Componets/CombatComponent.h"
#include "BATO/Weapons/Weapon.h"
#include "BATO/Data/WeaponData.h"
#include "Net/UnrealNetwork.h"
#include "UObject/CoreNetTypes.h"


ABato_Character::ABato_Character()
{
	PrimaryActorTick.bCanEverTick = true;

	//bReplicates = true;

	GetCharacterMovement()->MovementState.bCanCrouch = true;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>("SpringArm");
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->TargetArmLength = 0.f;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 15.f;
	SpringArm->bUsePawnControlRotation = true;

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>("FirstPersonCamera");
	FirstPersonCamera->SetupAttachment(SpringArm);
	FirstPersonCamera->bUsePawnControlRotation = false;
	DefaultFieldOfView = 90.0f;

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh1P");
	Mesh1P->SetupAttachment(FirstPersonCamera);
	Mesh1P->bOnlyOwnerSee = true;
	Mesh1P->bOwnerNoSee = false;
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->bReceivesDecals = false;
	Mesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	Mesh1P->PrimaryComponentTick.TickGroup = TG_PrePhysics;
	
	GetMesh()->bOnlyOwnerSee = false;
	GetMesh()->bOwnerNoSee = true;
	GetMesh()->bReceivesDecals = false;

	CombatComponent = CreateDefaultSubobject<UCombatComponent>("CombatComponent");
	CombatComponent->SetIsReplicated(true);

	UE_LOG(LogTemp, Warning,
    TEXT("Constructor | Character: %p | Component: %p"),
    this,
    CombatComponent.Get());
}

void ABato_Character::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning,
        TEXT("Character: %p"), this);

    UE_LOG(LogTemp, Warning,
        TEXT("Component Member: %p"), CombatComponent.Get());

    UCombatComponent* Found =
        FindComponentByClass<UCombatComponent>();

    UE_LOG(LogTemp, Warning,
        TEXT("Found Component: %p"), Found);

    UE_LOG(LogTemp, Warning,
        TEXT("Components Count: %d"),
        GetComponents().Num());
}

void ABato_Character::PossessedBy(AController *NewController)
{
	Super::PossessedBy(NewController);

	if(IsValid(CombatComponent)) {
		CombatComponent->SpawnInventory();
	}
}

void ABato_Character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const 
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    
}

void ABato_Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	_CalculateFabrik_SocketTransform();
}


void ABato_Character::_CalculateFabrik_SocketTransform()
{
    if (!IsValid(CombatComponent)
        || !IsValid(CombatComponent->GetCurrentWeapon())
        || !IsValid(CombatComponent->GetCurrentWeapon()->GetMesh3P()))
    {
        return;
    }

	FABRIK_SocketTransform = CombatComponent->GetCurrentWeapon()->GetMesh3P()->GetSocketTransform("FABRIK_Socket", RTS_World);

	FVector OutPosition;
	FRotator OutRotation;
	GetMesh()->TransformToBoneSpace("hand_r", FABRIK_SocketTransform.GetLocation(), FABRIK_SocketTransform.GetRotation().Rotator(), OutPosition, OutRotation);
	
	FABRIK_SocketTransform.SetLocation(OutPosition);
	FABRIK_SocketTransform.SetRotation(OutRotation.Quaternion());
}

void ABato_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
	
void ABato_Character::Input_Fire_Weapon_Pressed()
{
	CombatComponent->Initial_Fire_Weapon_Pressed();
}

void ABato_Character::Input_Fire_Weapon_Released()
{
	CombatComponent->Initial_Fire_Weapon_Released();
}

void ABato_Character::Input_Aim_Weapon_Pressed()
{
	CombatComponent->Initial_Aim_Weapon_Pressed();
	OnAim(true);
}

void ABato_Character::Input_Aim_Weapon_Released()
{
	CombatComponent->Initial_Aim_Weapon_Released();
	OnAim(false);
}

void ABato_Character::Input_Cycle_Weapon_Pressed()
{
	CombatComponent->Initial_Cycle_Weapon_Pressed();
}

void ABato_Character::Input_Reload_Weapon_Pressed()
{
	CombatComponent->Initial_Reload_Weapon_Pressed();

}

FName ABato_Character::GetWeaponAttachedPoint(const EWeaponType &WeaponType)
{
	checkf(CombatComponent->WeaponData, TEXT("Please fill out weapon data"));
	return *CombatComponent->WeaponData->GripPoints.Find(WeaponType);
}

const TObjectPtr<UCombatComponent> ABato_Character::GetCombatComponent() const
{
	return CombatComponent;
}

float ABato_Character::GetFixedAO_Pitch() const
{
	float ao_Pitch = GetBaseAimRotation().Pitch;
	if(ao_Pitch > 90.f && !IsLocallyControlled()) // fix the mapping from [270, 360] to [-90, 0] because that happen when comprissing aim rotation for optimization for unreal
	{
		ao_Pitch -= 360;
	}

	return ao_Pitch;
}

const FTransform& ABato_Character::Get_FABRIK_SocketTransform() const
{
	return FABRIK_SocketTransform;
}

USkeletalMeshComponent* ABato_Character::GetMesh1P() const {
	return Mesh1P;
}

USkeletalMeshComponent* ABato_Character::GetMesh3P() const {
	return GetMesh();
}