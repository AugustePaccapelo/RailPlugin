// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionEditor.h"
#include "RailMacro.h"
#include "RailPointComponent.h"
#include "RailSectionDataAsset.h"
#include "RailSectionObjectComponent.h"
#include "Engine/SCS_Node.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Engine/SimpleConstructionScript.h"
#include "Kismet2/BlueprintEditorUtils.h"

ARailSectionEditor::ARailSectionEditor()
{
	
}

void ARailSectionEditor::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	bool bIsStructurallyModifed = false;
	
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		ARailSectionEditor* CDO = Cast<ARailSectionEditor>(GetClass()->GetDefaultObject());
		CurrentSectionData = CDO->CurrentSectionData;
		
		ClearCurrentSplineComponents();
		CreateSplineComponents();
		BuildSplineMeshes();
		
		return;
	}

	BP->Modify();
	SCS->Modify();
	
	// After a compilation pointers have a high chance to be lost probably because 
	// We can't put a UPROPERTY & USTRUCT with a template
	// I tried this method to see if it's better like this or to cast every time we want a certain type
	FetchComponentsReferences();
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bRefreshActor) && bRefreshActor)
	{
		bRefreshActor = false;
		
		ShowEditorNotification(FText::FromString("Actor refreshed"), true);
	}
	
	bool bRebuild = false;
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bResetActor) && bResetActor)
	{
		bResetActor = false;
		bRebuild = true;
		
		ResetActor();
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bSaveData) && bSaveData)
	{
		bSaveData = false;
		
		SaveData();
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bLoadData) && bLoadData)
	{
		bLoadData = false;
		bRebuild = true;
		
		LoadData();
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, bAddNewObject) && bAddNewObject)
	{
		bAddNewObject = false;
		bRebuild = true;
		
		AddNewObject();
	}
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSectionEditor, NumPoints) || bRebuild)
	{
		UpdateComponents();
	
		bIsStructurallyModifed = true;
	}
	
	UpdateComponentsPositions();
	UpdateComponentsData();
	
	if (PropertyChangedEvent.ChangeType & EPropertyChangeType::ValueSet)
	{
		//bIsStructurallyModifed = true;
	}
	
	if (bIsStructurallyModifed)
	{
		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
	}
	else
	{
		BP->MarkPackageDirty();
	}
}

void ARailSectionEditor::OnConstruction(const FTransform& Transform)
{
	if (GetWorld())
	{
		FlushPersistentDebugLines(GetWorld());
		
		// Draw bounds
		FVector StartLength = FVector::ZeroVector;
		FVector EndLength = StartLength + FVector::ForwardVector * SectionLength;
		FVector StartWidth = FVector::ZeroVector;
		FVector EndWidth = StartWidth + FVector::RightVector * MaxSectionWidth;
		//DrawDebugLine(GetWorld(), StartLength, EndLength, FColor::Green, true);
		//DrawDebugLine(GetWorld(), StartWidth, EndWidth, FColor::Green, true);
		FVector Center = (EndLength - StartLength) * 0.5f + (EndWidth - StartWidth) * 0.5f;
		FVector Extends = (EndLength + EndWidth) * 0.5f;
		DrawDebugBox(GetWorld(), Center, Extends, FColor::Green, true);
		// Draw Width infos
		// Middle
		FVector MidSegmentStart = FVector::RightVector * MaxSectionWidth * 0.5f + FVector::ForwardVector * 100.0f;
		FVector MidSegmentEnd = MidSegmentStart + FVector::ForwardVector * -200.0f;
		DrawDebugLine(GetWorld(), MidSegmentStart, MidSegmentEnd, FColor::Red, true);
		// Pivot Pos
		FVector WidthStartToEnd = EndWidth - StartWidth;
		FVector PivotSegStart = WidthStartToEnd * AdditionalSpacingRatio + FVector::ForwardVector * 150.0f;
		FVector PivotSegEnd = PivotSegStart + FVector::ForwardVector * -300.0f;
		DrawDebugLine(GetWorld(), PivotSegStart, PivotSegEnd, FColor::Blue, true);
		
		// Draw modules pos
		for (int32 ModuleIndex = 0; ModuleIndex < NumPoints.Num(); ++ModuleIndex)
		{
			FVector ModulePos = GetPointLocationFromIndex(ModuleIndex, 0);
			
			FVector StartSeg = FVector(ModulePos.X, 0, 0) + FVector::RightVector * 50.0f;
			FVector EndSeg = StartSeg + FVector::RightVector * -100.0f;
			DrawDebugLine(GetWorld(), StartSeg, EndSeg, FColor::Red, true);
		}
	}
	
	UpdateComponents();
	
	UpdateComponentsPositions();
	UpdateComponentsData();
	
	ClearCurrentSplineComponents();
	CreateSplineComponents();
	BuildSplineMeshes();
}

void ARailSectionEditor::CreateDefaultComponents()
{
	Super::CreateDefaultComponents();
}

void ARailSectionEditor::UpdateComponents()
{
	int32 TargetNumModules = NumPoints.Num();

	for (int ModuleIndex = 0; ModuleIndex < TargetNumModules; ++ModuleIndex)
	{
		FName ModuleName = FName(*FString::Printf(TEXT("%s%03d"), *MODULE_PREFIX, ModuleIndex));
		USceneComponent* NewModule = nullptr;

		// If module exist just rename it
		if (PointsContainers.IsValidIndex(ModuleIndex))
		{
			NewModule = PointsContainers[ModuleIndex].Component;
			USCS_Node* ModuleNode = PointsContainers[ModuleIndex].SCSNode;
			
			if (IsValid(ModuleNode) && ModuleNode->GetVariableName() != ModuleName)
			{
				ModuleNode->SetVariableName(ModuleName, true);
			}
		}
		// Else create it & add to the array
		else
		{
			FRailComponentData<USceneComponent> NewModuleData = CreateSCSNode<USceneComponent>(
				ModuleName, ModulesContainer);
			NewModule = NewModuleData.Component;
			PointsContainers.Add(NewModuleData);
		}

		// Make sure we have all points needed;
		if (!Points.IsValidIndex(ModuleIndex))
		{
			Points.Add({});
		}

		if (!IsValid(NewModule))
		{
			RP_LOG_ERROR_COND(TEXT("Failed to create module %s."), RP_RSE_SHOW_ERRORS, *ModuleName.ToString())
			continue;
		}

		const int32 TargetNumPoints = NumPoints[ModuleIndex];
		
		for (int PointIndex = 0; PointIndex < TargetNumPoints; ++PointIndex)
		{
			FName CompName = FName(*FString::Printf(TEXT("%s%03d%s%03d"), *MODULE_PREFIX, ModuleIndex, *POINT_INTER, PointIndex));
			FRailComponentData<URailPointComponent> NewPointData;
			
			if (Points[ModuleIndex].IsValidIndex(PointIndex))
			{
				NewPointData = Points[ModuleIndex][PointIndex];
				
				if (IsValid(NewPointData.SCSNode) && NewPointData.SCSNode->GetVariableName() != CompName)
				{
					NewPointData.SCSNode->SetVariableName(CompName, true);
				}
			}
			else
			{
				NewPointData = CreateSCSNode<URailPointComponent>(CompName, NewModule);
				URailPointComponent* NewPoint = NewPointData.Component;
				
				if (!IsValid(NewPoint))
				{
					RP_LOG_ERROR_COND(TEXT("Failed to create point %s."), RP_RSE_SHOW_ERRORS, *CompName.ToString())
					continue;
				}
				
				Points[ModuleIndex].Add(NewPointData);
			}
		}
		
		// Clear excess of points
		const int32 CurrentNumPoints = Points[ModuleIndex].Num();
		const int32 NumPointsToRemove = CurrentNumPoints - TargetNumPoints;
		
		int32 PointIndexToRemove = -1;
		for (int i = 0; i < NumPointsToRemove; ++i)
		{
			PointIndexToRemove = CurrentNumPoints - i - 1;
			
			if (!Points[ModuleIndex].IsValidIndex(PointIndexToRemove))
			{
				continue;
			}
			
			RemoveSCSNode(Points[ModuleIndex][PointIndexToRemove].SCSNode);
			Points[ModuleIndex].RemoveAt(PointIndexToRemove);
		}
	}
	
	// Clear excess modules
	int32 CurrentNumModules = PointsContainers.Num();
	const int32 NumModulesToRemove = CurrentNumModules - TargetNumModules;
	
	int32 ModuleIndexToRemove = -1;
	for (int i = 0; i < NumModulesToRemove; ++i)
	{
		ModuleIndexToRemove = CurrentNumModules - i - 1;
		
		if (!PointsContainers.IsValidIndex(ModuleIndexToRemove))
		{
			continue;
		}
		
		if (Points.IsValidIndex(ModuleIndexToRemove))
		{
			for (int j = Points[ModuleIndexToRemove].Num() - 1; j >= 0; --j)
			{
				RemoveSCSNode(Points[ModuleIndexToRemove][j].SCSNode);
				Points[ModuleIndexToRemove].RemoveAt(j);
			}
		}
		
		RemoveSCSNode(PointsContainers[ModuleIndexToRemove].SCSNode);
		PointsContainers.RemoveAt(ModuleIndexToRemove);
	}
}

void ARailSectionEditor::UpdateComponentsPositions()
{
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);

	AActor* PreviewActor = SCS->GetComponentEditorActorInstance();
	RP_CHECK_PTR_UOBJECT_LOG_COND(PreviewActor, RP_RSE_SHOW_ERRORS)
	
	TArray<USceneComponent*> Components;
	PreviewActor->GetComponents<USceneComponent>(Components);
	
	for (int ModuleIndex = 0; ModuleIndex < NumPoints.Num(); ++ModuleIndex)
	{
		for (int PointIndex = 0; PointIndex < NumPoints[ModuleIndex]; ++PointIndex)
		{
			if (!Points.IsValidIndex(ModuleIndex) || !Points[ModuleIndex].IsValidIndex(PointIndex))
			{
				continue;
			}
			
			URailPointComponent* Point = Points[ModuleIndex][PointIndex].Component;
			
			if (!IsValid(Point))
			{
				continue;
			}

			USCS_Node* PointNode = Points[ModuleIndex][PointIndex].SCSNode;
			
			Point->Modify();
			
			FVector NewPointPos = GetPointLocationFromIndex(ModuleIndex, PointIndex);
			FVector OldPointPos = Point->PointData.BasePointPos;
			FVector OldPointLocalLocation = Point->GetRelativeLocation();
			FVector PointOffset = OldPointLocalLocation - OldPointPos;
			FVector NewPointRelativeLocation = NewPointPos + PointOffset;
			
			Point->SetRelativeLocation(NewPointRelativeLocation);
			Point->PointData.BasePointPos = NewPointPos;
			Point->PointData.PosOffset = PointOffset;
			Point->PointData.ModuleIndex = ModuleIndex;
			Point->PointData.PointIndex = PointIndex;
			
			FName VariableName = PointNode->GetVariableName();
			
			for (USceneComponent* Component : Components)
			{
				if (Component->GetFName() == VariableName)
				{
					Component->SetRelativeLocation(NewPointRelativeLocation);
					break;
				}
			}
		}
	}
}

void ARailSectionEditor::UpdateComponentsData()
{
	CurrentSectionData.Modules.Empty();
	
	for (TArray<FRailComponentData<URailPointComponent>> Module : Points)
	{
		FRailModule ModuleData;
		for (FRailComponentData<URailPointComponent> Point : Module)
		{
			if (!IsValid(Point.Component))
			{
				continue;
			}
			
			ModuleData.Points.Add(Point.Component->PointData);
		}
		
		CurrentSectionData.Modules.Add(ModuleData);
	}
}

void ARailSectionEditor::FetchComponentsReferences()
{
	struct FModuleInfo
	{
		int32 ModuleIndex = INDEX_NONE;
		FRailComponentData<USceneComponent> ModuleNode;
		TArray<FRailComponentData<URailPointComponent>> Points;
		
		void SortPoints()
		{
			Points.Sort([](const FRailComponentData<URailPointComponent>& A, const FRailComponentData<URailPointComponent>& B)
			{
				return GetPointIndexFromName(A.SCSNode->GetVariableName().ToString())
					< GetPointIndexFromName(B.SCSNode->GetVariableName().ToString());
			});
		}
	};
	
	PointsContainers.Empty();
	Points.Empty();
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);
	
	TArray<USCS_Node*> ModuleNodes;
	TArray<USCS_Node*> PointsNodes;
	
	// Index : Info
	TMap<int32, FModuleInfo> NodesInfos;
	
	// Fetch all nodes in the actor using their names
	TArray<USCS_Node*> AllNodes = SCS->GetAllNodes();
	for (USCS_Node* Node : AllNodes)
	{
		if (!IsValid(Node))
		{
			continue;
		}
		
		const FString NodeName = Node->GetVariableName().ToString();
		
		if (!NodeName.StartsWith(MODULE_PREFIX))
		{
			continue;
		}
		
		// If contains point inter it's a point, if not it's a module
		if (NodeName.Contains(POINT_INTER))
		{
			
			
			if (IsValid(ObjectsContainer) && Node->ParentComponentOrVariableName == ObjectsContainer->GetName())
			{
				FRailComponentData<URailSectionObjectComponent> ObjectData;
				ObjectData.SCSNode = Node;
				ObjectData.Component = Cast<URailSectionObjectComponent>(Node->ComponentTemplate);
				SectionObjects.Add(ObjectData);
				continue;
			}
			
			FRailComponentData<URailPointComponent> NodeData;
			
			NodeData.SCSNode = Node;
			NodeData.Component = Cast<URailPointComponent>(Node->ComponentTemplate);
			
			int32 ModuleIndex = GetModuleIndexFromName(NodeName);
			
			if (ModuleIndex == INDEX_NONE)
			{
				continue;
			}
			
			if (!NodesInfos.Contains(ModuleIndex))
			{
				FModuleInfo ModuleInfo;
				ModuleInfo.ModuleIndex = ModuleIndex;
				ModuleInfo.Points.Add(NodeData);
				NodesInfos.Add(ModuleIndex, ModuleInfo);
			}
			else
			{
				NodesInfos[ModuleIndex].Points.Add(NodeData);
			}
		}
		else
		{
			FRailComponentData<USceneComponent> NodeData;
			
			NodeData.SCSNode = Node;
			NodeData.Component = Cast<USceneComponent>(Node->ComponentTemplate);
			
			int32 ModuleIndex = GetModuleIndexFromName(NodeName);
			
			if (ModuleIndex == INDEX_NONE)
			{
				continue;
			}
			
			if (!NodesInfos.Contains(ModuleIndex))
			{
				FModuleInfo ModuleInfo;
				ModuleInfo.ModuleIndex = ModuleIndex;
				ModuleInfo.ModuleNode = NodeData;
				NodesInfos.Add(ModuleIndex, ModuleInfo);
			}
			else
			{
				NodesInfos[ModuleIndex].ModuleIndex = ModuleIndex;
				NodesInfos[ModuleIndex].ModuleNode = NodeData;
			}
		}
	}
	
	// Put them in our variables
	
	TArray<int32> AllModuleIndex;
	NodesInfos.GetKeys(AllModuleIndex);
	AllModuleIndex.Sort();
	
	for (int32 ModuleIndex : AllModuleIndex)
	{
		FModuleInfo ModuleInfo = NodesInfos[ModuleIndex];
		
		if (ModuleInfo.ModuleIndex == INDEX_NONE || !IsValid(ModuleInfo.ModuleNode.SCSNode))
		{
			for (FRailComponentData<URailPointComponent> Point : ModuleInfo.Points)
			{
				RemoveSCSNode(Point.SCSNode);
			}
			
			continue;
		}
		
		PointsContainers.Add(ModuleInfo.ModuleNode);
		
		ModuleInfo.SortPoints();
		Points.Add(ModuleInfo.Points);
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

template <class NodeType>
FRailComponentData<NodeType> ARailSectionEditor::CreateSCSNode(FName ComponentName, USceneComponent* ParentComponent)
{
	FRailComponentData<NodeType> PointData;

	RP_CHECK_PTR_UOBJECT_LOG(ParentComponent, PointData);

	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, PointData);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, PointData);

	// The component may already exist but template got lost
	
	USCS_Node* NewNode = SCS->FindSCSNode(ComponentName);
	if (IsValid(NewNode))
	{
		PointData.SCSNode = NewNode;
		PointData.Component = Cast<NodeType>(NewNode->ComponentTemplate);
	}
	else
	{
		NewNode = SCS->CreateNode(NodeType::StaticClass(), ComponentName);
		RP_CHECK_PTR_UOBJECT_LOG_COND(NewNode, RP_RSE_SHOW_ERRORS, PointData);

		PointData.SCSNode = NewNode;
		PointData.Component = Cast<NodeType>(NewNode->ComponentTemplate);
	}
	
	if (ParentComponent->IsDefaultSubobject())
	{
		NewNode->SetParent(ParentComponent);
		SCS->AddNode(NewNode);
	}
	else
	{
		USCS_Node* SCSNode = SCS->FindSCSNode(ParentComponent->GetFName());
		RP_CHECK_PTR_UOBJECT_LOG_COND(SCSNode, RP_RSE_SHOW_ERRORS, PointData);

		SCSNode->AddChildNode(NewNode);
	}
	
	return PointData;
}

void ARailSectionEditor::RemoveSCSNode(USCS_Node* ComponentToRemove) const
{
	RP_CHECK_PTR_UOBJECT_LOG(ComponentToRemove);

	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS);

	ComponentToRemove->Modify();

	SCS->RemoveNode(ComponentToRemove);
}

int32 ARailSectionEditor::GetModuleIndexFromName(const FString& ModuleName)
{
	TArray<FString> Parts;
	ModuleName.ParseIntoArray(Parts, TEXT("_"));
	
	if (Parts.Num() < 2)
	{
		return INDEX_NONE;
	}
	
	return FCString::Atoi(*Parts[1]);
}

int32 ARailSectionEditor::GetPointIndexFromName(const FString& PointName)
{
	TArray<FString> Parts;
	PointName.ParseIntoArray(Parts, TEXT("_"));
	
	if (Parts.Num() < 4)
	{
		return INDEX_NONE;
	}
	
	return FCString::Atoi(*Parts[3]);
}

void ARailSectionEditor::ResetActor()
{
	CurrentSectionData.Reset();
	
	NumPoints.Empty();
	for (int i = 0; i < 5; ++i)
	{
		NumPoints.Add(4);
	}
	
	for (TArray<FRailComponentData<URailPointComponent>> Module : Points)
	{
		for (FRailComponentData<URailPointComponent> Point : Module)
		{
			if (!IsValid(Point.Component))
			{
				continue;
			}
			
			FRailPoint& PointData = Point.Component->PointData;
			PointData.Connections = static_cast<int32>(ERailNodeConnection::Straight);
			PointData.PosOffset = FVector::ZeroVector;
			Point.Component->SetRelativeLocation(PointData.BasePointPos);
		}
	}
	
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, 
		ShowEditorNotification(FText::FromString("Failed to reset, check logs."), false));

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, 
		ShowEditorNotification(FText::FromString("Failed to reset, check logs."), false));
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(ObjectsContainer, RP_RSE_SHOW_ERRORS, 
		ShowEditorNotification(FText::FromString("Failed to reset, check logs."), false));
	
	TArray<USCS_Node*> Nodes = SCS->GetAllNodes();
	for (USCS_Node* Node : Nodes)
	{
		if (!IsValid(Node))
		{
			continue;
		}
		
		if (Node->ParentComponentOrVariableName == ObjectsContainer->GetName())
		{
			RemoveSCSNode(Node);
		}
	}
	
	ShowEditorNotification(FText::FromString("Actor reset"), true);
}

void ARailSectionEditor::SaveData()
{
	RP_CHECK_PTR_LOG_COND(DataAsset, RP_SHOW_RS_ERRORS, 
		ShowEditorNotification(FText::FromString("Failed to save, check logs."), false))
	
	URailSectionDataAsset* Asset = LoadObject<URailSectionDataAsset>(this, DataAsset.GetPath());
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(Asset, RP_RSE_SHOW_ERRORS,
		ShowEditorNotification(FText::FromString("Failed to save, check logs."), false))
	
	Asset->Modify();
	
	FRailSectionInfo Section = CurrentSectionData;
	
	for (FRailComponentData<URailSectionObjectComponent> ObjectNode : SectionObjects)
	{
		if (!IsValid(ObjectNode.Component))
		{
			continue;
		}
		
		FSectionObject ObjectData;
		ObjectData.ActorClassToSpawn = ObjectNode.Component->ActorToSpawn;
		ObjectData.Transform = ObjectNode.Component->GetComponentTransform();
		Section.Objects.Add(ObjectData);
	}
	
	if (Asset->Sections.Contains(SectionName))
	{
		Asset->Sections[SectionName] = Section;
	}
	else
	{
		Asset->Sections.Add(SectionName, Section);
	}
	
	Asset->MarkPackageDirty();
	
	ShowEditorNotification(FText::FromString("Section saved."), true);
}

void ARailSectionEditor::LoadData()
{
	RP_CHECK_PTR_LOG_COND(DataAsset, RP_RSE_SHOW_ERRORS, 
		ShowEditorNotification(FText::FromString("Failed to load, check logs."), false))
	
	if (!DataAsset->Sections.Contains(SectionName))
	{
		ShowEditorNotification(FText::FromString("Failed to load, does not contain Section Name."), false);
		return;
	}

	ResetActor();
	
	CurrentSectionData = DataAsset->Sections[SectionName];
	
	NumPoints.Empty();
	
	for (FRailModule& Module : CurrentSectionData.Modules)
	{
		NumPoints.Add(Module.Points.Num());
	}
	
	UpdateComponents();
	
	for (int32 ModuleIndex = 0; ModuleIndex < NumPoints.Num(); ++ModuleIndex)
	{
		for (int32 PointIndex = 0; PointIndex < NumPoints[ModuleIndex]; ++PointIndex)
		{
			if (!Points.IsValidIndex(ModuleIndex) || !Points[ModuleIndex].IsValidIndex(PointIndex) || !IsValid(Points[ModuleIndex][PointIndex].Component))
			{
				continue;
			}
			if (!CurrentSectionData.Modules.IsValidIndex(ModuleIndex) || !CurrentSectionData.Modules[ModuleIndex].Points.IsValidIndex(PointIndex))
			{
				continue;
			}
			
			URailPointComponent* Point = Points[ModuleIndex][PointIndex].Component;
			
			Point->PointData = CurrentSectionData.Modules[ModuleIndex].Points[PointIndex];
			Point->SetRelativeLocation(Point->PointData.GetLocalPosition());
		}
	}
	
	for (FSectionObject ObjectData : CurrentSectionData.Objects)
	{
		FRailComponentData<URailSectionObjectComponent> ObjectComp;
		if (!TryCreateNewSectionObject(ObjectComp) || !IsValid(ObjectComp.Component))
		{
			continue;
		}
		
		ObjectComp.Component->ActorToSpawn = ObjectData.ActorClassToSpawn;
		ObjectComp.Component->SetRelativeTransform(ObjectData.Transform);
	}
	
	ShowEditorNotification(FText::FromString("Section loaded."), true);
}

void ARailSectionEditor::AddNewObject()
{
	FRailComponentData<URailSectionObjectComponent> ObjectComp;
	if (!TryCreateNewSectionObject(ObjectComp))
	{
		ShowEditorNotification(FText::FromString("Failed to create an object, check the logs."), false);
	}
	
	ShowEditorNotification(FText::FromString("New object created"), true);
}

bool ARailSectionEditor::TryCreateNewSectionObject(FRailComponentData<URailSectionObjectComponent>& CreatedObjectComponent)
{
	UBlueprint* BP = Cast<UBlueprint>(GetClass()->ClassGeneratedBy);
	RP_CHECK_PTR_UOBJECT_LOG_COND(BP, RP_RSE_SHOW_ERRORS, false);

	USimpleConstructionScript* SCS = BP->SimpleConstructionScript;
	RP_CHECK_PTR_UOBJECT_LOG_COND(SCS, RP_RSE_SHOW_ERRORS, false);
	
	// 1000 Limit hard coded because of the format _000
	for (int32 i = 0; i < 1000; ++i)
	{
		FName CompName = FName(*FString::Printf(TEXT("%s%03d"), *OBJECT_PREFIX, i));
		if (!SCS->FindSCSNode(CompName))
		{
			CreatedObjectComponent = CreateSCSNode<URailSectionObjectComponent>(CompName, ObjectsContainer);
			SectionObjects.Add(CreatedObjectComponent);
			return true;
		}
	}
	
	return false;
}