// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "RailSectionActor.generated.h"

/**
 * 
 */
UCLASS()
class RAILPLUGIN_API ARailSectionActor : public ARailSection
{
	GENERATED_BODY()
	
public:
	virtual void OnConstruction(const FTransform& Transform) override;
	
	UFUNCTION(BlueprintCallable, Category="RailSection|Data")
	virtual void FetchSectionFromData(bool bRegisterPoints = true);
	UFUNCTION(BlueprintCallable, Category="RailSection|Data")
	virtual void GiveData(const FRailSectionInfo& NewData, bool bRegisterPoints = true);
	UFUNCTION(BlueprintCallable, Category="RailSection|Data")
	virtual void UpdateData(bool bRegisterPoints = true);
};
