// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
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
	
	/*
	*int highestPowerof2(int n)
{
   int p = (int)log2(n);
   return (int)pow(2, p); 
}
0 <= pivot <= 1
S = (width - (numRail-1)*spacing)*pivot
	 */
};