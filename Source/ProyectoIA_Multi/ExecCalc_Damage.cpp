#include "ExecCalc_Damage.h"
#include "BaseAttributeSet.h"
#include "AbilitySystemComponent.h"

// Estructura de ayuda para capturar el atributo Health de forma segura
struct FDamageStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(Health);

	FDamageStatics()
	{
		// Capturamos Health del Target (el que recibe el disparo)
		DEFINE_ATTRIBUTE_CAPTUREDEF(UBaseAttributeSet, Health, Target, false);
	}
};

static const FDamageStatics& DamageStatics()
{
	static FDamageStatics Statics;
	return Statics;
}

UExecCalc_Damage::UExecCalc_Damage()
{
	// Le decimos al sistema qué atributos necesitamos leer para este cálculo
	RelevantAttributesToCapture.Add(DamageStatics().HealthDef);
}

void UExecCalc_Damage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, OUT FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	// 1. Extraemos el contexto (quién disparó y dónde impactó)
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const FGameplayEffectContextHandle& ContextHandle = Spec.GetContext();
	const FHitResult* HitResult = ContextHandle.GetHitResult();

	// 2. Obtenemos el daño base. En lugar de quemar un número, usamos tu Tag para leer el daño 
	// que le pasaremos dinámicamente desde el arma usando "SetByCaller".
	FGameplayTag DamageTag = FGameplayTag::RequestGameplayTag(FName("Effect.Damage.Physical"));
	float FinalDamage = Spec.GetSetByCallerMagnitude(DamageTag, false, 0.0f);

	// 3. Lógica matemática de impacto (Ejemplo: Headshot)
	if (HitResult)
	{
		// Si en tu esqueleto el hueso de la cabeza se llama "head" o "Spine_03", etc.
		if (HitResult->BoneName == "head")
		{
			FinalDamage *= 2.0f; // Daño crítico x2
		}
	}

	// Podrías añadir más lógica aquí: si el Target tiene un tag de escudo, dividir el daño a la mitad, etc.

	// 4. Aplicamos el daño. Lo hacemos negativo porque se restará a la Salud (Health).
	if (FinalDamage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(
			FGameplayModifierEvaluatedData(DamageStatics().HealthProperty, EGameplayModOp::Additive, -FinalDamage)
		);
	}
}