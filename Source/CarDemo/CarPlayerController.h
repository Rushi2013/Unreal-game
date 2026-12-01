#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "CarPlayerController.generated.h"

class ACarPawn;

/**
 * Routes input to the car: keyboard/axis bindings plus direct setters
 * used by the on-screen touch buttons (which support multi-touch, so
 * steering + throttle can be held at the same time).
 */
UCLASS()
class CARDEMO_API ACarPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ACarPlayerController();

	virtual void SetupInputComponent() override;

	// Touch-button entry points.
	void SetThrottle(float Value);
	void SetBrake(float Value);
	void SetSteer(float Value);
	void ResetCar();
	void TogglePause();

	ACarPawn* GetCarPawn() const;

private:
	void MoveForward(float Value);
	void MoveRight(float Value);
	void ResetCarPressed();
	void PausePressed();

	bool bKeyboardDriving = false;
	bool bKeyboardSteering = false;
};
