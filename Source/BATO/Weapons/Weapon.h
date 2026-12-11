#pragma once

#include "BATO/Character/Bato_Character.h"
#include "BATO/Weapons/WeaponType.h"
#include "BATO/Weapons/SpecialWeaponType.h"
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	ESpecialWeaponType SpecialWeaponType;

	virtual void OnRep_Owner() override;

	UPROPERTY(EditAnywhere, Category = "Weapon|Aim")
	float AimFieldOfView;

	UPROPERTY(EditAnywhere, Category = "Weapon|Fire")
	float TraceDistance;
	UPROPERTY(EditAnywhere, Category = "Weapon|Fire")
	float TraceSphereRadius;
private:
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Mesh1P;
	
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> Mesh3P;

	void SetMeshVisibilities(APawn* OwningPawn) const;
public:
	const USkeletalMeshComponent* GetMesh1P() const { return Mesh1P; }
	const USkeletalMeshComponent* GetMesh3P() const { return Mesh3P; }

	virtual void Fire(FHitResult &OutHit);

	void AttachToCharacter(AActor* Character) const;

	EWeaponType GetWeaponType() const;
	ESpecialWeaponType GetSpecialWeaponType() const;

	UFUNCTION(BlueprintCallable)
	FORCEINLINE float GetAimFOV() const { return AimFieldOfView; }
};
