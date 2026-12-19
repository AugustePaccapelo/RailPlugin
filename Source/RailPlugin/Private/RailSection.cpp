// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"

#include "RailMacro.h"
#include "RailSectionDataAsset.h"
#include "RailUtilities.h"
#include "Components/SplineComponent.h"
#include "Components/SplineMeshComponent.h"

bool FRailPoint::DoesConnectionsInclude(const ERailNodeConnection& Connection) const
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

TArray<ERailNodeConnection> FRailPoint::GetConnectionsAsArray(const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList) const
{
	return URailUtilities::FlagToEnumFilter(Connections, Filter, bFilterAsWhiteList);
}

FVector FRailPoint::GetLocalPosition() const
{
	return BasePointPos + PosOffset;
}

void FRailSectionInfo::Reset()
{
	RandomWeight = 1.0f;
	IndexOfStartRails.Empty();
	IndexOfEndRails.Empty();
	Modules.Empty();
	Objects.Empty();
}

ARailSection::ARailSection()
{
	PrimaryActorTick.bCanEverTick = false;
	
	CreateDefaultComponents();
}

void ARailSection::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ARailSection, ExistingNames))
	{
		SectionName = ExistingNames;
	}
}

void ARailSection::CreateDefaultComponents()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>("RootComponent"));

	ModulesContainer = CreateDefaultSubobject<USceneComponent>("ModulesContainer");
	ModulesContainer->SetupAttachment(RootComponent);
	
	SplinesContainer = CreateDefaultSubobject<USceneComponent>("SplinesContainer");
	SplinesContainer->SetupAttachment(RootComponent);
	
	SplinesMeshContainer = CreateDefaultSubobject<USceneComponent>("SplinesMeshContainer");
	SplinesMeshContainer->SetupAttachment(RootComponent);
	
	ObjectsContainer = CreateDefaultSubobject<USceneComponent>("ObjectsContainer");
	ObjectsContainer->SetupAttachment(RootComponent);
}

FVector ARailSection::GetPointLocationFromIndex(int32 ModuleIndex, int32 PointIndex) const
{
	/*
	0 <= pivot <= 1
	S = (width - (numRail-1)*spacing)*pivot
	*/
	
	const float NumModules = NumPoints.Num();
	const float ModuleLength = SectionLength / FMath::Max(NumModules, 1);
	
	const float NumRailsInModule = NumPoints.IsEmpty() ? 1 : NumPoints[FMath::Clamp(ModuleIndex, 0, NumModules - 1)];
	//const float AdaptedRailSpacing = MaxSectionWidth > 0 ? MaxSectionWidth / FMath::Max((NumRailsInModule + 1), 1) : UE_BIG_NUMBER;
	const float AdaptedRailSpacing = MaxSectionWidth > 0 ? MaxSectionWidth / FMath::Max((NumRailsInModule - 1 + AdditionalSpacingRatio*2), 1) : UE_BIG_NUMBER;
	const float RailSpacing = BaseRailSpacing > 0 ? FMath::Min(BaseRailSpacing, AdaptedRailSpacing) : AdaptedRailSpacing;
	//const float RailSpacing = MaxSectionWidth / FMath::Max((NumRailsInModule - 1 + RailStartPivotOffset*2), 1);
	
	//const float SectionWidth = FMath::Min(MaxSectionWidth, RailSpacing * NumRailsInModule);
	//const float RailStart = (SectionWidth - (NumRailsInModule-1)*RailSpacing)*RailStartPivotOffset;
	const float RailStart = RailSpacing * AdditionalSpacingRatio;
	
	const float ModulePosition = ModuleLength * ModuleIndex;
	const float RailPosition = RailStart + RailSpacing * PointIndex;
	
	return {
		ModulePosition,
		RailPosition,
		0.0f
	};
}

float ARailSection::GetSectionLength() const
{
	return SectionLength;
}

TObjectPtr<USplineComponent> ARailSection::GetNewSplineComponentFromPool()
{
	USplineComponent* Spline = nullptr;
	while (!IsValid(Spline) && !SplineComponentsPool.IsEmpty())
	{
		Spline = SplineComponentsPool.Pop();
	}
	if (!IsValid(Spline))
	{
		Spline = CreateNewSplineComponent();
	}
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(Spline, RP_SHOW_RS_ERRORS, nullptr)
	CurrentSplineComponents.Add(Spline);
	return Spline;
}

TObjectPtr<USplineComponent> ARailSection::CreateNewSplineComponent()
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		RP_LOG_ERROR_COND("Cannot create new spline on CDO.", RP_SHOW_RS_ERRORS);
		return nullptr;
	}
	
	RP_CHECK_WORLD(nullptr)
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(SplinesContainer, RP_SHOW_RS_ERRORS, nullptr)
	
	USplineComponent* Spline = NewObject<USplineComponent>(this, USplineComponent::StaticClass());
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(Spline, RP_SHOW_RS_ERRORS, nullptr)
	
	Spline->SetupAttachment(SplinesContainer);
	Spline->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(Spline);
	Spline->RegisterComponent();
	Spline->ClearSplinePoints();
	
	return Spline;
}

void ARailSection::CreateSplineAndAddToPool()
{
	USplineComponent* Spline = CreateNewSplineComponent();
	ReturnSplineToPool(Spline);
}

void ARailSection::ReturnSplineToPool(USplineComponent* SplineComponent)
{
	if (!IsValid(SplineComponent))
	{
		return;
	}
	
	SplineComponent->ClearSplinePoints();
	SplineComponent->SetRelativeLocation(PoolLocation);
	SplineComponentsPool.Push(SplineComponent);
	if (CurrentSplineComponents.Contains(SplineComponent))
	{
		CurrentSplineComponents.Remove(SplineComponent);
	}
}

void ARailSection::ClearCurrentSplineComponents()
{
	int32 NumSplines = CurrentSplineComponents.Num();
	for (int SplineIndex = NumSplines - 1; SplineIndex >= 0; --SplineIndex)
	{
		ReturnSplineToPool(CurrentSplineComponents[SplineIndex]);
	}
	CurrentSplineComponents.Empty();
}

void ARailSection::CreateSplineComponents()
{
	for (int32 ModuleIndex = 0; ModuleIndex < CurrentSectionData.Modules.Num(); ++ModuleIndex)
	{
		FRailModule& Module = CurrentSectionData.Modules[ModuleIndex]; 
		
		for (int32 RailIndex = 0; RailIndex < Module.Points.Num(); ++RailIndex)
		{
			FRailPoint& Point = Module.Points[RailIndex];
			
			CreateSplinePerConnection(Point);
		}
	}
}

TObjectPtr<USplineMeshComponent> ARailSection::GetNewSplineMeshComponentFromPool()
{
	USplineMeshComponent* SplineMesh = nullptr;
	while (!IsValid(SplineMesh) && !SplineMeshComponentsPool.IsEmpty())
	{
		SplineMesh = SplineMeshComponentsPool.Pop();
	}
	if (!IsValid(SplineMesh))
	{
		SplineMesh = CreateNewSplineMeshComponent();
	}
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(SplineMesh, RP_SHOW_RS_ERRORS, nullptr)
	CurrentSplineMeshComponents.Add(SplineMesh);
	return SplineMesh;
}

TObjectPtr<USplineMeshComponent> ARailSection::CreateNewSplineMeshComponent()
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		RP_LOG_ERROR_COND("Cannot create new spline mesh on CDO.", RP_SHOW_RS_ERRORS);
		return nullptr;
	}
	
	RP_CHECK_WORLD(nullptr)
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(SplinesContainer, RP_SHOW_RS_ERRORS, nullptr)
	
	USplineMeshComponent* SplineMesh = NewObject<USplineMeshComponent>(this, USplineMeshComponent::StaticClass());
	
	RP_CHECK_PTR_UOBJECT_LOG_COND(SplineMesh, RP_SHOW_RS_ERRORS, nullptr)
	
	SplineMesh->SetMobility(EComponentMobility::Movable);
	SplineMesh->SetupAttachment(SplinesMeshContainer);
	SplineMesh->CreationMethod = EComponentCreationMethod::Instance;
	AddInstanceComponent(SplineMesh);
	SplineMesh->RegisterComponent();
	
	return SplineMesh;
}

void ARailSection::CreateSplineMeshAndAddToPool()
{
	USplineMeshComponent* SplineMesh = CreateNewSplineMeshComponent();
	ReturnSplineMeshToPool(SplineMesh);
}

void ARailSection::ReturnSplineMeshToPool(USplineMeshComponent* SplineMeshComponent)
{
	RP_CHECK_PTR_UOBJECT_LOG_COND(SplineMeshComponent, RP_SHOW_RS_ERRORS)
	
	SplineMeshComponent->SetRelativeLocation(PoolLocation);
	SplineMeshComponent->SetStaticMesh(nullptr);
	SplineMeshComponent->SetStartAndEnd(FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector);
	SplineMeshComponentsPool.Push(SplineMeshComponent);
	if (CurrentSplineMeshComponents.Contains(SplineMeshComponent))
	{
		CurrentSplineMeshComponents.Remove(SplineMeshComponent);
	}
}

void ARailSection::ClearCurrentSplineMeshComponents()
{
	int32 NumSplines = CurrentSplineMeshComponents.Num();
	for (int SplineMeshIndex = NumSplines - 1; SplineMeshIndex >= 0; --SplineMeshIndex)
	{
		if (IsValid(CurrentSplineMeshComponents[SplineMeshIndex]))
		{
			ReturnSplineMeshToPool(CurrentSplineMeshComponents[SplineMeshIndex]);
		}
	}
	CurrentSplineMeshComponents.Empty();
}

void ARailSection::CreateSplineMeshComponents()
{
	
}

void ARailSection::BuildMeshForSpline(USplineComponent* Spline)
{
	RP_CHECK_PTR_UOBJECT_LOG_COND(Spline, RP_SHOW_RS_ERRORS)
	RP_CHECK_PTR_UOBJECT_LOG_COND(RailMesh, RP_SHOW_RS_ERRORS)
	
	const float SplineLength = Spline->GetSplineLength();
	
	if (SplineLength <= KINDA_SMALL_NUMBER)
	{
		RP_LOG_ERROR_COND("Spline too small to build a mesh", RP_SHOW_RS_ERRORS)
		return;
	}
	
	const int NumberOfMesh = FMath::CeilToInt(SplineLength / MeshLength);
	
	const float SplineMeshLength = SplineLength / NumberOfMesh; 
	
	for (int MeshIndex = 0; MeshIndex < NumberOfMesh; ++MeshIndex)
	{
		float StartDistance = SplineMeshLength * MeshIndex;
		float EndDistance = FMath::Min(SplineMeshLength * (MeshIndex + 1), SplineLength);
		
		FVector StartPosition = Spline->GetLocationAtDistanceAlongSpline(StartDistance,
			ESplineCoordinateSpace::Local);
		FVector StartTangent = Spline->GetTangentAtDistanceAlongSpline(StartDistance,
			ESplineCoordinateSpace::Local);
		
		FVector EndPosition = Spline->GetLocationAtDistanceAlongSpline(EndDistance,
			ESplineCoordinateSpace::Local);
		FVector EndTangent = Spline->GetTangentAtDistanceAlongSpline(EndDistance,
			ESplineCoordinateSpace::Local);
		
		StartTangent = StartTangent.GetSafeNormal() * SplineMeshLength;
		EndTangent = EndTangent.GetSafeNormal() * SplineMeshLength;
		
		USplineMeshComponent* NewMesh = GetNewSplineMeshComponentFromPool();

		if (!NewMesh)
		{
			continue;
		}
		
		NewMesh->SetStaticMesh(RailMesh);
		
		// If the asset don't use the good forward axis
		NewMesh->SetForwardAxis(RailMeshAxis, false);

		NewMesh->SetStartAndEnd(
			StartPosition,
			StartTangent,
			EndPosition,
			EndTangent,
			false
		);

		NewMesh->UpdateMesh();
	}
}

void ARailSection::BuildSplineMeshes()
{
	RP_CHECK_PTR_UOBJECT_LOG_COND(RailMesh, RP_SHOW_RS_ERRORS)

    ClearCurrentSplineMeshComponents();
    
    // Create a mesh per segment
    for (USplineComponent* SplineComp : CurrentSplineComponents)
    {
        if (!IsValid(SplineComp))
        {
            continue;
        }

        BuildMeshForSpline(SplineComp);
    }
}

void ARailSection::SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline)
{
	RP_CHECK_PTR_UOBJECT_LOG_COND(Spline, RP_SHOW_RS_ERRORS)
	
	FVector StartToEnd = EndPos - StartPos;
	FVector SplineTangent = FVector::ForwardVector * StartToEnd.Length();
	
	if (Spline->GetNumberOfSplinePoints() <= 0)
	{
		Spline->AddSplineLocalPoint(StartPos);
	}
	else
	{
		Spline->SetLocationAtSplinePoint(0, StartPos, ESplineCoordinateSpace::Local);
	}
	Spline->SetTangentsAtSplinePoint(0, SplineTangent, SplineTangent, ESplineCoordinateSpace::Local);
	
	if (Spline->GetNumberOfSplinePoints() <= 1)
	{
		Spline->AddSplineLocalPoint(EndPos);
	}
	else
	{
		Spline->SetLocationAtSplinePoint(1, EndPos, ESplineCoordinateSpace::Local);
	}
	Spline->SetTangentsAtSplinePoint(1, SplineTangent, SplineTangent, ESplineCoordinateSpace::Local);
}

void ARailSection::CreateSplinePerConnection(FRailPoint& Point)
{
	TArray<ERailNodeConnection> Filter = {
		ERailNodeConnection::Straight,
		ERailNodeConnection::Right,
		ERailNodeConnection::Left
	};
	TArray<ERailNodeConnection> Directions = Point.GetConnectionsAsArray(Filter, true);
	for (ERailNodeConnection Connection : Directions)
	{
		if (!PointIndexChanges.Contains(Connection))
		{
			continue;
		}
		
		int32 NewPointIndex = Point.PointIndex + PointIndexChanges[Connection];
		int32 NextModuleIndex = Point.ModuleIndex + 1;
		
		USplineComponent* Spline = GetNewSplineComponentFromPool();
		
		FVector EndPos;
		
		if (CurrentSectionData.Modules.IsValidIndex(NextModuleIndex) && CurrentSectionData.Modules[NextModuleIndex].Points.IsValidIndex(NewPointIndex))
		{
			EndPos = CurrentSectionData.Modules[NextModuleIndex].Points[NewPointIndex].GetLocalPosition();
		}
		else
		{
			EndPos = GetPointLocationFromIndex(NextModuleIndex, NewPointIndex);
		}
		
		SetSplinePointValues(Point.GetLocalPosition(), EndPos, Spline);
		
		Point.Splines.Add(Connection, Spline);
	}
}

TArray<FName> ARailSection::GetSectionNames() const
{
	TArray<FName> SectionNames;
	
	RP_CHECK_PTR_LOG_COND(DataAsset, RP_SHOW_RS_ERRORS, SectionNames);
	
	DataAsset->Sections.GetKeys(SectionNames);
	
	return SectionNames;
}