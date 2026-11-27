#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WandererTitleScreen.generated.h"

class UButton;

/**
 *  The title screen menu. The layout is made in a Widget Blueprint (WBP_TitleScreen) that uses
 *  this class as its parent; the buttons are found by name, so they must be called exactly
 *  StartButton and QuitButton. Start begins a fresh run in GameLevel.
 */
UCLASS(abstract)
class WANDERERSDESCENT_API UWandererTitleScreen : public UUserWidget
{
	GENERATED_BODY()

protected:

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> StartButton;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UButton> QuitButton;

	/** The level Start opens. */
	UPROPERTY(EditAnywhere, Category="Title Screen")
	FName GameLevel = TEXT("Lvl_Descent");

	virtual void NativeConstruct() override;

private:

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleQuitClicked();
};
