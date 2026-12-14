// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "RailSectionEditor.generated.h"

#define RP_RSE_SHOW_ERRORS true

class URailPointComponent;

template<class ComponentType>
struct FRailComponentData
{
	USCS_Node* SCSNode = nullptr;
	ComponentType* Component = nullptr;
};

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

	TArray<FRailComponentData<USceneComponent>> PointsContainers;
	TArray<TArray<FRailComponentData<URailPointComponent>>> Points;
	
	UPROPERTY(EditAnywhere)
	TArray<int32> NumPoints;
	
public:
	const FString MODULE_PREFIX = "Module_";
	const FString POINT_INTER = "_Point_";
	
public:
	ARailSectionEditor();
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	
protected:
	UFUNCTION(BlueprintCallable, Category="RailUtilities|Editor")
	static void ShowEditorNotification(const FText& Message, bool bSuccess);
	
	virtual void CreateDefaultComponents();
	virtual void UpdateComponents();
	
	virtual void FetchComponentsReferences();
	
	template<class NodeType>
	FRailComponentData<NodeType> CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent);
	void RemoveSCSNode(USCS_Node* ComponentToRemove) const;
	
	static int32 GetModuleIndexFromName(const FString& ModuleName);
	static int32 GetPointIndexFromName(const FString& PointName);
};