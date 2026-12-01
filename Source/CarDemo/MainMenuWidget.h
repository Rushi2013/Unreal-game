#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainMenuWidget.generated.h"

/** Start screen: title + Play + Exit. */
UCLASS()
class CARDEMO_API UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void OnPlayClicked();

	UFUNCTION()
	void OnExitClicked();
};
