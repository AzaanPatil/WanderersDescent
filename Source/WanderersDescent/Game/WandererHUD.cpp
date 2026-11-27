#include "WandererHUD.h"
#include "WandererCharacter.h"
#include "StaminaComponent.h"
#include "PowerUpComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

void UWandererHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const AWandererCharacter* Wanderer = Cast<AWandererCharacter>(GetOwningPlayerPawn());
	if (!Wanderer)
	{
		return;
	}

	HealthBar->SetPercent(Wanderer->GetHealthPercent());
	StaminaBar->SetPercent(Wanderer->GetStaminaComponent()->GetStaminaPercent());

	const UPowerUpComponent* PowerUps = Wanderer->GetPowerUpComponent();
	const float CooldownFraction = PowerUps->CooldownDuration > 0.f
		? PowerUps->GetCooldownRemaining() / PowerUps->CooldownDuration
		: 0.f;

	UProgressBar* const PowerUpBars[] = { PowerUpBar1, PowerUpBar2, PowerUpBar3 };
	UTextBlock* const PowerUpLabels[] = { PowerUpLabel1, PowerUpLabel2, PowerUpLabel3 };

	for (int32 SlotIndex = 0; SlotIndex < UE_ARRAY_COUNT(PowerUpBars); ++SlotIndex)
	{
		UProgressBar* Bar = PowerUpBars[SlotIndex];
		UTextBlock* Label = PowerUpLabels[SlotIndex];

		const EPowerUp PowerUp = PowerUps->GetPowerUpInSlot(SlotIndex);
		const bool bShow = PowerUp != EPowerUp::None && PowerUps->IsUnlocked(PowerUp);
		const ESlateVisibility SlotVisibility = bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed;

		if (Label)
		{
			Label->SetVisibility(SlotVisibility);
			Label->SetText(FText::Format(INVTEXT("{0}  {1}"), SlotIndex + 1, UEnum::GetDisplayValueAsText(PowerUp)));
		}

		if (Bar)
		{
			Bar->SetVisibility(SlotVisibility);
			Bar->SetPercent(1.f - CooldownFraction);
			Bar->SetFillColorAndOpacity(PowerUps->IsOnCooldown() ? CoolingDownColor : ReadyColor);
		}
	}
}
