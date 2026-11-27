#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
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

	virtual void BeginPlay() override;
};
