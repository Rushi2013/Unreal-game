#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CityGenerator.generated.h"

class UProceduralMeshComponent;

/**
 * Spawns the entire driving environment procedurally at BeginPlay:
 * ground, a road grid with markings, sidewalks, buildings, trees,
 * streetlights, sky atmosphere and lighting. Uses engine-shipped
 * vertex-color materials so no project content is required.
 */
UCLASS()
class CARDEMO_API ACityGenerator : public AActor
{
	GENERATED_BODY()

public:
	ACityGenerator();

	virtual void BeginPlay() override;

	/** Where the car starts (on the main road, facing +X). */
	static FTransform GetCarStartTransform();

private:
	void GenerateGroundAndRoads();
	void GenerateBuildings();
	void GenerateTreesAndLamps();
	void GenerateSkyAndLighting();
	void AddCollider(const FVector& Center, const FVector& Extents);

	UPROPERTY()
	UProceduralMeshComponent* GroundMesh;

	UPROPERTY()
	UProceduralMeshComponent* DetailMesh;

	UPROPERTY()
	UProceduralMeshComponent* BuildingMesh;
};
