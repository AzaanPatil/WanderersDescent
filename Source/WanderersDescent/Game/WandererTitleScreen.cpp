#include "WandererTitleScreen.h"
#include "WandererProgressSubsystem.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Blueprint/WidgetTree.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	// Mirrors IMC_Combat. Keep the columns aligned: it's drawn in a monospace font.
	const TCHAR* DefaultControls =
		TEXT("CONTROLS\n")
		TEXT("W A S D / Arrows    Move\n")
		TEXT("Mouse               Look\n")
		TEXT("Left Shift (hold)   Sprint\n")
		TEXT("Space               Dodge (brief invincibility)\n")
		TEXT("Left Mouse          Light attack (keep clicking to combo)\n")
		TEXT("Right Mouse (hold)  Heavy attack (release to strike)\n")
		TEXT("1 / 2 / 3           Heal / Damage Buff / Shockwave\n")
		TEXT("R                   Swap camera shoulder\n")
		TEXT("\n")
		TEXT("Power-ups unlock from pickups at the end of each zone\n")
		TEXT("and share a 10 s cooldown. Stamina limits attacks,\n")
		TEXT("sprinting and dodging.");
}

void UWandererTitleScreen::NativeConstruct()
{
	Super::NativeConstruct();

	StartButton->OnClicked.AddUniqueDynamic(this, &UWandererTitleScreen::HandleStartClicked);
	QuitButton->OnClicked.AddUniqueDynamic(this, &UWandererTitleScreen::HandleQuitClicked);

	AddControlsText();

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
	}
}

void UWandererTitleScreen::AddControlsText()
{
	if (ControlsText || !WidgetTree)
	{
		return;
	}

	UPanelWidget* Root = Cast<UPanelWidget>(WidgetTree->RootWidget);
	if (!Root)
	{
		return;
	}

	ControlsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ControlsText"));
	ControlsText->SetText(ControlsOverride.IsEmpty() ? FText::FromString(DefaultControls) : ControlsOverride);
	ControlsText->SetJustification(ETextJustify::Left);
	ControlsText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	ControlsText->SetShadowOffset(FVector2D(2.f, 2.f));
	ControlsText->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.8f));

	// Monospace keeps the key / action columns lined up; fall back to the default font.
	FSlateFontInfo Font = ControlsText->GetFont();
	if (const UFont* Mono = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/DroidSansMono.DroidSansMono")))
	{
		Font.FontObject = Mono;
		Font.TypefaceFontName = NAME_None;
	}
	Font.Size = ControlsFontSize;
	ControlsText->SetFont(Font);

	if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(Root))
	{
		UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(ControlsText);
		PanelSlot->SetAnchors(FAnchors(0.f, 1.f));
		PanelSlot->SetAlignment(FVector2D(0.f, 1.f));
		PanelSlot->SetPosition(FVector2D(ControlsMargin.X, -ControlsMargin.Y));
		PanelSlot->SetAutoSize(true);
	}
	else if (UOverlay* Overlay = Cast<UOverlay>(Root))
	{
		UOverlaySlot* OverlaySlot = Overlay->AddChildToOverlay(ControlsText);
		OverlaySlot->SetHorizontalAlignment(HAlign_Left);
		OverlaySlot->SetVerticalAlignment(VAlign_Bottom);
		OverlaySlot->SetPadding(FMargin(ControlsMargin.X, 0.f, 0.f, ControlsMargin.Y));
	}
	else
	{
		Root->AddChild(ControlsText);
	}
}

void UWandererTitleScreen::HandleStartClicked()
{
	if (UWandererProgressSubsystem* Progress = UWandererProgressSubsystem::Get(this))
	{
		Progress->ResetProgress();
	}

	UGameplayStatics::OpenLevel(this, GameLevel);
}

void UWandererTitleScreen::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
