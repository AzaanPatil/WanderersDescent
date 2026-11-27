#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WandererHUD.generated.h"

class UProgressBar;
class UTextBlock;

/**
 *  The player's on-screen HUD: health, stamina and the three power-up slots. The layout is
 *  made in a Widget Blueprint (WBP_HUD) that uses this class as its parent; the bars are found
 *  by name, so they must be called exactly HealthBar, StaminaBar and PowerUpBar1/2/3, with
 *  optional text captions PowerUpLabel1/2/3.
 *  A power-up bar is hidden until that power-up is unlocked, fills back up as the shared
 *  cooldown runs out, and switches to ReadyColor when it can be used.
 */
UCLASS(abstract)
class WANDERERSDESCENT_API UWandererHUD : public UUserWidget
{
	GENERATED_BODY()

protected:

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> PowerUpBar1;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> PowerUpBar2;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UProgressBar> PowerUpBar3;

	/** Optional captions; their text is set automatically to the key and the power-up's name. */
	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> PowerUpLabel1;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> PowerUpLabel2;

	UPROPERTY(meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> PowerUpLabel3;

	UPROPERTY(EditAnywhere, Category="PowerUp")
	FLinearColor ReadyColor = FLinearColor(1.f, 0.8f, 0.2f);

	UPROPERTY(EditAnywhere, Category="PowerUp")
	FLinearColor CoolingDownColor = FLinearColor(0.3f, 0.3f, 0.3f);

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
};
