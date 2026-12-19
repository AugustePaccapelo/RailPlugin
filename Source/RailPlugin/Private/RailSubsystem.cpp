// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSubsystem.h"

#include "RailSection.h"

void URailSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	
	FRailPoint::IdCounter = 0;
	FRailPoint::RailPoints.Empty();
}
