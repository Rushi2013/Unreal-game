#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CarHUDWidget.generated.h"

class UTextBlock;

/**
 * In-game HUD: km/h speedometer, steering buttons (left/right), throttle,
 * brake/reverse, reset and pause. Buttons are press-and-hold and support
 * multi-touch (e.g. steering while accelerating).
 */
UCLASS()
class CARDEMO_API UCarHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION() void OnGasPressed();
	UFUNCTION() void OnGasReleased();
	UFUNCTION() void OnBrakePressed();
	UFUNCTION() void OnBrakeReleased();
	UFUNCTION() void OnSteerLeftPressed();
	UFUNCTION() void OnSteerLeftReleased();
	UFUNCTION() void OnSteerRightPressed();
	UFUNCTION() void OnSteerRightReleased();
	UFUNCTION() void OnResetClicked();
	UFUNCTION() void OnPauseClicked();

	void UpdateSpeed();

	UPROPERTY()
	UTextBlock* SpeedText = nullptr;

	FTimerHandle SpeedTimerHandle;
};
