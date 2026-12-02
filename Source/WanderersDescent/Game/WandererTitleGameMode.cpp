#include "WandererTitleGameMode.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

AWandererTitleGameMode::AWandererTitleGameMode()
{
	// Just the menu; nothing to walk around with.
	DefaultPawnClass = nullptr;
}

void AWandererTitleGameMode::BeginPlay()
{
	Super::BeginPlay();

	WandererAudio::Play2D(this, TitleMusic, MusicVolume, 1.5f);

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!TitleScreenClass || !PlayerController)
	{
		return;
	}

	if (UUserWidget* TitleScreen = CreateWidget<UUserWidget>(PlayerController, TitleScreenClass))
	{
		TitleScreen->AddToViewport();
	}
}
