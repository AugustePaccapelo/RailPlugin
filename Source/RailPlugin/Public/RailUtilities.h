// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RailMacro.h"
#include "RailUtilities.generated.h"

UENUM(BlueprintType)
enum class EEnumConversionMode : uint8 
{
	Normal,
	WhiteList,
	BlackList
};

/**
 * 
 */
UCLASS()
class RAILPLUGIN_API URailUtilities : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
	
public:
	UFUNCTION(BlueprintPure, Category="RailUtilities|Math")
	static int32 GetGreatestPowerOfTwo(const float Number);
	
	template<typename TEnum>
	static TArray<TEnum> FlagToEnum(uint32 Flag, EEnumConversionMode ConversionMode = EEnumConversionMode::Normal, const TArray<TEnum>& Filter = {})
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
	static TArray<TEnum> FlagToEnumNoFilter(uint32 Flag)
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
	static TArray<TEnum> FlagToEnumFilter(uint32 Flag, const TArray<TEnum>& Filter, bool bWhiteList = true)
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
	
	UFUNCTION(BlueprintPure, Category="RailUtilities|Points")
	static FRailPoint GetRailPointFromId(int32 PointId);
	UFUNCTION(BlueprintCallable, Category="RailUtilities|Points")
	static void SetRailPointId(FRailPoint RailPoint);
	UFUNCTION(BlueprintCallable, Category="RailUtilities|Points")
	static void UnregisterPointId(int32 PointId);
	
	UFUNCTION(BlueprintCallable, Category="RailUtilities|RailPoint")
	static bool DoesConnectionsInclude(const FRailPoint& Point, const ERailNodeConnection& Connection);
	
	UFUNCTION(BlueprintCallable, Category="RailUtilities|RailPoint")
	static TArray<ERailNodeConnection> GetConnectionsAsArray(const FRailPoint& Point, const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList);
	
	UFUNCTION(BlueprintCallable, Category="RailUtilities|RailPoint")
	static FVector GetLocalPosition(const FRailPoint& Point);
	
	UFUNCTION(BlueprintCallable, Category="RailUtilities|RailPoint")
	static void RegisterPoint(FRailPoint& Point);
	
	UFUNCTION(BlueprintCallable, Category="RailUtilities|RailSection")
	static void ResetSectionData(FRailSectionInfo& Section);
};