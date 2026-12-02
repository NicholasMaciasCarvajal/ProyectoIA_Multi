#include "WeaponComponent.h"
#include "GameFramework/Character.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagsManager.h"
#include "DrawDebugHelpers.h" // Para visualizar el rayo temporalmente

UWeaponComponent::UWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	// Activamos la replicación para el componente, necesario para los RPC (Server_Fire)
	SetIsReplicatedByDefault(true);
}

void UWeaponComponent::TryStartFire()
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter || !OwnerCharacter->GetController()) return;

	// Obtenemos la posición de la cámara del jugador para saber a dónde apuntar
	FVector CameraLocation;
	FRotator CameraRotation;
	OwnerCharacter->GetController()->GetPlayerViewPoint(CameraLocation, CameraRotation);

	FVector TraceStart = CameraLocation;
	FVector TraceEnd = TraceStart + (CameraRotation.Vector() * TraceDistance);

	// Le pedimos al servidor que efectúe el disparo real
	Server_Fire(TraceStart, TraceEnd);

	// Nota: Aquí podrías reproducir el sonido/partícula del disparo localmente 
	// para que el jugador sienta el juego responsivo al instante sin esperar al servidor.
}

bool UWeaponComponent::Server_Fire_Validate(FVector TraceStart, FVector TraceEnd)
{
	// Aquí podrías validar que el TraceStart no esté a kilómetros del jugador (Anti-Cheat)
	return true;
}

void UWeaponComponent::Server_Fire_Implementation(FVector TraceStart, FVector TraceEnd)
{
	ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter) return;

	FHitResult HitResult;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerCharacter); // No te dispares a ti mismo

	// Lanzamos el rayo en el servidor
	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

	// Dibujamos el rayo rojo para hacer pruebas (Bórralo cuando el juego esté listo)
	DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Red, false, 2.0f);

	if (bHit && HitResult.GetActor())
	{
		DrawDebugSphere(GetWorld(), HitResult.ImpactPoint, 10.f, 12, FColor::Red, false, 2.0f);

		// Si quien dispara tiene GAS...
		if (IAbilitySystemInterface* OwnerASI = Cast<IAbilitySystemInterface>(OwnerCharacter))
		{
			// ...Aplicamos el daño al objetivo
			ApplyDamageToTarget(OwnerASI->GetAbilitySystemComponent(), HitResult.GetActor(), HitResult);
		}
	}
}

void UWeaponComponent::ApplyDamageToTarget(UAbilitySystemComponent* SourceASC, AActor* TargetActor, const FHitResult& HitResult)
{
	if (!SourceASC || !TargetActor || !DamageEffectClass) return;

	// Revisamos si a quien le disparamos tiene sistema de atributos (GAS)
	if (IAbilitySystemInterface* TargetASI = Cast<IAbilitySystemInterface>(TargetActor))
	{
		UAbilitySystemComponent* TargetASC = TargetASI->GetAbilitySystemComponent();
		if (TargetASC)
		{
			FGameplayEffectContextHandle EffectContext = SourceASC->MakeEffectContext();
			EffectContext.AddHitResult(HitResult);

			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(DamageEffectClass, 1.0f, EffectContext);

			if (SpecHandle.IsValid())
			{
				FGameplayTag DamageTag = FGameplayTag::RequestGameplayTag(FName("Effect.Damage.Physical"));
				SpecHandle.Data.Get()->SetSetByCallerMagnitude(DamageTag, BaseWeaponDamage);

				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
		}
	}
}