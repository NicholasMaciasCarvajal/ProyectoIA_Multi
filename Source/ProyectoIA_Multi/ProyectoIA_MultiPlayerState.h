#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "ProyectoIA_MultiPlayerState.generated.h"

class UAbilitySystemComponent;
class UBaseAttributeSet;

UCLASS()
class PROYECTOIA_MULTI_API AProyectoIA_MultiPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AProyectoIA_MultiPlayerState();

	// Interfaz obligatoria de GAS
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UBaseAttributeSet* GetAttributeSet() const { return AttributeSet; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS")
	UAbilitySystemComponent* AbilitySystemComponent;

	UPROPERTY(Transient)
	UBaseAttributeSet* AttributeSet;
};