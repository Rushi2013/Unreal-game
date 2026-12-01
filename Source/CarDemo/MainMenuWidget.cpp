#include "MainMenuWidget.h"

#include "CarGameMode.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "WidgetUtils.h"

void UMainMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = Root;

	// Full-screen backdrop.
	UImage* Background = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
	UCanvasPanelSlot* BGSlot = Root->AddChildToCanvas(Background);
	BGSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BGSlot->SetOffsets(FMargin(0.f));
	Background->SetColorAndOpacity(FSlateColor(FLinearColor(0.02f, 0.05f, 0.11f, 0.93f)));

	UVerticalBox* Menu = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MenuBox"));
	UCanvasPanelSlot* MenuSlot = Root->AddChildToCanvas(Menu);
	MenuSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	MenuSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	MenuSlot->SetSize(FVector2D(760.f, 700.f));

	UTextBlock* Title = CarWidgetUtils::MakeText(WidgetTree, TEXT("UE5 CAR DEMO"), 88);
	UVerticalBoxSlot* TitleSlot = Menu->AddChildToVerticalBox(Title);
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 18.f));

	UTextBlock* Subtitle = CarWidgetUtils::MakeText(WidgetTree, TEXT("Android driving demo"), 34, FLinearColor(0.75f, 0.82f, 0.92f));
	UVerticalBoxSlot* SubSlot = Menu->AddChildToVerticalBox(Subtitle);
	SubSlot->SetVerticalAlignment(VAlign_Center);
	SubSlot->SetHorizontalAlignment(HAlign_Center);
	SubSlot->SetPadding(FMargin(0.f, 6.f, 0.f, 42.f));

	UButton* PlayButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("PLAY"), FLinearColor(0.10f, 0.55f, 0.22f), 60);
	PlayButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnPlayClicked);
	USizeBox* PlaySize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PlaySize"));
	PlaySize->SetHeightOverride(150.f);
	PlaySize->SetWidthOverride(560.f);
	PlaySize->AddChild(PlayButton);
	UVerticalBoxSlot* PlaySlot = Menu->AddChildToVerticalBox(PlaySize);
	PlaySlot->SetVerticalAlignment(VAlign_Center);
	PlaySlot->SetHorizontalAlignment(HAlign_Center);
	PlaySlot->SetPadding(FMargin(0.f, 16.f));

	UButton* ExitButton = CarWidgetUtils::MakeButton(WidgetTree, TEXT("EXIT"), FLinearColor(0.62f, 0.16f, 0.14f), 60);
	ExitButton->OnClicked.AddDynamic(this, &UMainMenuWidget::OnExitClicked);
	USizeBox* ExitSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ExitSize"));
	ExitSize->SetHeightOverride(150.f);
	ExitSize->SetWidthOverride(560.f);
	ExitSize->AddChild(ExitButton);
	UVerticalBoxSlot* ExitSlot = Menu->AddChildToVerticalBox(ExitSize);
	ExitSlot->SetVerticalAlignment(VAlign_Center);
	ExitSlot->SetHorizontalAlignment(HAlign_Center);
	ExitSlot->SetPadding(FMargin(0.f, 16.f));
}

void UMainMenuWidget::OnPlayClicked()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->StartGame();
	}
}

void UMainMenuWidget::OnExitClicked()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RequestQuit();
	}
}
