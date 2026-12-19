// Fill out your copyright notice in the Description page of Project Settings.


#include "RailUtilities.h"

int32 URailUtilities::GetGreatestPowerOfTwo(const float Number)
{
	if (Number <= 0)
	{
		return 0;
	}
	const int32 Power = log2(Number);
	return pow(2, Power); 
}

FRailPoint URailUtilities::GetRailPointFromId(int32 PointId)
{
	FRailPoint RailPoint = {};
	
	if (FRailPoint::RailPoints.Contains(PointId))
	{
		RailPoint = FRailPoint::RailPoints[PointId];
	}
	
	return RailPoint;
}

void URailUtilities::SetRailPointId(FRailPoint RailPoint)
{
	if (FRailPoint::RailPoints.Contains(RailPoint.MyPointId))
	{
		FRailPoint::RailPoints[RailPoint.MyPointId] = RailPoint;
	}
	else
	{
		FRailPoint::RailPoints.Add(RailPoint.MyPointId, RailPoint);
	}
}

void URailUtilities::UnregisterPointId(int32 PointId)
{
	if (FRailPoint::RailPoints.Contains(PointId))
	{
		FRailPoint::RailPoints.Remove(PointId);
	}
}

bool URailUtilities::DoesConnectionsInclude(const FRailPoint& Point, const ERailNodeConnection& Connection)
{
	return Point.DoesConnectionsInclude(Connection);
}

TArray<ERailNodeConnection> URailUtilities::GetConnectionsAsArray(const FRailPoint& Point, const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList)
{
	return Point.GetConnectionsAsArray(Filter, bFilterAsWhiteList);
}

FVector URailUtilities::GetLocalPosition(const FRailPoint& Point)
{
	return Point.GetLocalPosition();
}

void URailUtilities::RegisterPoint(FRailPoint& Point)
{
	Point.RegisterPoint();
}

void URailUtilities::ResetSectionData(FRailSectionInfo& Section)
{
	Section.Reset();
}