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
	for (URailPointComponent* Point : Points)
	{
		RemoveSCSNode(Point);
	}
	
	Points.Empty();
}

void ARailSectionEditor::CreatePoints()
{
	for (int i = 0; i < NumPoints.Num(); ++i)
	{
		for (int j = 0; j < NumPoints[i]; ++j)
		{
			FName CompName = FName(*FString::Printf(TEXT("Module_%d_Point_%d"), i, j));
			Points.Add(CreateSCSNode<URailPointComponent>(CompName, ModulesContainer));
		}
	}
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
TObjectPtr<NodeType> ARailSectionEditor::CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent)
{
	RP_CHECK_PTR_UOBJECT_LOG(ParentComponent, nullptr);
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, nullptr);
	
	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, nullptr);
	
	USCS_Node* NewNode = SCS->CreateNode(NodeType::StaticClass(), ComponentName);
	RP_CHECK_PTR_UOBJECT_LOG_COND(NewNode, RP_RSE_SHOW_ERRORS, nullptr);
	
	BP->Modify();
	SCS->Modify();
	
	NewNode->SetParent(ParentComponent);
	SCS->AddNode(NewNode);
	FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	
	return Cast<NodeType>(NewNode->ComponentTemplate);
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