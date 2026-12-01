#include "CarHUDWidget.h"

#include "CarPawn.h"
#include "CarPlayerController.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "WidgetUtils.h"

void UCarHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = Root;

	auto PlaceButton = [&](UButton* Button, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position, const FVector2D& Size)
	{
		UCanvasPanelSlot* Slot = Root->AddChildToCanvas(Button);
		Slot->SetAnchors(Anchors);
		Slot->SetAlignment(Alignment);
		Slot->SetPosition(Position);
		Slot->SetSize(Size);
	};

	// --- Steering (bottom-left) ---
	UButton* LeftButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("<"), FLinearColor(0.15f, 0.17f, 0.22f, 0.85f), 96);
	LeftButton->OnPressed.AddDynamic(this, &UCarHUDWidget::OnSteerLeftPressed);
	LeftButton->OnReleased.AddDynamic(this, &UCarHUDWidget::OnSteerLeftReleased);
	PlaceButton(LeftButton, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(40.f, -40.f), FVector2D(220.f, 220.f));

	UButton* RightButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT(">"), FLinearColor(0.15f, 0.17f, 0.22f, 0.85f), 96);
	RightButton->OnPressed.AddDynamic(this, &UCarHUDWidget::OnSteerRightPressed);
	RightButton->OnReleased.AddDynamic(this, &UCarHUDWidget::OnSteerRightReleased);
	PlaceButton(RightButton, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FVector2D(300.f, -40.f), FVector2D(220.f, 220.f));

	// --- Pedals (bottom-right) ---
	UButton* BrakeButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("BRAKE"), FLinearColor(0.55f, 0.15f, 0.12f, 0.88f), 42);
	BrakeButton->OnPressed.AddDynamic(this, &UCarHUDWidget::OnBrakePressed);
	BrakeButton->OnReleased.AddDynamic(this, &UCarHUDWidget::OnBrakeReleased);
	PlaceButton(BrakeButton, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-300.f, -40.f), FVector2D(230.f, 230.f));

	UButton* GasButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("GAS"), FLinearColor(0.10f, 0.48f, 0.18f, 0.88f), 52);
	GasButton->OnPressed.AddDynamic(this, &UCarHUDWidget::OnGasPressed);
	GasButton->OnReleased.AddDynamic(this, &UCarHUDWidget::OnGasReleased);
	PlaceButton(GasButton, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FVector2D(-40.f, -40.f), FVector2D(240.f, 240.f));

	// --- Speedometer (top-right) ---
	SpeedText = CarWidgetUtils::MakeText(WidgetTree, TEXT("0 km/h"), 64, FLinearColor(1.f, 1.f, 1.f, 0.95f));
	UCanvasPanelSlot* SpeedSlot = Root->AddChildToCanvas(SpeedText);
	SpeedSlot->SetAnchors(FAnchors(1.f, 0.f));
	SpeedSlot->SetAlignment(FVector2D(1.f, 0.f));
	SpeedSlot->SetPosition(FVector2D(-40.f, 36.f));
	SpeedSlot->SetSize(FVector2D(420.f, 110.f));

	// --- Reset + Pause (top-left / top-right) ---
	UButton* ResetButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("RESET"), FLinearColor(0.20f, 0.24f, 0.34f, 0.88f), 40);
	ResetButton->OnClicked.AddDynamic(this, &UCarHUDWidget::OnResetClicked);
	PlaceButton(ResetButton, FAnchors(1.f, 0.f), FVector2D(1.f, 0.f), FVector2D(-40.f, 160.f), FVector2D(220.f, 100.f));

	UButton* PauseButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("PAUSE"), FLinearColor(0.20f, 0.24f, 0.34f, 0.88f), 40);
	PauseButton->OnClicked.AddDynamic(this, &UCarHUDWidget::OnPauseClicked);
	PlaceButton(PauseButton, FAnchors(0.f, 0.f), FVector2D(0.f, 0.f), FVector2D(40.f, 36.f), FVector2D(220.f, 100.f));
}

void UCarHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(SpeedTimerHandle, this, &UCarHUDWidget::UpdateSpeed, 0.1f, true);
	}
}

void UCarHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SpeedTimerHandle);
	}
	Super::NativeDestruct();
}

void UCarHUDWidget::UpdateSpeed()
{
	if (!SpeedText)
	{
		return;
	}
	float Kmh = 0.f;
	if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer()))
	{
		if (ACarPawn* Car = PC->GetCarPawn())
		{
			Kmh = Car->GetSpeedKmh();
		}
	}
	SpeedText->SetText(FText::FromString(FString::Printf(TEXT("%d km/h"), FMath::RoundToInt(Kmh))));
}

void UCarHUDWidget::OnGasPressed()      { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetThrottle(1.f); }
void UCarHUDWidget::OnGasReleased()     { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetThrottle(0.f); }
void UCarHUDWidget::OnBrakePressed()    { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetBrake(1.f); }
void UCarHUDWidget::OnBrakeReleased()   { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetBrake(0.f); }
void UCarHUDWidget::OnSteerLeftPressed()  { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetSteer(-1.f); }
void UCarHUDWidget::OnSteerLeftReleased() { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetSteer(0.f); }
void UCarHUDWidget::OnSteerRightPressed()  { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetSteer(1.f); }
void UCarHUDWidget::OnSteerRightReleased() { if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer())) PC->SetSteer(0.f); }

void UCarHUDWidget::OnResetClicked()
{
	if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer()))
	{
		PC->ResetCar();
	}
}

void UCarHUDWidget::OnPauseClicked()
{
	if (ACarPlayerController* PC = Cast<ACarPlayerController>(GetOwningPlayer()))
	{
		PC->TogglePause();
	}
}
