// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/SplineMeshComponent.h"
#include "GameFramework/Actor.h"
#include "RailSection.generated.h"

#define RP_SHOW_RS_ERRORS true

class URailSectionDataAsset;
class USplineMeshComponent;
class USplineComponent;
class ARailSection;

UENUM(BlueprintType, Category="Rails", meta=(Bitflags, UseEnumValuesAsMaskValuesInEditor="true"))
enum class ERailNodeConnection : uint8
{
	None = 0 UMETA(Hidden),
	Left = 1 << 0,
	Straight = 1 << 1,
	Right = 1 << 2
};
ENUM_CLASS_FLAGS(ERailNodeConnection)

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FRailPoint
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails", meta=(Bitmask, BitmaskEnum="/Script/RailPlugin.ERailNodeConnection"))
	int32 Connections = static_cast<int32>(ERailNodeConnection::Straight);
	
	UPROPERTY()
	FVector BasePointPos = FVector::ZeroVector;
	UPROPERTY()
	FVector PosOffset = FVector::ZeroVector;
	UPROPERTY()
	int32 ModuleIndex = -1;
	UPROPERTY()
	int32 PointIndex = -1;
	
	static TMap<int32, FRailPoint> RailPoints;
	static int32 IdCounter;
	
	UPROPERTY(Transient)
	TMap<ERailNodeConnection, USplineComponent*> Splines;
	UPROPERTY(BlueprintReadWrite, Transient)
	TMap<ERailNodeConnection, int32> ConnectedPointsId;
	UPROPERTY(BlueprintReadWrite, Transient)
	int32 MyPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient)
	int32 NextPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient)
	int32 LeftPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient)
	int32 RightPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient)
	int32 BeforePointId = -1;
	
	UPROPERTY(BlueprintReadWrite, Transient)
	TObjectPtr<ARailSection> SectionOwner;
	
	bool DoesConnectionsInclude(const ERailNodeConnection& Connection) const;
	TArray<ERailNodeConnection> GetConnectionsAsArray(const TArray<ERailNodeConnection>& Filter, bool bFilterAsWhiteList) const;
	FVector GetLocalPosition() const;
	void RegisterPoint();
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
		{ERailNodeConnection::Straight, 0},
		{ERailNodeConnection::Right, 1},
		{ERailNodeConnection::Left, -1},
	};
	
	UPROPERTY()
	TObjectPtr<ARailSection> NextSection;
	UPROPERTY()
	TObjectPtr<ARailSection> PreviousSection;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<URailSectionDataAsset> DataAsset;
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FName SectionName;
	UPROPERTY(EditAnywhere, meta=(GetOptions="GetSectionNames"))
	FName ExistingNames;
	
	UFUNCTION()
	TArray<FName> GetSectionNames() const;
	
	UPROPERTY()
	TObjectPtr<USceneComponent> ModulesContainer;
	UPROPERTY()
	TObjectPtr<USceneComponent> SplinesContainer;
	UPROPERTY()
	TObjectPtr<USceneComponent> SplinesMeshContainer;
	UPROPERTY()
	TObjectPtr<USceneComponent> ObjectsContainer;
	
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
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
	
	float GetSectionLength() const;
	
	virtual FVector GetPointLocationFromIndex(int32 ModuleIndex, int32 PointIndex) const;
	
protected:
	virtual void CreateDefaultComponents();
	
	virtual TObjectPtr<USplineComponent> GetNewSplineComponentFromPool();
	virtual TObjectPtr<USplineComponent> CreateNewSplineComponent();
	virtual void CreateSplineAndAddToPool();
	virtual void ReturnSplineToPool(USplineComponent* SplineComponent);
	virtual void ClearCurrentSplineComponents();
	
	virtual TObjectPtr<USplineMeshComponent> GetNewSplineMeshComponentFromPool();
	virtual TObjectPtr<USplineMeshComponent> CreateNewSplineMeshComponent();
	virtual void CreateSplineMeshAndAddToPool();
	virtual void ReturnSplineMeshToPool(USplineMeshComponent* SplineMeshComponent);
	virtual void ClearCurrentSplineMeshComponents();
	
	virtual void CreateSplineComponents();
	virtual void CreateSplineForModule(int32 ModuleIndex);
	
	virtual void BuildMeshForSpline(USplineComponent* Spline);
	virtual void BuildSplineMeshes();
	
	virtual void SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline);
	virtual void CreateSplinePerConnection(FRailPoint& Point);
	
	virtual void RegisterPoints();
	virtual void BuildPointsIds();
	virtual void BuildModulePointsId(int32 ModuleIndex);
	virtual void GetSurroundingIds(FRailPoint& Point);
	virtual void GetConnectionsIds(FRailPoint& Point);
	
public:
	virtual void GiveNextSection(ARailSection* Section);
	virtual void GivePreviousSection(ARailSection* Section);
	virtual void ConnectToNextSection(ARailSection* Section);
};