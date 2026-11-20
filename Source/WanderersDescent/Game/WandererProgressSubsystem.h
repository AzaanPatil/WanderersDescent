#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PowerUpComponent.h"
#include "WandererProgressSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPowerUpUnlocked, EPowerUp, PowerUp);

/**
 *  The player's progress through the run. It lives on the GameInstance, so it survives the
 *  player character being destroyed and respawned (and level changes, if the zones end up
 *  as separate maps). Each Play-In-Editor session starts fresh.
 */
UCLASS()
class WANDERERSDESCENT_API UWandererProgressSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	/** Null if there's no world or game instance, e.g. in an editor preview. */
	static UWandererProgressSubsystem* Get(const UObject* WorldContextObject);

	UFUNCTION(BlueprintCallable, Category="Progress")
	void UnlockPowerUp(EPowerUp PowerUp);

	UFUNCTION(BlueprintPure, Category="Progress")
	bool IsPowerUpUnlocked(EPowerUp PowerUp) const { return UnlockedPowerUps.Contains(PowerUp); }

	/** Forgets all unlocks. Call before reloading the level for a fresh run. */
	UFUNCTION(BlueprintCallable, Category="Progress")
	void ResetProgress() { UnlockedPowerUps.Reset(); }

	UPROPERTY(BlueprintAssignable, Category="Progress")
	FOnPowerUpUnlocked OnPowerUpUnlocked;

private:

	UPROPERTY()
	TArray<EPowerUp> UnlockedPowerUps;
};
