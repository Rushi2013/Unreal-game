#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "CarGameMode.generated.h"

class ACarPawn;
class ACityGenerator;
class UCarHUDWidget;
class UMainMenuWidget;
class UPauseMenuWidget;

/**
 * Game flow: start screen -> driving -> pause/resume/restart -> exit.
 * Spawns the procedural city and the car when Play is pressed.
 */
UCLASS()
class CARDEMO_API ACarGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACarGameMode();

	virtual void BeginPlay() override;

	// Called by the UI widgets.
	void StartGame();
	void TogglePause();
	void SetPaused(bool bPaused);
	void RestartCar();
	void RequestQuit();

private:
	void ShowMainMenu();
	void ApplyGameInputMode();
	void ApplyMenuInputMode();

	bool bGameStarted = false;

	UPROPERTY()
	ACarPawn* Car = nullptr;

	UPROPERTY()
	ACityGenerator* City = nullptr;

	UPROPERTY()
	UMainMenuWidget* MenuWidget = nullptr;

	UPROPERTY()
	UCarHUDWidget* HUDWidget = nullptr;

	UPROPERTY()
	UPauseMenuWidget* PauseWidget = nullptr;
};
