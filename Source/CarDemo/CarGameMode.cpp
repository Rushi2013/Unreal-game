#include "CarGameMode.h"

#include "CarHUDWidget.h"
#include "CarPawn.h"
#include "CarPlayerController.h"
#include "CityGenerator.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "MainMenuWidget.h"
#include "PauseMenuWidget.h"

ACarGameMode::ACarGameMode()
{
	PlayerControllerClass = ACarPlayerController::StaticClass();
	DefaultPawnClass = nullptr; // the car is spawned explicitly when the game starts
}

void ACarGameMode::BeginPlay()
{
	Super::BeginPlay();
	ShowMainMenu();
}

void ACarGameMode::ShowMainMenu()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	MenuWidget = CreateWidget<UMainMenuWidget>(PC, UMainMenuWidget::StaticClass());
	if (MenuWidget)
	{
		MenuWidget->AddToViewport(100);
		ApplyMenuInputMode();
	}
}

void ACarGameMode::StartGame()
{
	if (bGameStarted)
	{
		return;
	}
	bGameStarted = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (MenuWidget)
	{
		MenuWidget->RemoveFromParent();
		MenuWidget = nullptr;
	}

	// City first, so the car starts on the finished road.
	if (!City)
	{
		City = World->SpawnActor<ACityGenerator>(ACityGenerator::StaticClass(), FTransform::Identity);
	}

	if (!Car)
	{
		Car = World->SpawnActor<ACarPawn>(ACarPawn::StaticClass(), ACityGenerator::GetCarStartTransform());
	}

	ACarPlayerController* PC = Cast<ACarPlayerController>(World->GetFirstPlayerController());
	if (PC && Car)
	{
		PC->Possess(Car);
	}

	if (PC)
	{
		HUDWidget = CreateWidget<UCarHUDWidget>(PC, UCarHUDWidget::StaticClass());
		if (HUDWidget)
		{
			HUDWidget->AddToViewport(50);
		}
		ApplyGameInputMode();
	}
}

void ACarGameMode::TogglePause()
{
	if (!bGameStarted)
	{
		return;
	}
	SetPaused(PauseWidget == nullptr);
}

void ACarGameMode::SetPaused(bool bPaused)
{
	UGameplayStatics::SetGamePaused(this, bPaused);

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	if (bPaused)
	{
		if (!PauseWidget)
		{
			PauseWidget = CreateWidget<UPauseMenuWidget>(PC, UPauseMenuWidget::StaticClass());
		}
		if (PauseWidget)
		{
			PauseWidget->AddToViewport(200);
		}
		ApplyMenuInputMode();
	}
	else
	{
		if (PauseWidget)
		{
			PauseWidget->RemoveFromParent();
			PauseWidget = nullptr;
		}
		ApplyGameInputMode();
	}
}

void ACarGameMode::RestartCar()
{
	if (Car)
	{
		Car->ResetToStart();
	}
	SetPaused(false);
}

void ACarGameMode::RequestQuit()
{
	UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
}

void ACarGameMode::ApplyGameInputMode()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}
	FInputModeGameAndUI Mode;
	Mode.SetHideCursorDuringCapture(false);
	PC->SetInputMode(Mode);
	PC->bShowMouseCursor = false;
}

void ACarGameMode::ApplyMenuInputMode()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}
	FInputModeUIOnly Mode;
	if (PauseWidget)
	{
		Mode.SetWidgetToFocus(PauseWidget->TakeWidget());
	}
	else if (MenuWidget)
	{
		Mode.SetWidgetToFocus(MenuWidget->TakeWidget());
	}
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PC->SetInputMode(Mode);
	PC->bShowMouseCursor = true;
}
