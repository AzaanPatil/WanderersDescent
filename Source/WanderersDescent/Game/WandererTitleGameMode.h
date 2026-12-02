#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WandererAudio.h"
#include "WandererTitleGameMode.generated.h"

class UUserWidget;

/**
 *  Game mode for the title screen level: no player character, just the menu widget.
 *  Make a Blueprint child (BP_TitleGameMode) to set TitleScreenClass, and use it as the
 *  title level's GameMode Override.
 */
UCLASS(abstract)
class WANDERERSDESCENT_API AWandererTitleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:

	AWandererTitleGameMode();

protected:

	UPROPERTY(EditAnywhere, Category="Title Screen")
	TSubclassOf<UUserWidget> TitleScreenClass;

	/** Plays while the title screen is up; stops when the game level opens. */
	UPROPERTY(EditAnywhere, Category="Title Screen")
	TSoftObjectPtr<USoundBase> TitleMusic = WandererAudio::Path(TEXT("MUS_Title"));

	UPROPERTY(EditAnywhere, Category="Title Screen", meta=(ClampMin=0, UIMin=0, UIMax=2))
	float MusicVolume = 0.5f;

	virtual void BeginPlay() override;
};
