#include "PauseMenuWidget.h"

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

void UPauseMenuWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (!WidgetTree || WidgetTree->RootWidget)
	{
		return;
	}

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = Root;

	UImage* Background = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("Background"));
	UCanvasPanelSlot* BGSlot = Root->AddChildToCanvas(Background);
	BGSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BGSlot->SetOffsets(FMargin(0.f));
	Background->SetColorAndOpacity(FSlateColor(FLinearColor(0.01f, 0.02f, 0.05f, 0.72f)));

	UVerticalBox* Menu = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseBox"));
	UCanvasPanelSlot* MenuSlot = Root->AddChildToCanvas(Menu);
	MenuSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
	MenuSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	MenuSlot->SetSize(FVector2D(720.f, 820.f));

	UTextBlock* Title = CarWidgetUtils::MakeText(WidgetTree, TEXT("PAUSED"), 84);
	UVerticalBoxSlot* TitleSlot = Menu->AddChildToVerticalBox(Title);
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 40.f));

	auto AddMenuButton = [&](const FString& Label, const FLinearColor& Color)
	{
		UButton* Button = CarWidgetUtils::MakeButton(WidgetTree, Label, Color, 52);
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Size->SetHeightOverride(140.f);
		Size->SetWidthOverride(520.f);
		Size->AddChild(Button);
		UVerticalBoxSlot* Slot = Menu->AddChildToVerticalBox(Size);
		Slot->SetVerticalAlignment(VAlign_Center);
		Slot->SetHorizontalAlignment(HAlign_Center);
		Slot->SetPadding(FMargin(0.f, 14.f));
		return Button;
	};

	UButton* ResumeButton = AddMenuButton(TEXT("RESUME"), FLinearColor(0.10f, 0.55f, 0.22f));
	ResumeButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnResumeClicked);

	UButton* RestartButton = AddMenuButton(TEXT("RESTART"), FLinearColor(0.16f, 0.38f, 0.68f));
	RestartButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnRestartClicked);

	UButton* QuitButton = AddMenuButton(TEXT("QUIT"), FLinearColor(0.62f, 0.16f, 0.14f));
	QuitButton->OnClicked.AddDynamic(this, &UPauseMenuWidget::OnQuitClicked);
}

void UPauseMenuWidget::OnResumeClicked()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->SetPaused(false);
	}
}

void UPauseMenuWidget::OnRestartClicked()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RestartCar();
	}
}

void UPauseMenuWidget::OnQuitClicked()
{
	if (ACarGameMode* GM = Cast<ACarGameMode>(UGameplayStatics::GetGameMode(this)))
	{
		GM->RequestQuit();
	}
}
