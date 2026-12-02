// Fill out your copyright notice in the Description page of Project Settings.


#include "TacticalAIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

ATacticalAIController::ATacticalAIController()
{
    // Crear el componente de percepción
    AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComp"));

    // Crear la configuración de la vista
    SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("Sight Config"));

    // Asignar el sentido dominante
    if (AIPerceptionComp && SightConfig)
    {
        AIPerceptionComp->ConfigureSense(*SightConfig);
        AIPerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());
    }
}