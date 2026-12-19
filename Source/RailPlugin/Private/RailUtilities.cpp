// Fill out your copyright notice in the Description page of Project Settings.


#include "RailUtilities.h"
#include "RailMacro.h"

int32 URailUtilities::GetGreatestPowerOfTwo(const float Number)
{
	if (Number <= 0)
	{
		return 0;
	}
	const int32 Power = log2(Number);
	return pow(2, Power); 
}

template<typename TEnum>
TArray<TEnum> URailUtilities::FlagToEnum(uint32 Flag, EEnumConversionMode ConversionMode, const TArray<TEnum>& Filter)
{
	TArray<TEnum> Result;
	
	switch (ConversionMode)
	{
		case EEnumConversionMode::Normal:
			Result = FlagToEnumNoFilter<TEnum>(Flag);
			break;
		case EEnumConversionMode::WhiteList:
			Result = FlagToEnumFilter(Flag, Filter, true);
			break;
		case EEnumConversionMode::BlackList:
			Result = FlagToEnumFilter(Flag, Filter, false);
			break;
	default:
			RP_LOG_WARNING(TEXT("Conversion mode %s unknown, fallback to normal method."), *UEnum::GetValueAsString(ConversionMode))
			Result = FlagToEnumNoFilter<TEnum>(Flag);
			break;
	}

	return Result;
}

template<typename TEnum>
TArray<TEnum> URailUtilities::FlagToEnumNoFilter(uint32 Flag)
{
	TArray<TEnum> Result;
	int32 MaxIterations = 1000;
	
	for (int32 Iteration = 0; Iteration < MaxIterations; ++Iteration)
	{
		int32 GreatestPower = GetGreatestPowerOfTwo(Flag);
		if (Flag <= 0 || GreatestPower <= 0)
		{
			break;
		}
		Flag -= GreatestPower;
		Result.Add(static_cast<TEnum>(GreatestPower));
	}
	
	return Result;
}

template<typename TEnum>
TArray<TEnum> URailUtilities::FlagToEnumFilter(uint32 Flag, const TArray<TEnum>& Filter, bool bWhiteList)
{
	TArray<TEnum> Result = FlagToEnumNoFilter<TEnum>(Flag);
	
	int32 Length = Result.Num();
	for (int i = Length - 1; i > -1; --i)
	{
		if (bWhiteList ^ Filter.Contains(Result[i]))
		{
			Result.RemoveAt(i);
		}
	}
	
	return Result;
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