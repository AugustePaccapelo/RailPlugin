// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "RailSectionEditor.generated.h"

#define RP_RSE_SHOW_ERRORS true

class URailPointComponent;
/**
 * 
 */
UCLASS()
class RAILPLUGINEDITOR_API ARailSectionEditor : public ARailSection
{
	GENERATED_BODY()
	
protected:
	UPROPERTY()
	TObjectPtr<USceneComponent> ModulesContainer;
	UPROPERTY()
	TArray<TObjectPtr<URailPointComponent>> Points; 
	
	UPROPERTY(EditAnywhere)
	TArray<int32> NumPoints;
	
public:
	ARailSectionEditor();
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	
protected:
	UFUNCTION(BlueprintCallable, Category="RailUtilities|Editor")
	static void ShowEditorNotification(const FText& Message, bool bSuccess);
	
	virtual void CreateDefaultComponents();
	virtual void RebuildComponents();
	virtual void UpdateComponents();
	virtual void ClearAllComponents();
	virtual void CreatePoints();
	
	template<class NodeType>
	TObjectPtr<NodeType> CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent);
	void RemoveSCSNode(UActorComponent* ComponentToRemove) const;
};
