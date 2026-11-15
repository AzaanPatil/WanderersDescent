#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PowerUpComponent.generated.h"

UENUM(BlueprintType)
enum class EPowerUp : uint8
{
	None,
	Heal,
	DamageBuff	UMETA(DisplayName="Damage Buff"),
	Shockwave
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPowerUpActivated, EPowerUp, PowerUp);

/**
 *  Combat power-ups bound to an array of keys, sharing one cooldown between activations.
 *  A power-up can only be used once it's unlocked (see UWandererProgressSubsystem); the
 *  effects themselves are applied by the owning character. OnPowerUpActivated is there
 *  for Blueprint VFX and sound.
 */
UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class WANDERERSDESCENT_API UPowerUpComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPowerUpComponent();

	/** One entry per key, matched by index to the character's PowerUpActions. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PowerUp")
	TArray<EPowerUp> PowerUpSlots;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PowerUp", meta=(ClampMin=0, UIMin=0, UIMax=30, Units="s"))
	float CooldownDuration = 10.f;

	/** Treats every power-up as unlocked, for testing without pickups. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PowerUp|Debug")
	bool bUnlockAllForTesting = false;

	UPROPERTY(BlueprintAssignable, Category="PowerUp")
	FOnPowerUpActivated OnPowerUpActivated;

	/** Starts the cooldown and returns true if the slot holds an unlocked power-up and nothing is cooling down. */
	UFUNCTION(BlueprintCallable, Category="PowerUp")
	bool TryActivate(int32 SlotIndex);

	/** None for an empty or out-of-range slot. */
	UFUNCTION(BlueprintPure, Category="PowerUp")
	EPowerUp GetPowerUpInSlot(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category="PowerUp")
	bool IsUnlocked(EPowerUp PowerUp) const;

	UFUNCTION(BlueprintPure, Category="PowerUp")
	bool IsOnCooldown() const;

	UFUNCTION(BlueprintPure, Category="PowerUp")
	float GetCooldownRemaining() const;

private:
	FTimerHandle CooldownTimer;
};
