// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "RailSection.h"
#include "RailSectionDataAsset.generated.h"

/**
 * 
 */
UCLASS()
class RAILPLUGIN_API URailSectionDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()
	
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="SectionData")
	TMap<FName, FRailSectionInfo> Sections;
};