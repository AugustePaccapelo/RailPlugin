// Fill out your copyright notice in the Description page of Project Settings.


#include "RailSection.h"
#include "RailUtilities.h"

bool FRailPoint::DoesConnectionsInclude(const ERailNodeConnection& Connection) const
{
	return (Connections & static_cast<int32>(Connection)) != 0;
}

TArray<ERailNodeConnection> FRailPoint::GetConnectionsAsArray(const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList) const
{
	return URailUtilities::FlagToEnumFilter(Connections, Filter, bFilterAsWhiteList);
}

ARailSection::ARailSection()
{
	PrimaryActorTick.bCanEverTick = true;
}