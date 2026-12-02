// Copyright Epic Games, Inc. All Rights Reserved.

#include "ProyectoIA_MultiCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "DrawDebugHelpers.h"
#include "AbilitySystemComponent.h"
#include "ProyectoIA_MultiPlayerState.h"
#include "GameplayTagsManager.h"
#include "WeaponComponent.h"
#include "ProyectoIA_Multi.h"
#include "GameFramework/PlayerState.h"
#include "ProyectoIA_MultiPlayerController.h"

namespace
{
	const TCHAR* NetModeToString(const ENetMode NetMode)
	{
		switch (NetMode)
		{
		case NM_Standalone:
			return TEXT("Standalone");


		case NM_DedicatedServer:
			return TEXT("DedicatedServer");


		case NM_ListenServer:
			return TEXT("ListenServer");


		case NM_Client:
			return TEXT("Client");


		default:
			return TEXT("Unknown");
		}
	}
}

AProyectoIA_MultiCharacter::AProyectoIA_MultiCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	WeaponComponent = CreateDefaultSubobject<UWeaponComponent>(TEXT("WeaponComponent"));

	SprintTag = UGameplayTagsManager::Get().RequestGameplayTag(FName("State.Movement.Sprinting"), true);
	StunTag = UGameplayTagsManager::Get().RequestGameplayTag(FName("State.Debuff.Stunned"), true);

}

void AProyectoIA_MultiCharacter::BeginPlay()
{
	Super::BeginPlay();

	const ENetMode NetMode = GetNetMode();

	const FString Label = FString::Printf(
		TEXT("%s | %s | Local=%s"),
		NetModeToString(NetMode),
		*UEnum::GetValueAsString(GetLocalRole()),
		IsLocallyControlled() ? TEXT("true") : TEXT("false")
	);


	if (NetMode != NM_DedicatedServer)
	{
		DrawDebugString(
			GetWorld(),
			FVector(0.0, 0.0, 120.0),
			Label,
			this,
			IsLocallyControlled() ? FColor::Green : FColor::Cyan,
			60.0f,
			true
		);
	}
}

void AProyectoIA_MultiCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AProyectoIA_MultiCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AProyectoIA_MultiCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AProyectoIA_MultiCharacter::Look);
	
		EnhancedInputComponent->BindAction(DestroyInput, ETriggerEvent::Started, this, &AProyectoIA_MultiCharacter::OnDestroy);

		EnhancedInputComponent->BindAction(FireInput, ETriggerEvent::Started, this, &AProyectoIA_MultiCharacter::DoFire);

		EnhancedInputComponent->BindAction(SprintInput, ETriggerEvent::Started, this, &AProyectoIA_MultiCharacter::StartSprinting);
	
		EnhancedInputComponent->BindAction(SprintInput, ETriggerEvent::Completed, this, &AProyectoIA_MultiCharacter::StopSprinting);
	}
	else
	{
		UE_LOG(LogProyectoIA_Multi, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AProyectoIA_MultiCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AProyectoIA_MultiCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AProyectoIA_MultiCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AProyectoIA_MultiCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AProyectoIA_MultiCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AProyectoIA_MultiCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AProyectoIA_MultiCharacter::OnDestroy()
{
	if (CurrentPS)
	{
		CurrentPS->SetScore(CurrentPS->GetScore() + 1.0f);
	}

	if (!IsLocallyControlled()) return;

	if (AProyectoIA_MultiPlayerController* PC = Cast<AProyectoIA_MultiPlayerController>(GetController()))
	{
		PC->Server_SolicitarRespawn();
	}
}

void AProyectoIA_MultiCharacter::GiveDefaultAbilities()
{
	// Las habilidades solo se otorgan en el servidor (Authority)
	if (!HasAuthority())
	{
		return;
	}

	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		for (TSubclassOf<UGameplayAbility> AbilityClass : DefaultAbilities)
		{
			if (AbilityClass)
			{
				// Otorga la habilidad (Nivel 1, InputID por defecto, y el Character como SourceObject)
				ASC->GiveAbility(FGameplayAbilitySpec(AbilityClass, 1, INDEX_NONE, this));
			}
		}
	}
}

void AProyectoIA_MultiCharacter::DoFire()
{
	if (WeaponComponent)
	{
		WeaponComponent->TryStartFire();
	}
}

void AProyectoIA_MultiCharacter::StartSprinting()
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		// Intenta activar cualquier habilidad que posea el tag "State.Movement.Sprinting"
		FGameplayTagContainer TagContainer(SprintTag);
		ASC->TryActivateAbilitiesByTag(TagContainer);
	}
}

void AProyectoIA_MultiCharacter::StopSprinting()
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		// Cancela activamente las habilidades relacionadas al tag de Sprint
		FGameplayTagContainer TagContainer(SprintTag);
		ASC->CancelAbilities(&TagContainer);
	}
}

bool AProyectoIA_MultiCharacter::HasStateTag(FGameplayTag& TagToCheck)
{
	AProyectoIA_MultiPlayerState* PS = GetPlayerState<AProyectoIA_MultiPlayerState>();

	if (PS)
	{
		if (UAbilitySystemComponent* ASC = PS->GetAbilitySystemComponent())
		{
			return ASC->HasMatchingGameplayTag(TagToCheck);
		}
		return false;
	}
	return false;
}

void AProyectoIA_MultiCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	CurrentPS = GetPlayerState();
	if (CurrentPS)
	{
		if (IsLocallyControlled())
		{
			UE_LOG(LogTemp, Display, TEXT("Player: %d, Score : %f"), CurrentPS->GetPlayerId(), CurrentPS->GetScore());
		}

		// INICIALIZAR GAS EN EL CLIENTE
		if (AProyectoIA_MultiPlayerState* PS = Cast<AProyectoIA_MultiPlayerState>(CurrentPS))
		{
			PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, this);
		}
	}
}

UAbilitySystemComponent* AProyectoIA_MultiCharacter::GetAbilitySystemComponent() const
{
	if (CurrentPS)
	{
		return Cast<IAbilitySystemInterface>(CurrentPS)->GetAbilitySystemComponent();
	}
	return nullptr;
}

void AProyectoIA_MultiCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	CurrentPS = GetPlayerState();
	if (CurrentPS)
	{
		if (IsLocallyControlled())
		{
			UE_LOG(LogTemp, Display, TEXT("Player: %d, Score : %f"), CurrentPS->GetPlayerId(), CurrentPS->GetScore());
		}

		// INICIALIZAR GAS EN EL SERVIDOR
		if (AProyectoIA_MultiPlayerState* PS = Cast<AProyectoIA_MultiPlayerState>(CurrentPS))
		{
			PS->GetAbilitySystemComponent()->InitAbilityActorInfo(PS, this);

			// OTORGAR HABILIDADES INICIALES
			GiveDefaultAbilities();
		}
	}
}

void AProyectoIA_MultiCharacter::ToggleStun(bool bIsStunned)
{
	if (UAbilitySystemComponent* ASC = GetAbilitySystemComponent())
	{
		if (bIsStunned)
		{
			if (!ASC->HasMatchingGameplayTag(StunTag))
			{
				ASC->AddLooseGameplayTag(StunTag);
			}
		}
		else
		{
			ASC->RemoveLooseGameplayTag(StunTag);
		}
	}
}
