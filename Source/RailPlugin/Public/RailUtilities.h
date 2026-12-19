// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RailSection.h"
#include "Kismet/BlueprintFunctionLibrary.h"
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
	static TArray<TEnum> FlagToEnum(uint32 Flag, EEnumConversionMode ConversionMode = EEnumConversionMode::Normal, const TArray<TEnum>& Filter = {});
	template<typename TEnum>
	static TArray<TEnum> FlagToEnumNoFilter(uint32 Flag);
	template<typename TEnum>
	static TArray<TEnum> FlagToEnumFilter(uint32 Flag, const TArray<TEnum>& Filter, bool bWhiteList = true);
	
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