// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

class ARailSection;

UENUM(BlueprintType, Category="Rails", meta=(Bitflags, UseEnumValuesAsMaskValuesInEditor="true"))
enum class ERailNodeConnection : uint8
{
	None = 0 UMETA(Hidden),
	FrontLeft = 1 << 0,
	FrontStraight = 1 << 1,
	FrontRight = 1 << 2,
	BackLeft = 1 << 3,
	BackStraight = 1 << 4,
	BackRight = 1 << 5,
};
ENUM_CLASS_FLAGS(ERailNodeConnection)

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FRailPoint
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails", meta=(Bitmask, BitmaskEnum="/Script/RailPlugin.ERailNodeConnection"))
	int32 Connections = static_cast<int32>(ERailNodeConnection::FrontStraight);
	
	static TMap<int32, FRailPoint> RailPoints;
	
	UPROPERTY(BlueprintReadWrite)
	TMap<ERailNodeConnection, int32> PointsId;
	UPROPERTY(BlueprintReadWrite)
	int32 NextPointId = -1;
	UPROPERTY(BlueprintReadWrite)
	int32 LeftPointId = -1;
	UPROPERTY(BlueprintReadWrite)
	int32 RightPointId = -1;
	UPROPERTY(BlueprintReadWrite)
	int32 BeforePointId = -1;
	
	UPROPERTY(BlueprintReadWrite)
	TObjectPtr<ARailSection> SectionOwner;
	
	bool DoesConnectionsInclude(const ERailNodeConnection& Connection) const;
	TArray<ERailNodeConnection> GetConnectionsAsArray(const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList) const;
};

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FRailModule
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRailPoint> Points;
};

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FSectionObject
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TSubclassOf<AActor> ActorClassToSpawn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FTransform Transform;
};

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FRailSectionInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float RandomWeight = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumModules = 10;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 NumRails = 4;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IndexOfStartRails;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IndexOfEndRails;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRailModule> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FSectionObject> Objects;
};

UCLASS()
class RAILPLUGIN_API ARailSection : public AActor
{
	GENERATED_BODY()
	
public:	
	ARailSection();
};
