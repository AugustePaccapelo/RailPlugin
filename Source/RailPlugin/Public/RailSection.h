// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SplineMeshComponent.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

#define RP_SHOW_RS_ERRORS true

class USplineMeshComponent;
class USplineComponent;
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
	
	UPROPERTY()
	FVector BasePointPos = FVector::ZeroVector;
	UPROPERTY()
	FVector PosOffset = FVector::ZeroVector;
	UPROPERTY()
	int32 ModuleIndex = -1;
	UPROPERTY()
	int32 PointIndex = -1;
	
	static TMap<int32, FRailPoint> RailPoints;
	
	UPROPERTY()
	TMap<ERailNodeConnection, USplineComponent*> Splines;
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
	FVector GetLocalPosition() const;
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
	TArray<int32> IndexOfStartRails;
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<int32> IndexOfEndRails;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FRailModule> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TArray<FSectionObject> Objects;
	
	void Reset();
};

UCLASS()
class RAILPLUGIN_API ARailSection : public AActor
{
	GENERATED_BODY()
	
protected:
	UPROPERTY()
	FRailSectionInfo CurrentSectionData;
	
	TMap<ERailNodeConnection, int32> PointIndexChanges = {
		{ERailNodeConnection::FrontStraight, 0},
		{ERailNodeConnection::FrontRight, 1},
		{ERailNodeConnection::FrontLeft, -1},
		{ERailNodeConnection::BackStraight, 0},
		{ERailNodeConnection::BackRight, 1},
		{ERailNodeConnection::BackLeft, -1}
	};
	
	UPROPERTY()
	TObjectPtr<USceneComponent> ModulesContainer;
	UPROPERTY()
	TObjectPtr<USceneComponent> SplinesContainer;
	UPROPERTY()
	TObjectPtr<USceneComponent> SplinesMeshContainer;
	
	UPROPERTY(EditAnywhere)
	TArray<int32> NumPoints;
	
	UPROPERTY(EditAnywhere)
	float SectionLength = 10000.0f;
	UPROPERTY(EditAnywhere)
	float MaxSectionWidth = 10000.0f;
	UPROPERTY(EditAnywhere)
	float BaseRailSpacing = 150.0f;
	UPROPERTY(EditAnywhere)
	float AdditionalSpacingRatio = 0.5f;
	UPROPERTY(EditAnywhere)
	float RailStartPivot = 0.5f;
	
	UPROPERTY(EditAnywhere)
	FVector PoolLocation = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMesh> RailMesh;
	UPROPERTY(EditAnywhere)
	float MeshLength = 100.0f;
	UPROPERTY(EditAnywhere)
	TEnumAsByte<ESplineMeshAxis::Type> RailMeshAxis;
	
	UPROPERTY()
	TArray<TObjectPtr<USplineComponent>> SplineComponentsPool;
	UPROPERTY()
	TArray<TObjectPtr<USplineComponent>> CurrentSplineComponents;
	
	UPROPERTY()
	TArray<TObjectPtr<USplineMeshComponent>> SplineMeshComponentsPool;
	UPROPERTY()
	TArray<TObjectPtr<USplineMeshComponent>> CurrentSplineMeshComponents;
	
public:	
	ARailSection();
	
	float GetSectionLength() const;
	
	virtual FVector GetPointLocationFromIndex(int32 ModuleIndex, int32 PointIndex) const;
	
protected:
	virtual void CreateDefaultComponents();
	
	virtual TObjectPtr<USplineComponent> GetNewSplineComponentFromPool();
	virtual TObjectPtr<USplineComponent> CreateNewSplineComponent();
	virtual void CreateSplineAndAddToPool();
	virtual void ReturnSplineToPool(USplineComponent* SplineComponent);
	virtual void ClearCurrentSplineComponents();
	virtual void CreateSplineComponents();
	
	virtual TObjectPtr<USplineMeshComponent> GetNewSplineMeshComponentFromPool();
	virtual TObjectPtr<USplineMeshComponent> CreateNewSplineMeshComponent();
	virtual void CreateSplineMeshAndAddToPool();
	virtual void ReturnSplineMeshToPool(USplineMeshComponent* SplineMeshComponent);
	virtual void ClearCurrentSplineMeshComponents();
	virtual void CreateSplineMeshComponents();
	
	virtual void BuildMeshForSpline(USplineComponent* Spline);
	virtual void BuildSplineMeshes();
	
	virtual void SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline);
	virtual void CreateSplinePerConnection(FRailPoint& Point);
};