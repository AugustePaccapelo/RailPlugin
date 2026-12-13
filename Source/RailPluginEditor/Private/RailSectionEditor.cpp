// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionEditor.h"
#include "RailMacro.h"
#include "RailPointComponent.h"
#include "Engine/SCS_Node.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Engine/SimpleConstructionScript.h"
#include "Kismet2/BlueprintEditorUtils.h"

ARailSectionEditor::ARailSectionEditor()
{
	CreateDefaultComponents();
}

void ARailSectionEditor::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}
	
	ClearAllComponents();
	CreatePoints();
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);
	
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
}

void ARailSectionEditor::OnConstruction(const FTransform& Transform)
{
	
}

void ARailSectionEditor::CreateDefaultComponents()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>("RootComponent"));
	
	ModulesContainer = CreateDefaultSubobject<USceneComponent>("ModulesContainer");
	ModulesContainer->SetupAttachment(RootComponent);
}

void ARailSectionEditor::RebuildComponents()
{
	
}

void ARailSectionEditor::UpdateComponents()
{
	
}

void ARailSectionEditor::ClearAllComponents()
{
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	BP->Modify();
	SCS->Modify();
	
	for (FRailComponentData PointData : Points)
	{
		RemoveSCSNode(PointData.SCSNode);
	}
	
	Points.Empty();
	
	for (USceneComponent* PointContainer : PointsContainers)
	{
		RemoveSCSNode(PointContainer);
	}
	
	PointsContainers.Empty();
	
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
}

void ARailSectionEditor::CreatePoints()
{
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	BP->Modify();
	SCS->Modify();
	
	for (int i = 0; i < NumPoints.Num(); ++i)
	{
		FName ModuleName = FName(*FString::Printf(TEXT("Module_%d"), i));
		FRailComponentData<USceneComponent> NewModuleData;
		NewModuleData = CreateSCSNode<USceneComponent>(ModuleName, ModulesContainer);
		USceneComponent* NewModule = NewModuleData.Component;
		
		if (!IsValid(NewModule))
		{
			RP_LOG_ERROR_COND(TEXT("Failed to create module %s."), RP_RSE_SHOW_ERRORS, *ModuleName.ToString())
			continue;
		}
		
		PointsContainers.Add(NewModule);
		
		//FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
		
		for (int j = 0; j < NumPoints[i]; ++j)
		{
			FName CompName = FName(*FString::Printf(TEXT("Module_%d_Point_%d"), i, j));
			
			FRailComponentData<URailPointComponent> NewPointData;
			NewPointData = CreateSCSNode<URailPointComponent>(CompName, NewModuleData.SCSNode);
			URailPointComponent* NewPoint = NewPointData.Component;
			
			if (!IsValid(NewPoint))
			{
				RP_LOG_ERROR_COND(TEXT("Failed to create point %s."), RP_RSE_SHOW_ERRORS, *CompName.ToString())
				continue;
			}
			
			Points.Add(NewPointData);
		}
	}
	
	//FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
}

void ARailSectionEditor::ShowEditorNotification(const FText& Message, bool bSuccess)
{
#ifdef WITH_EDITOR
	
	FNotificationInfo NotifInfo(Message);
	
	NotifInfo.ExpireDuration = 3.0f;
	NotifInfo.FadeOutDuration = 1.0f;
	NotifInfo.bFireAndForget = true;
	NotifInfo.bUseSuccessFailIcons = true;
	
	TSharedPtr<SNotificationItem> Notification = FSlateNotificationManager::Get().AddNotification(NotifInfo);
	
	if (Notification.IsValid())
	{
		Notification->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}
	
#endif
}

template<class NodeType>
FRailComponentData<NodeType> ARailSectionEditor::CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent)
{
	FRailComponentData<NodeType> PointData;
	
	RP_CHECK_PTR_UOBJECT_LOG(ParentComponent, PointData);
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, PointData);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, PointData);
	
	USCS_Node* NewNode = SCS->CreateNode(NodeType::StaticClass(), ComponentName);
	RP_CHECK_PTR_UOBJECT_LOG_COND(NewNode, RP_RSE_SHOW_ERRORS, PointData);
	
	PointData.SCSNode = NewNode;
	PointData.Component = Cast<NodeType>(NewNode->ComponentTemplate);
	
	BP->Modify();
	SCS->Modify();
	
	if (ParentComponent->IsDefaultSubobject())
	{
		NewNode->SetParent(ParentComponent);
	}
	else
	{
		USCS_Node* SCSNode = SCS->FindSCSNode(ParentComponent->GetFName());
		RP_CHECK_PTR_UOBJECT_LOG_COND(SCSNode, RP_RSE_SHOW_ERRORS, PointData);
		
		NewNode->SetParent(SCSNode);
	}
	
	SCS->AddNode(NewNode);
	
	return PointData;
}

template<class NodeType>
FRailComponentData<NodeType> ARailSectionEditor::CreateSCSNode(FName ComponentName, USCS_Node* ParentComponent)
{
	FRailComponentData<NodeType> PointData;
	
	RP_CHECK_PTR_UOBJECT_LOG(ParentComponent, PointData);
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, PointData);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, PointData);
	
	USCS_Node* NewNode = SCS->CreateNode(NodeType::StaticClass(), ComponentName);
	RP_CHECK_PTR_UOBJECT_LOG_COND(NewNode, RP_RSE_SHOW_ERRORS, PointData);
	
	PointData.SCSNode = NewNode;
	PointData.Component = Cast<NodeType>(NewNode->ComponentTemplate);
	
	BP->Modify();
	SCS->Modify();
	
	//NewNode->SetParent(ParentComponent);
	ParentComponent->AddChildNode(NewNode);
	
	//SCS->AddNode(NewNode);
	
	return PointData;
}

void ARailSectionEditor::RemoveSCSNode(UActorComponent* ComponentToRemove) const
{
	RP_CHECK_PTR_UOBJECT_LOG(ComponentToRemove);
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	BP->Modify();
	SCS->Modify();
	
	ComponentToRemove->Modify();
	
	USCS_Node* SCSNode = SCS->FindSCSNode(ComponentToRemove->GetFName());
	RP_CHECK_PTR_UOBJECT_LOG(SCSNode);
	
	SCS->RemoveNode(SCSNode);
}

void ARailSectionEditor::RemoveSCSNode(USCS_Node* ComponentToRemove) const
{
	RP_CHECK_PTR_UOBJECT_LOG(ComponentToRemove);
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	BP->Modify();
	SCS->Modify();
	
	ComponentToRemove->Modify();
	
	SCS->RemoveNode(ComponentToRemove);
}