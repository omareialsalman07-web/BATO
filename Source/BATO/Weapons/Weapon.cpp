
#include "Weapon.h"

#include "Animation/AnimInstance.h"
#include "BATO/Componets/CombatComponent.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "BATO/Interfaces/PlayerInterface.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Logging/LogMacros.h"
#include "Logging/LogVerbosity.h"
#include "Math/MathFwd.h"
#include "Templates/Casts.h"
#include "UObject/Linker.h"
#include "UObject/Object.h"
#include "UObject/UObjectBaseUtility.h"
#include "KismetTraceUtils.h"
#include "Kismet/KismetMathLibrary.h"
#include "BATO/BATO.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AWeapon::AWeapon()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bNetUseOwnerRelevancy = true;

	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh1P");
	RootComponent = Mesh1P;
	Mesh1P->CastShadow = false;
	Mesh1P->bReceivesDecals = false;
	Mesh1P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	Mesh3P = CreateDefaultSubobject<USkeletalMeshComponent>("Mesh3P");
	Mesh3P->SetupAttachment(Mesh1P);
	Mesh3P->CastShadow = true;
	Mesh3P->bReceivesDecals = false;
	Mesh3P->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

	Mesh1P->SetHiddenInGame(true);
	Mesh3P->SetHiddenInGame(true);

	AimFieldOfView = 65.0f;
	TraceDistance = 1000.0f;
	TraceSphereRadius = 5.0f;
	FireRate = 0.1f;

	CurrentAmmo = 5;
	MagCapacity = 10;
}

void AWeapon::BeginPlay()
{
	Super::BeginPlay();

}

void AWeapon::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void AWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const 
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWeapon, CurrentAmmo);
	DOREPLIFETIME(AWeapon, CarriedAmmo);
}

void AWeapon::OnRep_Owner()
{
	Super::OnRep_Owner();

	APawn* OwningPawn = GetInstigator();
	if(!OwningPawn || !OwningPawn->Implements<UPlayerInterface>()) return; // in case we drop the weapon (owner change to null) or the owner is not a player

	IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(OwningPawn);
	if(PlayerInterface->GetCombatComponent()->GetCurrentWeapon() != this)
	{	
		SetHidden(true);
	}
	AttachToOwningPawn();
}

void AWeapon::OnRep_CarriedAmmo()
{
	if(!IsValid(GetOwner()) || !GetOwner()->Implements<UPlayerInterface>()) return;
	IPlayerInterface* Player = Cast<IPlayerInterface>(GetOwner());
	if(!Player) return;

	UCombatComponent* CombatComponent = Player->GetCombatComponent();
	CombatComponent->OnAmmoChanged.Broadcast(CurrentAmmo, CarriedAmmo);
}

void AWeapon::SetMeshVisibilities(APawn* OwningPawn) const
{
	if (OwningPawn->IsLocallyControlled())
	{
		Mesh1P->SetHiddenInGame(false);
		Mesh3P->SetHiddenInGame(true);
	}
	else
	{
		Mesh1P->SetHiddenInGame(true);
		Mesh3P->SetHiddenInGame(false);
	}
}

void AWeapon::WeaponTrace(FHitResult &OutHit)
{
	ABato_Character* BatoCharacter = Cast<ABato_Character>(Owner);
	if(!IsValid(BatoCharacter)) return;

	APlayerController* PC = Cast<APlayerController>(BatoCharacter->GetController());
	if(!PC) return;

	FVector EyesWorldLocation; FRotator EyesWorldRotation;
	PC->GetActorEyesViewPoint(EyesWorldLocation, EyesWorldRotation);
	const FVector EyesWorldDirection = UKismetMathLibrary::GetForwardVector(EyesWorldRotation);

	FVector Start = EyesWorldLocation;
	FVector End = Start + EyesWorldDirection * TraceDistance;

	FCollisionQueryParams QueryParams;
	QueryParams.bReturnPhysicalMaterial = true;
	QueryParams.AddIgnoredActor(GetOwner());

	const bool bHit = GetWorld()->SweepSingleByChannel(OutHit, Start, End, FQuat::Identity,BATO_TraceChannels::ECC_WeaponTrace, FCollisionShape::MakeSphere(TraceSphereRadius),
	QueryParams);

	/*DrawDebugSphereTraceSingle(GetWorld(), Start, End, TraceSphereRadius,
		EDrawDebugTrace::ForDuration, bHit, OutHit,
		FColor::Green, FColor::Red, 5.f);*/

	if(!bHit)
	{
		OutHit.ImpactPoint = End;
	}
}

void AWeapon::Local_Fire(const FHitResult& OutHit, bool bFirstPerson)
{
	EPhysicalSurface ImpactSurfaceType = OutHit.PhysMaterial.IsValid(false) ? OutHit.PhysMaterial->SurfaceType.GetValue() : EPhysicalSurface::SurfaceType1;
	
	PlayFireEffects(OutHit.ImpactPoint, OutHit.ImpactNormal, ImpactSurfaceType, bFirstPerson);

	UGameplayStatics::PlaySoundAtLocation(this, FireSound, GetActorLocation());

	USkeletalMeshComponent* Mesh = bFirstPerson? Mesh1P : Mesh3P;
	UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
	if(AnimInstance == nullptr)
		return;

	if(!FireMontage)
	{
		if(GEngine)
		{
			GEngine->AddOnScreenDebugMessage
			(
				-1,
				3.0f,
				FColor::Red, 
				"Please insert fire montage to this weapon class"
			);
		}
		return;
	}

	AnimInstance->Montage_Play(FireMontage);
}

void AWeapon::TakeBullet()
{	
	// this only called on from the server
	CurrentAmmo = FMath::Clamp(CurrentAmmo - 1, 0, MagCapacity);
}

void AWeapon::AttachToOwningPawn() const
{
	APawn* OwningPawn = Cast<APawn>(GetOwner());
	if (!IsValid(OwningPawn) || !OwningPawn->Implements<UPlayerInterface>()) return;
	
	SetMeshVisibilities(OwningPawn);
	
	IPlayerInterface* PlayerInterface = Cast<IPlayerInterface>(OwningPawn);
	if(!PlayerInterface) return;

	const FName AttachPoint = PlayerInterface->GetWeaponAttachedPoint(WeaponType);
	USkeletalMeshComponent* PawnMesh1P = PlayerInterface->GetMesh1P();
	USkeletalMeshComponent* PawnMesh3P = PlayerInterface->GetMesh3P();
	
	Mesh1P->AttachToComponent(PawnMesh1P, FAttachmentTransformRules::KeepRelativeTransform, AttachPoint);
	Mesh3P->AttachToComponent(PawnMesh3P, FAttachmentTransformRules::KeepRelativeTransform, AttachPoint);

}

EWeaponType AWeapon::GetWeaponType() const
{
	return WeaponType;
}

UMaterialInstanceDynamic* AWeapon::GetReticleDynamicMaterialInstance()
{
	if(!IsValid(DynInst_Reticle))
	{
		DynInst_Reticle = UMaterialInstanceDynamic::Create(ReticleMaterial, this);
	}
	return DynInst_Reticle;
}

UMaterialInstanceDynamic* AWeapon::GetAmmoCounterDynamicMaterialInstance()
{
	if(!IsValid(DynInst_AmmoCounter))
	{
		DynInst_AmmoCounter = UMaterialInstanceDynamic::Create(AmmoCounterMaterial, this);
	}
	return DynInst_AmmoCounter;
}

FORCEINLINE const FReticleParams& AWeapon::GetReticleParams() const
{
	return ReticleParams;
}
