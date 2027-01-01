#pragma once

#include "BATO/Character/Bato_Character.h"
#include "BATO/Weapons/WeaponType.h"
#include "Chaos/ChaosEngineInterface.h"
#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Engine/Texture.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/Platform.h"
#include "Math/MathFwd.h"
#include "Templates/Casts.h"
#include "UObject/ObjectMacros.h"
#include "UObject/ObjectPtr.h"
#include "WeaponType.h"
#include "BATO/BatoTypes/BatoTypes.h"

#include "Weapon.generated.h"

class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

UENUM(BlueprintType)
enum class EFireType : uint8
{
	SemiAuto UMETA(DisplayName = "SemiAutomatic"),
	Auto UMETA(DisplayName = "Automatic")
};


UCLASS()
class BATO_API AWeapon : public AActor
{
	GENERATED_BODY()
	
public:	
	AWeapon();

	const USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }
	const USkeletalMeshComponent* GetMesh3P() const { return Mesh3P; }

	virtual void WeaponTrace(FHitResult &OutHit);

	virtual void Local_Fire(const FHitResult& OutHit, bool bFirstPerson);
	void TakeBullet();

	void AttachToOwningPawn() const;

	FORCEINLINE EWeaponType GetWeaponType() const;
	FORCEINLINE EFireType GetFireType() const { return FireType; }

	UFUNCTION(BlueprintCallable)
	FORCEINLINE float GetAimFOV() const { return AimFieldOfView; }
	FORCEINLINE float GetFireRate() const { return FireRate; }

	FORCEINLINE int32 GetCurrentAmmo() const { return CurrentAmmo; }
	FORCEINLINE int32 GetMagCapacity() const { return MagCapacity; }

	UMaterialInstanceDynamic* GetReticleDynamicMaterialInstance();
	UMaterialInstanceDynamic* GetAmmoCounterDynamicMaterialInstance();
	
	FORCEINLINE const FReticleParams& GetReticleParams() const;

	FORCEINLINE UTexture* GetWeaponIcon() const {return WeaponIcon; };

	UPROPERTY(ReplicatedUsing = OnRep_CarriedAmmo, EditDefaultsOnly, BlueprintReadOnly, Category = "Bato|Weapon|Ammo")
	int32 CarriedAmmo;
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EWeaponType WeaponType;

	virtual void OnRep_Owner() override;

	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|Aim")
	float AimFieldOfView;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bato|Weapon|Fire")
	EFireType FireType;

	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|Fire")
	float TraceDistance;
	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|Fire")
	float TraceSphereRadius;

	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|Fire")
	float FireRate;

	UFUNCTION(BlueprintImplementableEvent)
	void PlayFireEffects(const FVector& Impactpoint, const FVector& ImpactNormal, EPhysicalSurface ImpactSurfaceType, bool bFirstPerson);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bato|Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bato|Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh3P;

	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|Sound")
	TObjectPtr<USoundBase> FireSound;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bato|Weapon|Montages")
	TObjectPtr<UAnimMontage> FireMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bato|Weapon|Montages")
	TObjectPtr<UAnimMontage> ReloadMontage;

	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "Bato|Weapon|Ammo")
	int32 CurrentAmmo;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bato|Weapon|Ammo")
	int32 MagCapacity;
private:
	void SetMeshVisibilities(APawn* OwningPawn) const;

	UPROPERTY(EditDefaultsOnly, Category = "Bato|Weapon|UI")
	TObjectPtr<UMaterialInterface> ReticleMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Bato|Weapon|UI")
	TObjectPtr<UMaterialInterface> AmmoCounterMaterial;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynInst_Reticle;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DynInst_AmmoCounter;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Bato|Weapon|UI", meta=(AllowPrivateAccess = "true"))
	FReticleParams ReticleParams;

	UPROPERTY(EditAnywhere, Category = "Bato|Weapon|UI", meta=(AllowPrivateAccess = "true"))
	TObjectPtr<UTexture> WeaponIcon;

	UFUNCTION()
	void OnRep_CarriedAmmo();
};