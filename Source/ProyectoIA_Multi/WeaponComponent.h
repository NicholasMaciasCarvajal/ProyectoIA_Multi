#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayEffect.h"
#include "WeaponComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PROYECTOIA_MULTI_API UWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWeaponComponent();

	// Efecto de daño que usará el ExecCalc
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Weapon")
	TSubclassOf<class UGameplayEffect> DamageEffectClass;

	// Daño base del arma
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Weapon")
	float BaseWeaponDamage = 25.0f;

	// Distancia máxima del rayo (Hitscan)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "GAS|Weapon")
	float TraceDistance = 10000.0f;

	// Función que tu Character llamará al presionar el input
	void TryStartFire();

protected:
	// RPC: El cálculo de impacto y daño SIEMPRE debe ocurrir en el servidor para evitar trampas
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_Fire(FVector TraceStart, FVector TraceEnd);

	// Inyección del daño mediante GAS (Lo movimos aquí desde el Character)
	void ApplyDamageToTarget(class UAbilitySystemComponent* SourceASC, AActor* TargetActor, const FHitResult& HitResult);
};