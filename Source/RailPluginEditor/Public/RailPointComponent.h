// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "RailPointComponent.generated.h"

/**
 * 
 */
UCLASS()
class RAILPLUGINEDITOR_API URailPointComponent : public USphereComponent
{
	GENERATED_BODY()
	
public:
	UPROPERTY()
	FVector BasePointLocation = FVector::ZeroVector;
	UPROPERTY()
	FVector PointOffset = FVector::ZeroVector;
};
