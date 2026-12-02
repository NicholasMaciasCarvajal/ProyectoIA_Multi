#include "GA_Sprint.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Character.h"

UGA_Sprint::UGA_Sprint()
{
	// Instanciada por actor para mantener el estado de la habilidad, y LocalPredicted para respuesta inmediata en cliente
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	// Configuración de Tags
	FGameplayTag SprintTag = FGameplayTag::RequestGameplayTag(FName("State.Movement.Sprinting"));
	FGameplayTag StunTag = FGameplayTag::RequestGameplayTag(FName("State.Debuff.Stunned"));

	// El tag que se usa para llamar a esta habilidad
	AbilityTags.AddTag(SprintTag);

	// Mientras la habilidad esté activa, el Owner tendrá este tag automáticamente
	ActivationOwnedTags.AddTag(SprintTag);

	// No se puede sprintar si se tiene el tag de Stun
	ActivationBlockedTags.AddTag(StunTag);

	// Cancelar el sprint si recibimos el tag de Stun mientras corremos
	CancelAbilitiesWithTag.AddTag(StunTag);
}

void UGA_Sprint::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	// CommitAbility verifica costos (si hubiera Stamina) y cooldowns. Si falla, cancela.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	if (ACharacter* Character = Cast<ACharacter>(ActorInfo->AvatarActor.Get()))
	{
		// Aumentamos la velocidad a 800
		Character->GetCharacterMovement()->MaxWalkSpeed = 800.f;
	}
}

void UGA_Sprint::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (ACharacter* Character = Cast<ACharacter>(ActorInfo->AvatarActor.Get()))
	{
		// Regresamos a la velocidad base que configuraste en tu Character (500)
		Character->GetCharacterMovement()->MaxWalkSpeed = 500.f;
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}