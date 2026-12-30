// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "BATO/Weapons/Weapon.h"
#include "CoreMinimal.h"
#include "Delegates/DelegateCombinations.h"
#include "GameFramework/Character.h"
#include "Math/MathFwd.h"
#include "UObject/ObjectMacros.h"
#include "UObject/ObjectPtr.h"
#include "BATO/Interfaces/PlayerInterface.h"

#include "Bato_Character.generated.h"

class UCombatComponent;

UCLASS()
class BATO_API ABato_Character : public ACharacter, public IPlayerInterface
{
	GENERATED_BODY()

public:
	ABato_Character();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void Input_Fire_Weapon_Pressed();
	void Input_Fire_Weapon_Released();

	void Input_Aim_Weapon_Pressed();
	void Input_Aim_Weapon_Released();

	void Input_Cycle_Weapon_Pressed();
	void Input_Reload_Weapon_Pressed();

	// ** Player Interface **
	virtual FName GetWeaponAttachedPoint(const EWeaponType &WeaponType) override;
	virtual USkeletalMeshComponent* GetMesh1P() const override;
	virtual USkeletalMeshComponent* GetMesh3P() const override;
	virtual UCombatComponent* GetCombatComponent() const override;
	virtual float GetMovementFactor() const override;
	// ** Player Interface **

	UFUNCTION(BlueprintCallable)
	float GetFixedAO_Pitch() const;

	UFUNCTION(BlueprintCallable)
	const FTransform& Get_FABRIK_SocketTransform() const;

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController *NewController) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UCombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)	
	TObjectPtr<class UCameraComponent> FirstPersonCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	float DefaultFieldOfView;

	UFUNCTION(BlueprintImplementableEvent)
	void OnAim(bool bAim);

	UPROPERTY(BlueprintReadOnly)
	FTransform FABRIK_SocketTransform;

	UPROPERTY(Replicated, BlueprintReadOnly)
	bool bInAir;

private:
	UPROPERTY(VisibleAnywhere)	
	TObjectPtr<class USkeletalMeshComponent> Mesh1P;

	UPROPERTY(VisibleAnywhere)	
	TObjectPtr<class USpringArmComponent> SpringArm;

	void _CalculateFabrik_SocketTransform();
};
