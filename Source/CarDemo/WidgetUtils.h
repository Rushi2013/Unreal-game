#pragma once

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

/** Small helpers for building UMG hierarchies purely from C++ (no widget blueprints). */
namespace CarWidgetUtils
{
	inline UTextBlock* MakeText(UWidgetTree* Tree, const FString& Label, int32 FontSize, const FLinearColor& Color = FLinearColor::White)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		Text->SetText(FText::FromString(Label));
		Text->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FontSize));
		Text->SetColorAndOpacity(FSlateColor(Color));
		Text->SetJustification(ETextJustify::Center);
		return Text;
	}

	inline UButton* MakeButton(UWidgetTree* Tree, const FString& Label, const FLinearColor& Color, int32 FontSize = 48)
	{
		UButton* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), *FString::Printf(TEXT("Btn_%s"), *Label));

		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.TintColor = FSlateColor(Color);
		FSlateBrush Pressed = Brush;
		Pressed.TintColor = FSlateColor(Color * 0.7f);

		FButtonStyle Style;
		Style.SetNormal(Brush);
		Style.SetHovered(Brush);
		Style.SetPressed(Pressed);
		Button->SetStyle(Style);

		UVerticalBox* Box = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		UVerticalBoxSlot* InnerSlot = Box->AddChildToVerticalBox(MakeText(Tree, Label, FontSize));
		InnerSlot->SetVerticalAlignment(VAlign_Center);
		InnerSlot->SetHorizontalAlignment(HAlign_Center);
		Button->AddChild(Box);
		return Button;
	}
}
