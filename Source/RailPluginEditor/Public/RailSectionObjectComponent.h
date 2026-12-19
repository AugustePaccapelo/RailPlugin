// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "RailSectionObjectComponent.generated.h"

/**
 * 
 */
UCLASS()
class RAILPLUGINEDITOR_API URailSectionObjectComponent : public USphereComponent
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection")
	TSubclassOf<AActor> ActorToSpawn = nullptr;
};
