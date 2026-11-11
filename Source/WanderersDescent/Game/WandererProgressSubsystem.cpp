#include "WandererProgressSubsystem.h"
#include "WanderersDescent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

UWandererProgressSubsystem* UWandererProgressSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? UGameInstance::GetSubsystem<UWandererProgressSubsystem>(World->GetGameInstance()) : nullptr;
}

void UWandererProgressSubsystem::UnlockPowerUp(EPowerUp PowerUp)
{
	if (PowerUp == EPowerUp::None || UnlockedPowerUps.Contains(PowerUp))
	{
		return;
	}

	UnlockedPowerUps.Add(PowerUp);
	UE_LOG(LogWanderersDescent, Log, TEXT("Unlocked power-up %s"), *UEnum::GetDisplayValueAsText(PowerUp).ToString());
	OnPowerUpUnlocked.Broadcast(PowerUp);
}
