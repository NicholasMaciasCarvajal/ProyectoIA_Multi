// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
//#include "Data/IAimSource.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "ProyectoIA_MultiCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class APlayerState;
class UInputAction;
class UWeaponComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AProyectoIA_MultiCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	/** Weapon component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UWeaponComponent* WeaponComponent;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* DestroyInput;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* FireInput;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* SprintInput;

public:

	/** Constructor */
	AProyectoIA_MultiCharacter();

	APlayerState* CurrentPS;

protected:

	virtual void BeginPlay() override;

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void OnDestroy();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoFire();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void StartSprinting();

	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void StopSprinting();

	UFUNCTION(BlueprintCallable, Category = "Input")
	bool HasStateTag(FGameplayTag& TagToCheck);


public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

	virtual void OnRep_PlayerState();

	virtual void PossessedBy(AController* NewController) override;

	void InitAbilityActorInfo();

	UFUNCTION(BlueprintCallable, Category = "State")
	void ToggleStun(bool bIsStunned);

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

public:
	// Arreglo para configurar las habilidades desde el Blueprint del personaje
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Abilities")
	TArray<TSubclassOf<class UGameplayAbility>> DefaultAbilities;

	// Función para otorgar las habilidades al componente
	void GiveDefaultAbilities();

private:
	FGameplayTag SprintTag;

	FGameplayTag StunTag;

};

