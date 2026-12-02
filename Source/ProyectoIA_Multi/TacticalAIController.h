// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "TacticalAIController.generated.h"

class UAIPerceptionComponent;
class UAISenseConfig_Sight;

UCLASS()
class PROYECTOIA_MULTI_API ATacticalAIController : public AAIController
{
	GENERATED_BODY()
	
public:
    ATacticalAIController();

protected:
    // Componente nativo para percibir al objetivo
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Perception")
    UAIPerceptionComponent* AIPerceptionComp;

    // Configuración del sentido de la vista
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Perception")
    UAISenseConfig_Sight* SightConfig;

};
