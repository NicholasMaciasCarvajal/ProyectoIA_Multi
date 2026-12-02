#include "ProyectoIA_MultiPlayerState.h"
#include "AbilitySystemComponent.h"
#include "BaseAttributeSet.h"

AProyectoIA_MultiPlayerState::AProyectoIA_MultiPlayerState()
{
	// Crear el componente GAS
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);

	// Mixed es ideal para multijugador con personajes controlados por jugadores
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	// Crear el inventario de estadísticas
	AttributeSet = CreateDefaultSubobject<UBaseAttributeSet>(TEXT("AttributeSet"));

	// La frecuencia de actualización de red del PlayerState por defecto es baja, la subimos un poco para GAS
	NetUpdateFrequency = 100.0f;
}

UAbilitySystemComponent* AProyectoIA_MultiPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}