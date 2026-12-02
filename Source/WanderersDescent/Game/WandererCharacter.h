#pragma once

#include "CoreMinimal.h"
#include "CombatCharacter.h"
#include "WandererAudio.h"
#include "WandererCharacter.generated.h"

class UStaminaComponent;
class UPowerUpComponent;
class UInputAction;
class UAnimMontage;
class UWandererHUD;

/**
 *  The player character. Builds on the template's CombatCharacter (combo/charged attacks,
 *  hit detection, damage, death, respawn) and adds stamina costs, sprint, a dodge with
 *  invincibility frames, and key-bound power-ups (heal, damage buff, shockwave).
 */
UCLASS(abstract)
class WANDERERSDESCENT_API AWandererCharacter : public ACombatCharacter
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaminaComponent> Stamina;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UPowerUpComponent> PowerUps;

protected:

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> DodgeAction;

	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> SprintAction;

	/** Entry i activates PowerUps->PowerUpSlots[i]. */
	UPROPERTY(EditAnywhere, Category="Input")
	TArray<TObjectPtr<UInputAction>> PowerUpActions;

	/** Charged per hit, including each follow-up hit of the combo string. */
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin=0, UIMin=0, UIMax=50))
	float LightAttackStaminaCost = 10.f;

	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin=0, UIMin=0, UIMax=50))
	float HeavyAttackStaminaCost = 25.f;

	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin=0, UIMin=0, UIMax=50))
	float DodgeStaminaCost = 20.f;

	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin=0, UIMin=0, UIMax=50))
	float SprintStaminaPerSecond = 15.f;

	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin=0, UIMin=300, UIMax=1200, Units="cm/s"))
	float SprintSpeed = 650.f;

	UPROPERTY(EditAnywhere, Category="Dodge", meta=(ClampMin=0, UIMin=500, UIMax=3000, Units="cm/s"))
	float DodgeSpeed = 1200.f;

	/** How long the dodge locks out attacking and dodging again. */
	UPROPERTY(EditAnywhere, Category="Dodge", meta=(ClampMin=0, UIMin=0.1, UIMax=1.5, Units="s"))
	float DodgeDuration = 0.5f;

	/** Starts with the dodge; incoming damage is ignored for this long. */
	UPROPERTY(EditAnywhere, Category="Dodge", meta=(ClampMin=0, UIMin=0, UIMax=1, Units="s"))
	float DodgeInvincibilityDuration = 0.3f;

	/** Optional. Without it the dodge is just the launch, with no animation. */
	UPROPERTY(EditAnywhere, Category="Dodge")
	TObjectPtr<UAnimMontage> DodgeMontage;

	/** HP restored by the Heal power-up (MaxHP is 5). */
	UPROPERTY(EditAnywhere, Category="PowerUp|Heal", meta=(ClampMin=0, UIMin=0, UIMax=5))
	float HealAmount = 2.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Damage Buff", meta=(ClampMin=1, UIMin=1, UIMax=4))
	float DamageBuffMultiplier = 2.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Damage Buff", meta=(ClampMin=0, UIMin=1, UIMax=20, Units="s"))
	float DamageBuffDuration = 8.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Shockwave", meta=(ClampMin=0, UIMin=100, UIMax=1000, Units="cm"))
	float ShockwaveRadius = 400.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Shockwave", meta=(ClampMin=0, UIMin=0, UIMax=5))
	float ShockwaveDamage = 1.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Shockwave", meta=(ClampMin=0, UIMin=0, UIMax=3000, Units="cm/s"))
	float ShockwaveKnockbackImpulse = 900.f;

	UPROPERTY(EditAnywhere, Category="PowerUp|Shockwave", meta=(ClampMin=0, UIMin=0, UIMax=2000, Units="cm/s"))
	float ShockwaveLaunchImpulse = 400.f;

	/** Real-time length of the freeze-frame on a hit. 0 turns hit-stop off. */
	UPROPERTY(EditAnywhere, Category="Hit Feel", meta=(ClampMin=0, UIMin=0, UIMax=0.3, Units="s"))
	float HitStopDuration = 0.06f;

	/** Game speed during hit-stop; lower is a harder freeze. */
	UPROPERTY(EditAnywhere, Category="Hit Feel", meta=(ClampMin=0.01, ClampMax=1, UIMin=0.01, UIMax=1))
	float HitStopTimeDilation = 0.05f;

	/** Each attack's whoosh, played when its hit lands (the attack trace). */
	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> SwingSound = WandererAudio::Path(TEXT("SFX_Swing"));

	/** Played on every hit-stop: when the player lands a hit and when they take one. */
	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> ImpactSound = WandererAudio::Path(TEXT("SFX_Impact"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> HurtSound = WandererAudio::Path(TEXT("SFX_Hurt"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> DodgeSound = WandererAudio::Path(TEXT("SFX_Dodge"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> HealSound = WandererAudio::Path(TEXT("SFX_Heal"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> DamageBuffSound = WandererAudio::Path(TEXT("SFX_DamageBuff"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> ShockwaveSound = WandererAudio::Path(TEXT("SFX_Shockwave"));

	UPROPERTY(EditAnywhere, Category="Sound")
	TSoftObjectPtr<USoundBase> DeathSound = WandererAudio::Path(TEXT("SFX_PlayerDeath"));

	UPROPERTY(EditAnywhere, Category="Sound", meta=(ClampMin=0, UIMin=0, UIMax=2))
	float SoundVolume = 0.8f;

	/** Created when a player takes control of this character, and removed when it's destroyed. */
	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<UWandererHUD> HUDClass;

	/** Prints combat events and stamina on screen. Handy for debugging; the HUD covers it otherwise. */
	UPROPERTY(EditAnywhere, Category="Debug")
	bool bShowDebugMessages = true;

public:

	AWandererCharacter();

	virtual void Tick(float DeltaSeconds) override;

	virtual void DoComboAttackStart() override;
	virtual void DoChargedAttackStart() override;
	virtual void CheckCombo() override;
	virtual void DoAttackTrace(FName DamageSourceBone) override;
	virtual void HandleDeath() override;

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoDodge();

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintStart();

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoSprintEnd();

	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoActivatePowerUp(int32 SlotIndex);

	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Briefly slows the whole game for impact. Runs automatically when the player is hit;
	 *  call it from the Blueprint's DealtDamage event for hits the player lands. */
	UFUNCTION(BlueprintCallable, Category="Hit Feel")
	void HitStop();

	/** The template leaves this as a stub; used by the Heal power-up. */
	virtual void ApplyHealing(float Healing, AActor* Healer) override;

	UFUNCTION(BlueprintPure, Category="PowerUp")
	bool IsDamageBuffActive() const;

	UFUNCTION(BlueprintPure, Category="Dodge")
	bool IsInvincible() const { return bIsInvincible; }

	UFUNCTION(BlueprintPure, Category="Movement")
	bool IsSprinting() const { return bIsSprinting; }

	/** Current HP as a fraction of MaxHP (0-1). */
	UFUNCTION(BlueprintPure, Category="Damage")
	float GetHealthPercent() const { return MaxHP > 0.f ? FMath::Max(CurrentHP, 0.f) / MaxHP : 0.f; }

	UStaminaComponent* GetStaminaComponent() const { return Stamina; }
	UPowerUpComponent* GetPowerUpComponent() const { return PowerUps; }

protected:

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

private:

	/** Fresh attacks are charged here, since the template can also start them from a buffered input. */
	UFUNCTION()
	void HandleMontageStarted(UAnimMontage* Montage);

	void EndDodge();
	void EndInvincibility();
	void StartDamageBuff();
	void EndDamageBuff();
	void EndHitStop();
	void DoShockwave();
	void PlaySfx(const TSoftObjectPtr<USoundBase>& Sound, float Pitch = 1.f) const;
	void DebugMessage(const FString& Message) const;

	bool bIsSprinting = false;
	bool bIsDodging = false;
	bool bIsInvincible = false;
	float WalkSpeed = 0.f;
	float BaseMeleeDamage = 0.f;

	FTimerHandle DodgeTimer;
	FTimerHandle InvincibilityTimer;
	FTimerHandle DamageBuffTimer;
	FTimerHandle HitStopTimer;

	UPROPERTY()
	TObjectPtr<UWandererHUD> HUD;
};
