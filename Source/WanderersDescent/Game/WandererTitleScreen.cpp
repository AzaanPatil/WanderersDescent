#include "WandererTitleScreen.h"
#include "WandererProgressSubsystem.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UWandererTitleScreen::NativeConstruct()
{
	Super::NativeConstruct();

	StartButton->OnClicked.AddUniqueDynamic(this, &UWandererTitleScreen::HandleStartClicked);
	QuitButton->OnClicked.AddUniqueDynamic(this, &UWandererTitleScreen::HandleQuitClicked);

	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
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
