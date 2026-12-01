#include "CityGenerator.h"

#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyAtmosphere.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProcMeshBuilder.h"
#include "ProceduralMeshComponent.h"

namespace
{
	// World palette (flat colors).
	const FLinearColor GrassColor(0.20f, 0.33f, 0.15f);
	const FLinearColor RoadColor(0.12f, 0.12f, 0.14f);
	const FLinearColor SidewalkColor(0.52f, 0.52f, 0.54f);
	const FLinearColor MarkWhite(0.93f, 0.93f, 0.88f);
	const FLinearColor MarkYellow(0.95f, 0.76f, 0.16f);
	const FLinearColor TrunkColor(0.34f, 0.21f, 0.11f);
	const FLinearColor LeafColor(0.16f, 0.40f, 0.16f);
	const FLinearColor LeafColor2(0.22f, 0.48f, 0.20f);
	const FLinearColor PoleColor(0.24f, 0.24f, 0.27f);
	const FLinearColor LampColor(1.0f, 0.86f, 0.50f);

	const FLinearColor BuildingPalette[] =
	{
		FLinearColor(0.75f, 0.55f, 0.42f),
		FLinearColor(0.62f, 0.62f, 0.66f),
		FLinearColor(0.80f, 0.72f, 0.58f),
		FLinearColor(0.50f, 0.56f, 0.66f),
		FLinearColor(0.70f, 0.42f, 0.38f),
		FLinearColor(0.58f, 0.64f, 0.52f),
	};

	// Road grid: centerlines at these coordinates, roads run the full world.
	const float RoadCenterlines[] = { -24000.f, 0.f, 24000.f };
	const float RoadHalfWidth = 700.f;
	const float WorldExtent = 38000.f;
}

ACityGenerator::ACityGenerator()
{
	PrimaryActorTick.bCanEverTick = false;

	GroundMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("GroundMesh"));
	SetRootComponent(GroundMesh);
	GroundMesh->bUseAsyncCooking = true;

	DetailMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("DetailMesh"));
	DetailMesh->SetupAttachment(GroundMesh);
	DetailMesh->bUseAsyncCooking = true;

	BuildingMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("BuildingMesh"));
	BuildingMesh->SetupAttachment(GroundMesh);
	BuildingMesh->bUseAsyncCooking = true;
}

FTransform ACityGenerator::GetCarStartTransform()
{
	// On the Z=0 road near the western edge, facing +X.
	return FTransform(FRotator(0.0, 0.0, 0.0), FVector(-30000.f, 0.f, 60.f));
}

void ACityGenerator::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* Material = GetVertexColorMaterial();
	GroundMesh->SetMaterial(0, Material);
	DetailMesh->SetMaterial(0, Material);
	BuildingMesh->SetMaterial(0, Material);

	GenerateGroundAndRoads();
	GenerateBuildings();
	GenerateTreesAndLamps();
	GenerateSkyAndLighting();
}

void ACityGenerator::GenerateGroundAndRoads()
{
	FProcMeshData Ground;
	FProcMeshData Details;

	// Grass ground.
	Ground.AddBox(FVector(0.f, 0.f, -30.f), FVector(WorldExtent, WorldExtent, 30.f), 0.f, GrassColor);

	for (float Line : RoadCenterlines)
	{
		// Roads along X (constant Z=Line) and along Z (constant X=Line).
		Ground.AddBox(FVector(0.f, Line, 1.f), FVector(WorldExtent, RoadHalfWidth, 2.f), 0.f, RoadColor);
		Ground.AddBox(FVector(Line, 0.f, 1.f), FVector(RoadHalfWidth, WorldExtent, 2.f), 0.f, RoadColor);

		// Sidewalks on both sides of every road.
		for (float Side : { -1.f, 1.f })
		{
			const float ZSide = Line + Side * (RoadHalfWidth + 175.f);
			Ground.AddBox(FVector(0.f, ZSide, 8.f), FVector(WorldExtent, 175.f, 10.f), 0.f, SidewalkColor);
			const float XSide = Line + Side * (RoadHalfWidth + 175.f);
			Ground.AddBox(FVector(XSide, 0.f, 8.f), FVector(175.f, WorldExtent, 10.f), 0.f, SidewalkColor);
		}

		// Edge lines (yellow).
		for (float Side : { -1.f, 1.f })
		{
			Details.AddBox(FVector(0.f, Line + Side * (RoadHalfWidth - 90.f), 3.2f), FVector(WorldExtent, 22.f, 1.5f), 0.f, MarkYellow);
			Details.AddBox(FVector(Line + Side * (RoadHalfWidth - 90.f), 0.f, 3.2f), FVector(22.f, WorldExtent, 1.5f), 0.f, MarkYellow);
		}

		// Dashed center lines (white).
		for (float Pos = -WorldExtent + 1000.f; Pos < WorldExtent - 1000.f; Pos += 1200.f)
		{
			Details.AddBox(FVector(Pos, Line, 3.2f), FVector(340.f, 20.f, 1.5f), 0.f, MarkWhite);
			Details.AddBox(FVector(Line, Pos, 3.2f), FVector(20.f, 340.f, 1.5f), 0.f, MarkWhite);
		}
	}

	// Stop lines before the central intersection (white).
	for (float Side : { -1.f, 1.f })
	{
		Details.AddBox(FVector(Side * 1300.f, -1100.f, 3.2f), FVector(22.f, RoadHalfWidth * 0.9f, 1.5f), 0.f, MarkWhite);
		Details.AddBox(FVector(-1100.f, Side * 1300.f, 3.2f), FVector(RoadHalfWidth * 0.9f, 22.f, 1.5f), 0.f, MarkWhite);
	}

	GroundMesh->CreateMeshSection_LinearColor(0, Ground.Vertices, Ground.Triangles, Ground.Normals, Ground.UVs, Ground.Colors, TArray<FProcMeshTangent>(), false);
	DetailMesh->CreateMeshSection_LinearColor(0, Details.Vertices, Details.Triangles, Details.Normals, Details.UVs, Details.Colors, TArray<FProcMeshTangent>(), false);

	// Invisible collision: the whole driveable surface is one big block.
	AddCollider(FVector(0.f, 0.f, -60.f), FVector(WorldExtent, WorldExtent, 60.f));
}

void ACityGenerator::GenerateBuildings()
{
	FProcMeshData Buildings;
	int32 PaletteIndex = 0;

	// Four-by-four blocks between/outside the road grid.
	const float BlockCenters[] = { -36000.f, -12000.f, 12000.f, 36000.f };
	for (float BX : BlockCenters)
	{
		for (float BZ : BlockCenters)
		{
			// Skip the far corners to keep the mesh light.
			if (FMath::Abs(BX) > 30000.f && FMath::Abs(BZ) > 30000.f)
			{
				continue;
			}

			for (int32 i = 0; i < 4; ++i)
			{
				const float Ox = (i % 2 == 0 ? -3600.f : 3600.f) + FMath::FRandRange(-600.f, 600.f);
				const float Oz = (i < 2 ? -3600.f : 3600.f) + FMath::FRandRange(-600.f, 600.f);
				const float HalfX = FMath::FRandRange(1100.f, 1900.f);
				const float HalfY = FMath::FRandRange(1100.f, 1900.f);
				const float Height = FMath::FRandRange(1300.f, 5200.f);
				const FLinearColor Color = BuildingPalette[PaletteIndex++ % UE_ARRAY_COUNT(BuildingPalette)];

				const FVector Center(BX + Ox, BZ + Oz, Height);
				Buildings.AddBox(Center, FVector(HalfX, HalfY, Height), 0.f, Color);

				// Roof slab in a darker shade.
				Buildings.AddBox(FVector(Center.X, Center.Y, Height * 2.f + 40.f), FVector(HalfX * 1.05f, HalfY * 1.05f, 40.f), 0.f, Color * 0.6f);

				// Window bands (darker horizontal stripes) for visual detail.
				for (float Z = 500.f; Z < Height * 2.f - 300.f; Z += 700.f)
				{
					Buildings.AddBox(FVector(Center.X, Center.Y, Z), FVector(HalfX * 1.01f, HalfY * 1.01f, 120.f), 0.f, Color * 0.45f);
				}

				AddCollider(FVector(Center.X, Center.Y, Height), FVector(HalfX, HalfY, Height));
			}
		}
	}

	BuildingMesh->CreateMeshSection_LinearColor(0, Buildings.Vertices, Buildings.Triangles, Buildings.Normals, Buildings.UVs, Buildings.Colors, TArray<FProcMeshTangent>(), false);
}

void ACityGenerator::GenerateTreesAndLamps()
{
	FProcMeshData Details;

	for (float Line : RoadCenterlines)
	{
		// Trees along each road.
		for (float Pos = -34000.f; Pos < 34000.f; Pos += 6000.f)
		{
			for (float Side : { -1.f, 1.f })
			{
				// Trees beside X-roads (keep the central crossing clear).
				const float TX = Pos + FMath::FRandRange(-400.f, 400.f);
				const float TZ = Line + Side * (RoadHalfWidth + 420.f);
				if (FMath::Abs(TX) > 2500.f)
				{
					Details.AddCylinder(FVector(TX, TZ, 20.f), 70.f, 55.f, 620.f, 6, TrunkColor);
					Details.AddCylinder(FVector(TX, TZ, 560.f), 420.f, 60.f, 900.f, 7, (int(Pos) % 2 == 0) ? LeafColor : LeafColor2);
					AddCollider(FVector(TX, TZ, 320.f), FVector(90.f, 90.f, 320.f));
				}

				// Trees beside Z-roads.
				const float UX = Line + Side * (RoadHalfWidth + 420.f);
				const float UY = Pos + FMath::FRandRange(-400.f, 400.f);
				if (FMath::Abs(UY) > 2500.f)
				{
					Details.AddCylinder(FVector(UX, UY, 20.f), 70.f, 55.f, 620.f, 6, TrunkColor);
					Details.AddCylinder(FVector(UX, UY, 560.f), 420.f, 60.f, 900.f, 7, (int(Pos) % 2 == 0) ? LeafColor : LeafColor2);
					AddCollider(FVector(UX, UY, 320.f), FVector(90.f, 90.f, 320.f));
				}
			}
		}

		// Streetlights along the two central roads only (keeps draw cost low).
		if (FMath::IsNearlyZero(Line))
		{
			for (float Pos = -30000.f; Pos < 30000.f; Pos += 8000.f)
			{
				for (float Side : { -1.f, 1.f })
				{
					const float SX = Pos + 1500.f;
					const float SY = Line + Side * (RoadHalfWidth + 260.f);
					Details.AddCylinder(FVector(SX, SY, 10.f), 55.f, 40.f, 1150.f, 7, PoleColor);
					Details.AddBox(FVector(SX, SY - Side * 330.f, 1130.f), FVector(60.f, 340.f, 45.f), 0.f, PoleColor);
					Details.AddBox(FVector(SX, SY - Side * 620.f, 1085.f), FVector(150.f, 170.f, 55.f), 0.f, LampColor);
					AddCollider(FVector(SX, SY, 575.f), FVector(60.f, 60.f, 575.f));
				}
			}
		}
	}

	DetailMesh->CreateMeshSection_LinearColor(1, Details.Vertices, Details.Triangles, Details.Normals, Details.UVs, Details.Colors, TArray<FProcMeshTangent>(), false);
}

void ACityGenerator::GenerateSkyAndLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Sun.
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>())
	{
		Sun->SetActorRotation(FRotator(-38.0, 42.0, 0.0));
		if (USceneComponent* Root = Sun->GetRootComponent())
		{
			Root->SetMobility(EComponentMobility::Movable);
		}
		if (UDirectionalLightComponent* SunLight = Sun->GetDirectionalLightComponent())
		{
			SunLight->SetIntensity(6.0f);
		}
	}

	// Sky atmosphere (renders the blue sky dome on mobile).
	World->SpawnActor<ASkyAtmosphere>();

	// Ambient fill.
	if (ASkyLight* SkyLight = World->SpawnActor<ASkyLight>())
	{
		if (USceneComponent* Root = SkyLight->GetRootComponent())
		{
			Root->SetMobility(EComponentMobility::Movable);
		}
		if (USkyLightComponent* LightComp = SkyLight->GetLightComponent())
		{
			LightComp->SetIntensity(1.0f);
			LightComp->RecaptureSky();
		}
	}

	// Distance haze so the far city fades nicely.
	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>())
	{
		if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
		{
			FogComp->SetFogDensity(0.012f);
			FogComp->SetFogHeightFalloff(0.06f);
			FogComp->SetVolumetricFog(false);
		}
	}
}

void ACityGenerator::AddCollider(const FVector& Center, const FVector& Extents)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetupAttachment(GetRootComponent());
	Box->SetBoxExtent(Extents);
	Box->SetRelativeLocation(Center);
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box->SetGenerateOverlapEvents(false);
	Box->RegisterComponent();
}
