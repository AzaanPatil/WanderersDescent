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

	/** Controls list drawn in the bottom-left corner. Leave empty for the built-in list. */
	UPROPERTY(EditAnywhere, Category="Title Screen|Controls", meta=(MultiLine=true))
	FText ControlsOverride;

	UPROPERTY(EditAnywhere, Category="Title Screen|Controls", meta=(ClampMin=8, ClampMax=48))
	int32 ControlsFontSize = 16;

	/** Offset from the bottom-left corner of the screen. */
	UPROPERTY(EditAnywhere, Category="Title Screen|Controls")
	FVector2D ControlsMargin = FVector2D(60.f, 60.f);

	virtual void NativeConstruct() override;

private:

	/** Built in code, so the layout in WBP_TitleScreen doesn't need editing. */
	UPROPERTY(Transient)
	TObjectPtr<class UTextBlock> ControlsText;

	void AddControlsText();

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleQuitClicked();
};
