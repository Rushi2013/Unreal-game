#include "CarPlayerController.h"

#include "CarGameMode.h"
#include "CarPawn.h"
#include "Components/InputComponent.h"
#include "Kismet/GameplayStatics.h"

ACarPlayerController::ACarPlayerController()
{
	bShowMouseCursor = false;
	bEnableTouchEvents = true;
	bEnableClickEvents = true;
}

void ACarPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindAxis(TEXT("MoveForward"), this, &ACarPlayerController::MoveForward);
	InputComponent->BindAxis(TEXT("MoveRight"), this, &ACarPlayerController::MoveRight);
	InputComponent->BindAction(TEXT("ResetCar"), IE_Pressed, this, &ACarPlayerController::ResetCarPressed);
	InputComponent->BindAction(TEXT("PauseGame"), IE_Pressed, this, &ACarPlayerController::PausePressed);
}

ACarPawn* ACarPlayerController::GetCarPawn() const
{
	return Cast<ACarPawn>(GetPawn());
}

void ACarPlayerController::MoveForward(float Value)
{
	if (FMath::Abs(Value) > 0.15f)
	{
		bKeyboardDriving = true;
		if (Value > 0.f)
		{
			SetThrottle(Value);
			SetBrake(0.f);
		}
		else
		{
			SetBrake(-Value);
			SetThrottle(0.f);
		}
	}
	else if (bKeyboardDriving)
	{
		// Only clear when the keyboard was driving, so held touch buttons are not stomped.
		bKeyboardDriving = false;
		SetThrottle(0.f);
		SetBrake(0.f);
	}
}

void ACarPlayerController::MoveRight(float Value)
{
	if (FMath::Abs(Value) > 0.15f)
	{
		bKeyboardSteering = true;
		SetSteer(Value);
	}
	else if (bKeyboardSteering)
	{
		bKeyboardSteering = false;
		SetSteer(0.f);
	}
}

void ACarPlayerController::SetThrottle(float Value)
{
	if (ACarPawn* Car = GetCarPawn())
	{
		Car->SetThrottleInput(Value);
	}
}

void ACarPlayerController::SetBrake(float Value)
{
	if (ACarPawn* Car = GetCarPawn())
	{
		Car->SetBrakeInput(Value);
	}
}

void ACarPlayerController::SetSteer(float Value)
{
	if (ACarPawn* Car = GetCarPawn())
	{
		Car->SetSteerInput(Value);
	}
}

void ACarPlayerController::ResetCar()
{
	if (ACarPawn* Car = GetCarPawn())
	{
		Car->ResetToStart();
	}
}

void ACarPlayerController::ResetCarPressed()
{
	ResetCar();
}

void ACarPlayerController::TogglePause()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->TogglePause();
	}
}

void ACarPlayerController::PausePressed()
{
	TogglePause();
}
