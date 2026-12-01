#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CarPawn.generated.h"

class UBoxComponent;
class UCameraComponent;
class UProceduralMeshComponent;
class USpringArmComponent;

/**
 * Arcade car pawn. Movement is a custom kinematic model (speed + heading)
 * with swept collision and ground snapping - simple, deterministic and
 * cheap on mobile. No ChaosVehicles plugin or physics assets required.
 */
UCLASS()
class CARDEMO_API ACarPawn : public APawn
{
	GENERATED_BODY()

public:
	ACarPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// Input setters (driven by touch buttons and keyboard).
	void SetThrottleInput(float Value);
	void SetBrakeInput(float Value);
	void SetSteerInput(float Value);

	/** Teleport back to the start pose and zero the speed (Reset button). */
	void ResetToStart();

	/** Current speed in km/h (absolute). */
	float GetSpeedKmh() const;

private:
	void BuildCarVisuals();

	UPROPERTY()
	UBoxComponent* Chassis;

	UPROPERTY()
	UProceduralMeshComponent* CarBody;

	UPROPERTY()
	TArray<UProceduralMeshComponent*> Wheels;

	UPROPERTY()
	USpringArmComponent* Arm;

	UPROPERTY()
	UCameraComponent* Camera;

	float ThrottleInput = 0.f;
	float BrakeInput = 0.f;
	float SteerInput = 0.f;

	float ForwardSpeed = 0.f;   // cm/s, signed
	float WheelRollAngle = 0.f;
	FTransform StartTransform;

	// Tuning
	static constexpr float MaxForwardSpeed = 2400.f;   // ~86 km/h
	static constexpr float MaxReverseSpeed = 900.f;    // ~32 km/h
	static constexpr float Accel = 1500.f;
	static constexpr float BrakeDecel = 2600.f;
	static constexpr float ReverseAccel = 1100.f;
	static constexpr float TurnRateDeg = 115.f;
	static constexpr float WheelRadius = 32.f;
};
