// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ETacticalTypes.generated.h" 

UENUM(BlueprintType)
enum class ETacticalState : uint8
{
    Patrol      UMETA(DisplayName = "Patrulla"),
    Flank       UMETA(DisplayName = "Flanqueo"),
    TakeCover   UMETA(DisplayName = "Buscar Cobertura"),
    Pressure    UMETA(DisplayName = "Presión Frontal")
};

USTRUCT(BlueprintType)
struct FTacticalStateProbabilities : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markov Probabilities")
    float P_Flank;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markov Probabilities")
    float P_Cover;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Markov Probabilities")
    float P_Pressure;

    // Constructor por defecto basado en los ejemplos de Alerta
    FTacticalStateProbabilities()
        : P_Flank(0.50f)
        , P_Cover(0.30f)
        , P_Pressure(0.20f)
    {
    }
};

class PROYECTOIA_MULTI_API ETacticalTypes
{
public:
    ETacticalTypes();
    ~ETacticalTypes();
};