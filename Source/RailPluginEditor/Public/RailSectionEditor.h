// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "RailSectionEditor.generated.h"

#define RP_RSE_SHOW_ERRORS true

class URailSectionObjectComponent;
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
	TArray<FRailComponentData<USceneComponent>> PointsContainers;
	TArray<TArray<FRailComponentData<URailPointComponent>>> Points;
	TArray<FRailComponentData<URailSectionObjectComponent>> SectionObjects;
	
	UPROPERTY(EditAnywhere, Category="RailSection|Actions")
	bool bRefreshActor = false;
	UPROPERTY(EditAnywhere, Category="RailSection|Actions")
	bool bResetActor = false;
	UPROPERTY(EditAnywhere, Category="RailSection|Actions")
	bool bSaveData = false;
	UPROPERTY(EditAnywhere, Category="RailSection|Actions")
	bool bLoadData = false;
	UPROPERTY(EditAnywhere, Category="RailSection|Actions")
	bool bAddNewObject = false;
	
public:
	const FString MODULE_PREFIX = "Module_";
	const FString POINT_INTER = "_Point_";
	const FString OBJECT_PREFIX = "Object_";
	
public:
	ARailSectionEditor();
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void OnConstruction(const FTransform& Transform) override;
	
protected:
	UFUNCTION(BlueprintCallable, Category="RailUtilities|Editor")
	static void ShowEditorNotification(const FText& Message, bool bSuccess);
	
	virtual void CreateDefaultComponents() override;
	virtual void UpdateComponents();
	virtual void UpdateComponentsPositions();
	virtual void UpdateComponentsData();
	
	virtual void FetchComponentsReferences();
	
	template<class NodeType>
	FRailComponentData<NodeType> CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent);
	void RemoveSCSNode(USCS_Node* ComponentToRemove) const;
	
	static int32 GetModuleIndexFromName(const FString& ModuleName);
	static int32 GetPointIndexFromName(const FString& PointName);
	
	virtual bool TryCreateNewSectionObject(FRailComponentData<URailSectionObjectComponent>& CreatedObjectComponent);
	
	virtual void ResetActor();
	virtual void SaveData();
	virtual void LoadData();
	virtual void AddNewObject();
};