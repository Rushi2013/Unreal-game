#include "CarPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProcMeshBuilder.h"
#include "ProceduralMeshComponent.h"

namespace
{
	void RotateMeshData(FProcMeshData& Data, const FRotator& Rot)
	{
		const FRotationMatrix M(Rot);
		for (FVector& V : Data.Vertices)
		{
			V = M.TransformPosition(V);
		}
		for (FVector& N : Data.Normals)
		{
			N = M.TransformVector(N);
		}
	}
}

ACarPawn::ACarPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	Chassis = CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
	SetRootComponent(Chassis);
	Chassis->SetBoxExtent(FVector(190.f, 85.f, 35.f));
	Chassis->SetCollisionProfileName(TEXT("BlockAll"));
	Chassis->SetGenerateOverlapEvents(false);

	CarBody = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CarBody"));
	CarBody->SetupAttachment(Chassis);
	CarBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CarBody->bUseAsyncCooking = true;

	const FName WheelNames[4] = { TEXT("WheelFL"), TEXT("WheelFR"), TEXT("WheelRL"), TEXT("WheelRR") };
	const FVector WheelOffsets[4] =
	{
		FVector(128.f, -88.f, -28.f),
		FVector(128.f, 88.f, -28.f),
		FVector(-128.f, -88.f, -28.f),
		FVector(-128.f, 88.f, -28.f)
	};
	Wheels.SetNum(4);
	for (int32 i = 0; i < 4; ++i)
	{
		Wheels[i] = CreateDefaultSubobject<UProceduralMeshComponent>(WheelNames[i]);
		Wheels[i]->SetupAttachment(Chassis);
		Wheels[i]->SetRelativeLocation(WheelOffsets[i]);
		Wheels[i]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Wheels[i]->bUseAsyncCooking = true;
	}

	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	Arm->SetupAttachment(Chassis);
	Arm->SetRelativeLocation(FVector(0.f, 0.f, 150.f));
	Arm->SetRelativeRotation(FRotator(-9.0, 0.0, 0.0));
	Arm->TargetArmLength = 640.f;
	Arm->bEnableCameraLag = true;
	Arm->CameraLagSpeed = 8.f;
	Arm->bEnableCameraRotationLag = true;
	Arm->CameraRotationLagSpeed = 10.f;
	Arm->bDoCollisionTest = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Arm, USpringArmComponent::SocketName);
	Camera->FieldOfView = 70.f;
}

void ACarPawn::BeginPlay()
{
	Super::BeginPlay();
	StartTransform = GetActorTransform();
	BuildCarVisuals();
}

void ACarPawn::BuildCarVisuals()
{
	UMaterialInterface* Material = GetVertexColorMaterial();
	if (CarBody)
	{
		CarBody->SetMaterial(0, Material);

		FProcMeshData Body;
		const FLinearColor PaintColor(0.82f, 0.16f, 0.14f);   // red body
		const FLinearColor Dark(0.10f, 0.11f, 0.13f);          // windows/tires
		const FLinearColor Grey(0.55f, 0.56f, 0.58f);          // bumpers
		const FLinearColor Light(1.0f, 0.95f, 0.65f);          // headlights
		const FLinearColor Tail(0.85f, 0.10f, 0.10f);          // taillights

		Body.AddBox(FVector(0.f, 0.f, 6.f), FVector(185.f, 82.f, 28.f), 0.f, PaintColor);        // lower body
		Body.AddBox(FVector(-15.f, 0.f, 58.f), FVector(100.f, 70.f, 32.f), 0.f, Dark);           // cabin
		Body.AddBox(FVector(-15.f, 0.f, 92.f), FVector(96.f, 66.f, 6.f), 0.f, PaintColor);       // roof
		Body.AddBox(FVector(120.f, 0.f, 40.f), FVector(55.f, 66.f, 22.f), 0.f, PaintColor);      // hood
		Body.AddBox(FVector(188.f, 0.f, -2.f), FVector(14.f, 88.f, 20.f), 0.f, Grey);            // front bumper
		Body.AddBox(FVector(-188.f, 0.f, -2.f), FVector(14.f, 88.f, 20.f), 0.f, Grey);           // rear bumper
		Body.AddBox(FVector(192.f, -52.f, 22.f), FVector(10.f, 22.f, 14.f), 0.f, Light);         // headlight L
		Body.AddBox(FVector(192.f, 52.f, 22.f), FVector(10.f, 22.f, 14.f), 0.f, Light);          // headlight R
		Body.AddBox(FVector(-192.f, -52.f, 22.f), FVector(10.f, 22.f, 14.f), 0.f, Tail);         // taillight L
		Body.AddBox(FVector(-192.f, 52.f, 22.f), FVector(10.f, 22.f, 14.f), 0.f, Tail);          // taillight R

		CarBody->CreateMeshSection_LinearColor(0, Body.Vertices, Body.Triangles, Body.Normals, Body.UVs, Body.Colors, TArray<FProcMeshTangent>(), false);
	}

	// Wheels: cylinders with their axle along Y (built along Z then rotated).
	FProcMeshData WheelMesh;
	WheelMesh.AddCylinder(FVector(0.f, 0.f, -13.f), 32.f, 32.f, 26.f, 14, FLinearColor(0.09f, 0.09f, 0.10f));
	WheelMesh.AddCylinder(FVector(0.f, 0.f, -4.f), 17.f, 17.f, 8.f, 10, FLinearColor(0.62f, 0.62f, 0.65f)); // hubcap
	RotateMeshData(WheelMesh, FRotator(0.0, 0.0, -90.0));

	for (UProceduralMeshComponent* Wheel : Wheels)
	{
		if (Wheel)
		{
			Wheel->SetMaterial(0, Material);
			Wheel->CreateMeshSection_LinearColor(0, WheelMesh.Vertices, WheelMesh.Triangles, WheelMesh.Normals, WheelMesh.UVs, WheelMesh.Colors, TArray<FProcMeshTangent>(), false);
		}
	}
}

void ACarPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// --- Longitudinal dynamics ---
	if (BrakeInput > 0.f)
	{
		if (ForwardSpeed > 50.f)
		{
			ForwardSpeed = FMath::Max(0.f, ForwardSpeed - BrakeDecel * BrakeInput * DeltaSeconds);
		}
		else
		{
			// Brake held at (almost) standstill -> reverse.
			ForwardSpeed = FMath::Max(-MaxReverseSpeed, ForwardSpeed - ReverseAccel * BrakeInput * DeltaSeconds);
		}
	}
	else if (ThrottleInput > 0.f)
	{
		if (ForwardSpeed < -50.f)
		{
			ForwardSpeed = FMath::Min(0.f, ForwardSpeed + BrakeDecel * ThrottleInput * DeltaSeconds);
		}
		else
		{
			ForwardSpeed = FMath::Min(MaxForwardSpeed, ForwardSpeed + Accel * ThrottleInput * DeltaSeconds);
		}
	}
	else
	{
		ForwardSpeed -= ForwardSpeed * 0.55f * DeltaSeconds;
		if (FMath::Abs(ForwardSpeed) > 25.f)
		{
			ForwardSpeed -= FMath::Sign(ForwardSpeed) * 180.f * DeltaSeconds;
		}
		else
		{
			ForwardSpeed = 0.f;
		}
	}

	// --- Steering (weaker at standstill, reversed when driving backwards) ---
	const float SpeedFactor = FMath::Clamp(FMath::Abs(ForwardSpeed) / 550.f, 0.18f, 1.f);
	const float ReverseSign = ForwardSpeed < -20.f ? -1.f : 1.f;
	AddActorWorldRotation(FRotator(0.0, SteerInput * TurnRateDeg * SpeedFactor * ReverseSign * DeltaSeconds, 0.0));

	// --- Swept movement + collision response (slide along blockers) ---
	const FVector Delta = GetActorForwardVector() * ForwardSpeed * DeltaSeconds;
	FHitResult Hit;
	AddActorWorldOffset(Delta, true, &Hit);
	if (Hit.bBlockingHit)
	{
		const FVector Slide = (Delta - Hit.Normal * FVector::DotProduct(Delta, Hit.Normal)) * 0.35f;
		AddActorWorldOffset(Slide, true);
		ForwardSpeed *= 0.35f;
	}

	// --- Keep the car glued to the ground ---
	const FVector Start = GetActorLocation();
	FHitResult GroundHit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CarGroundSnap), false, this);
	if (GetWorld()->LineTraceSingleByChannel(GroundHit, Start, Start - FVector(0.f, 0.f, 260.f), ECC_Visibility, Params))
	{
		const float TargetZ = GroundHit.ImpactPoint.Z + 55.f;
		const FVector Loc = GetActorLocation();
		SetActorLocation(FVector(Loc.X, Loc.Y, FMath::FInterpTo(Loc.Z, TargetZ, DeltaSeconds, 9.f)), false);
	}

	// --- Wheel animation ---
	WheelRollAngle += (ForwardSpeed * DeltaSeconds / WheelRadius) * (180.f / PI);
	for (int32 i = 0; i < Wheels.Num(); ++i)
	{
		if (Wheels[i])
		{
			const float Yaw = (i < 2) ? SteerInput * 28.f : 0.f;
			Wheels[i]->SetRelativeRotation(FRotator(WheelRollAngle, Yaw, 0.0));
		}
	}
}

void ACarPawn::SetThrottleInput(float Value)
{
	ThrottleInput = FMath::Clamp(Value, 0.f, 1.f);
}

void ACarPawn::SetBrakeInput(float Value)
{
	BrakeInput = FMath::Clamp(Value, 0.f, 1.f);
}

void ACarPawn::SetSteerInput(float Value)
{
	SteerInput = FMath::Clamp(Value, -1.f, 1.f);
}

void ACarPawn::ResetToStart()
{
	SetActorTransform(StartTransform);
	ForwardSpeed = 0.f;
	WheelRollAngle = 0.f;
}

float ACarPawn::GetSpeedKmh() const
{
	return FMath::Abs(ForwardSpeed) * 0.036f;
}
