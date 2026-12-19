// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSectionActor.h"

#include "RailSectionDataAsset.h"

void ARailSectionActor::OnConstruction(const FTransform& Transform)
{
	FetchSectionFromData(false);
}

void ARailSectionActor::FetchSectionFromData(bool bRegisterPoints)
{
	if (DataAsset && DataAsset->Sections.Contains(SectionName))
	{
		GiveData(DataAsset->Sections[SectionName], bRegisterPoints);
	}
}

void ARailSectionActor::GiveData(const FRailSectionInfo& NewData, bool bRegisterPoints)
{
	CurrentSectionData.Reset();
	CurrentSectionData = NewData;
	UpdateData(bRegisterPoints);
}

void ARailSectionActor::UpdateData(bool bRegisterPoints)
{
	ClearCurrentSplineComponents();
	CreateSplineComponents();
	BuildSplineMeshes();
	if (bRegisterPoints)
	{
		RegisterPoints();
		BuildPointsIds();
	}
}