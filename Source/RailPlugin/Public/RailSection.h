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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails|Parameters", meta=(Bitmask, BitmaskEnum="/Script/RailPlugin.ERailNodeConnection"))
	int32 Connections = static_cast<int32>(ERailNodeConnection::Straight);
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails|Parameters")
	FVector BasePointPos = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails|Parameters")
	FVector PosOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails|Parameters")
	int32 ModuleIndex = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails|Parameters")
	int32 PointIndex = -1;
	
	static TMap<int32, FRailPoint> RailPoints;
	static int32 IdCounter;
	
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	TMap<ERailNodeConnection, USplineComponent*> Splines;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	TMap<ERailNodeConnection, int32> ConnectedPointsId;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	int32 MyPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	int32 NextPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	int32 LeftPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	int32 RightPointId = -1;
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Connections")
	int32 BeforePointId = -1;
	
	UPROPERTY(BlueprintReadWrite, Transient, Category="Rails|Parameters")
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
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<FRailPoint> Points;
};

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FSectionObject
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TSubclassOf<AActor> ActorClassToSpawn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	FTransform Transform;
};

USTRUCT(BlueprintType)
struct RAILPLUGIN_API FRailSectionInfo
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	float RandomWeight = 1.0f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<int32> IndexOfStartRails;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<int32> IndexOfEndRails;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<FRailModule> Modules;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Rails")
	TArray<FSectionObject> Objects;
	
	void Reset();
};

UCLASS()
class RAILPLUGIN_API ARailSection : public AActor
{
	GENERATED_BODY()
	
protected:
	UPROPERTY(BlueprintReadWrite, Category="RailSection|Data")
	FRailSectionInfo CurrentSectionData;
	
	UPROPERTY(BlueprintReadOnly, Category="RailSection|Data")
	TMap<ERailNodeConnection, int32> PointIndexChanges = {
		{ERailNodeConnection::Straight, 0},
		{ERailNodeConnection::Right, 1},
		{ERailNodeConnection::Left, -1},
	};
	
	UPROPERTY(BlueprintReadWrite, Category="RailSection")
	TObjectPtr<ARailSection> NextSection;
	UPROPERTY(BlueprintReadWrite, Category="RailSection")
	TObjectPtr<ARailSection> PreviousSection;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Data")
	TObjectPtr<URailSectionDataAsset> DataAsset;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Data")
	FName SectionName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(GetOptions="GetSectionNames"), Category="RailSection|Data")
	FName ExistingNames;
	
	UFUNCTION(BlueprintPure, Category="RailSection")
	TArray<FName> GetSectionNames() const;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Objects")
	TObjectPtr<USceneComponent> ModulesContainer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Objects")
	TObjectPtr<USceneComponent> SplinesContainer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Objects")
	TObjectPtr<USceneComponent> SplinesMeshContainer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Objects")
	TObjectPtr<USceneComponent> ObjectsContainer;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	TArray<int32> NumPoints;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	float SectionLength = 10000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	float MaxSectionWidth = 10000.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	float BaseRailSpacing = 150.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	float AdditionalSpacingRatio = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Points")
	float RailStartPivot = 0.5f;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Pool")
	FVector PoolLocation = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Data")
	TObjectPtr<UStaticMesh> RailMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Data")
	float MeshLength = 100.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="RailSection|Data")
	TEnumAsByte<ESplineMeshAxis::Type> RailMeshAxis;
	
	UPROPERTY(BlueprintReadWrite, Category="RailSection|Pool")
	TArray<TObjectPtr<USplineComponent>> SplineComponentsPool;
	UPROPERTY(BlueprintReadWrite, Category="RailSection|Pool")
	TArray<TObjectPtr<USplineComponent>> CurrentSplineComponents;
	
	UPROPERTY(BlueprintReadWrite, Category="RailSection|Pool")
	TArray<TObjectPtr<USplineMeshComponent>> SplineMeshComponentsPool;
	UPROPERTY(BlueprintReadWrite, Category="RailSection|Pool")
	TArray<TObjectPtr<USplineMeshComponent>> CurrentSplineMeshComponents;
	
public:	
	ARailSection();
	
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif WITH_EDITOR
	
protected:
	virtual void CreateDefaultComponents();
	
	// ----- POOLING ----- \\
	
	// ----- Splines 
	
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|Spline")
	virtual USplineComponent* GetNewSplineComponentFromPool();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|Spline")
	virtual USplineComponent* CreateNewSplineComponent();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|Spline")
	virtual void CreateSplineAndAddToPool();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|Spline")
	virtual void ReturnSplineToPool(USplineComponent* SplineComponent);
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|Spline")
	virtual void ClearCurrentSplineComponents();
	
	// ----- SplineMeshs
	
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|SplineMesh")
	virtual USplineMeshComponent* GetNewSplineMeshComponentFromPool();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|SplineMesh")
	virtual USplineMeshComponent* CreateNewSplineMeshComponent();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|SplineMesh")
	virtual void CreateSplineMeshAndAddToPool();
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|SplineMesh")
	virtual void ReturnSplineMeshToPool(USplineMeshComponent* SplineMeshComponent);
	UFUNCTION(BlueprintCallable, Category="RailSection|Pool|SplineMesh")
	virtual void ClearCurrentSplineMeshComponents();
	
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void CreateSplineComponents();
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void CreateSplineForModule(int32 ModuleIndex);
	
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void BuildMeshForSpline(USplineComponent* Spline);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void BuildSplineMeshes();
	
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void SetSplinePointValues(FVector StartPos, FVector EndPos, USplineComponent* Spline);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void CreateSplinePerConnection(FRailPoint& Point);
	
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void RegisterPoints();
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void BuildPointsIds();
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void BuildModulePointsId(int32 ModuleIndex);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void GetSurroundingIds(FRailPoint& Point);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void GetConnectionsIds(FRailPoint& Point);
	
public:
	UFUNCTION(BlueprintPure, Category="RailSection|Misc")
	float GetSectionLength() const;
	
	UFUNCTION(BlueprintPure, Category="RailSection|Misc")
	virtual FVector GetPointLocationFromIndex(int32 ModuleIndex, int32 PointIndex) const;
	
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void GiveNextSection(ARailSection* Section);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void GivePreviousSection(ARailSection* Section);
	UFUNCTION(BlueprintCallable, Category="RailSection")
	virtual void ConnectToNextSection(ARailSection* Section);
};