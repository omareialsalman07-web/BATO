#pragma once

#include "BATO/Character/Bato_Character.h"
#include "BATO/Weapons/WeaponType.h"
#include "Chaos/ChaosEngineInterface.h"
#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Math/MathFwd.h"
#include "Templates/Casts.h"
#include "UObject/ObjectMacros.h"
#include "UObject/ObjectPtr.h"
#include "WeaponType.h"

#include "Weapon.generated.h"

class USkeletalMeshComponent;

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

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	EWeaponType WeaponType;

	virtual void OnRep_Owner() override;

	UPROPERTY(EditAnywhere, Category = "Weapon|Aim")
	float AimFieldOfView;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Fire")
	EFireType FireType;

	UPROPERTY(EditAnywhere, Category = "Weapon|Fire")
	float TraceDistance;
	UPROPERTY(EditAnywhere, Category = "Weapon|Fire")
	float TraceSphereRadius;

	UPROPERTY(EditAnywhere, Category = "Weapon|Fire")
	float FireRate;

	UFUNCTION(BlueprintImplementableEvent)
	void PlayFireEffects(const FVector& Impactpoint, const FVector& ImpactNormal, EPhysicalSurface ImpactSurfaceType, bool bFirstPerson);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh1P;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> Mesh3P;

	UPROPERTY(EditAnywhere, Category = "Weapon|Sound")
	TObjectPtr<USoundBase> FireSound;

	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Montages")
	TObjectPtr<UAnimMontage> FireMontage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Montages")
	TObjectPtr<UAnimMontage> ReloadMontage;
private:

	void SetMeshVisibilities(APawn* OwningPawn) const;
public:
	const USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }
	const USkeletalMeshComponent* GetMesh3P() const { return Mesh3P; }

	virtual void WeaponTrace(FHitResult &OutHit);

	virtual void Local_Fire(const FHitResult& OutHit, bool bFirstPerson);

	void AttachToCharacter(AActor* Character) const;

	FORCEINLINE EWeaponType GetWeaponType() const;
	FORCEINLINE EFireType GetFireType() const { return FireType; }

	UFUNCTION(BlueprintCallable)
	FORCEINLINE float GetAimFOV() const { return AimFieldOfView; }
	FORCEINLINE float GetFireRate() const { return FireRate; }

};
