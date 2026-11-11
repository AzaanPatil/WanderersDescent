#include "PowerUpComponent.h"
#include "WandererProgressSubsystem.h"
#include "TimerManager.h"
#include "Engine/World.h"

UPowerUpComponent::UPowerUpComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// One per zone, in the order the player is expected to earn them.
	PowerUpSlots = { EPowerUp::Heal, EPowerUp::DamageBuff, EPowerUp::Shockwave };
}

bool UPowerUpComponent::TryActivate(int32 SlotIndex)
{
	const EPowerUp PowerUp = GetPowerUpInSlot(SlotIndex);
	if (PowerUp == EPowerUp::None || !IsUnlocked(PowerUp) || IsOnCooldown())
	{
		return false;
	}

	// The timer only needs to exist to be queried; nothing runs when it expires.
	GetWorld()->GetTimerManager().SetTimer(CooldownTimer, CooldownDuration, false);

	OnPowerUpActivated.Broadcast(PowerUp);
	return true;
}

EPowerUp UPowerUpComponent::GetPowerUpInSlot(int32 SlotIndex) const
{
	return PowerUpSlots.IsValidIndex(SlotIndex) ? PowerUpSlots[SlotIndex] : EPowerUp::None;
}

bool UPowerUpComponent::IsUnlocked(EPowerUp PowerUp) const
{
	if (bUnlockAllForTesting)
	{
		return true;
	}

	const UWandererProgressSubsystem* Progress = UWandererProgressSubsystem::Get(this);
	return Progress && Progress->IsPowerUpUnlocked(PowerUp);
}

bool UPowerUpComponent::IsOnCooldown() const
{
	return GetWorld()->GetTimerManager().IsTimerActive(CooldownTimer);
}

float UPowerUpComponent::GetCooldownRemaining() const
{
	return FMath::Max(0.f, GetWorld()->GetTimerManager().GetTimerRemaining(CooldownTimer));
}
