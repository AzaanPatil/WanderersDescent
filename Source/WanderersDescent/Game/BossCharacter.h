#pragma once

#include "CoreMinimal.h"
#include "CombatEnemy.h"
#include "WandererAudio.h"
#include "BossCharacter.generated.h"

class UUserWidget;
class UAudioComponent;

UENUM(BlueprintType)
enum class EBossPhase : uint8
{
	Phase1,
	Phase2,
	Phase3
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBossPhaseChanged, EBossPhase, NewPhase);

/**
 *  The Soul Valley boss. Uses the template enemy's StateTree AI, attacks and life bar, and
 *  advances through phases as its health crosses the thresholds below. In phase 2 its hits
 *  knock the player much harder, enough to throw them off the arena's cliff edge. Killing it,
 *  in combat or by knocking it into the abyss, shows the victory screen.
 *  Blueprint overrides of OnEnterPhase should call the parent to keep the knockback change.
 */
UCLASS(abstract)
class WANDERERSDESCENT_API ABossCharacter : public ACombatEnemy
{
	GENERATED_BODY()

public:

	ABossCharacter();

	/** Fraction of max HP (0-1) at or below which phase 2 starts. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boss", meta=(ClampMin=0, ClampMax=1))
	float Phase2HealthThreshold = 0.5f;

	/** Fraction of max HP (0-1) at or below which phase 3 starts. 0 means the fight has only 2 phases. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boss", meta=(ClampMin=0, ClampMax=1))
	float Phase3HealthThreshold = 0.f;

	/** Replaces MeleeKnockbackImpulse from phase 2 on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boss|Phase 2", meta=(ClampMin=0, UIMin=0, UIMax=3000, Units="cm/s"))
	float Phase2KnockbackImpulse = 1200.f;

	/** Replaces MeleeLaunchImpulse from phase 2 on. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Boss|Phase 2", meta=(ClampMin=0, UIMin=0, UIMax=2000, Units="cm/s"))
	float Phase2LaunchImpulse = 500.f;

	/** Shown when the boss dies. Leave empty to skip the victory screen. */
	UPROPERTY(EditAnywhere, Category="Boss|Victory")
	TSubclassOf<UUserWidget> VictoryWidgetClass;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Boss")
	EBossPhase CurrentPhase = EBossPhase::Phase1;

	UPROPERTY(BlueprintAssignable, Category="Boss")
	FOnBossPhaseChanged OnBossPhaseChanged;

	/** Played as each attack lands (its attack trace). */
	UPROPERTY(EditAnywhere, Category="Boss|Sound")
	TSoftObjectPtr<USoundBase> AttackSound = WandererAudio::Path(TEXT("SFX_BossAttack"));

	/** Played when the fight starts and when a new phase begins. */
	UPROPERTY(EditAnywhere, Category="Boss|Sound")
	TSoftObjectPtr<USoundBase> RoarSound = WandererAudio::Path(TEXT("SFX_BossRoar"));

	UPROPERTY(EditAnywhere, Category="Boss|Sound")
	TSoftObjectPtr<USoundBase> DeathSound = WandererAudio::Path(TEXT("SFX_BossDeath"));

	/** Replaces the level's music (Ambient Sounds tagged "Music") once the player comes near. */
	UPROPERTY(EditAnywhere, Category="Boss|Sound")
	TSoftObjectPtr<USoundBase> BossMusic = WandererAudio::Path(TEXT("MUS_Boss"));

	/** One-shot played when the boss dies, as the boss music fades out. */
	UPROPERTY(EditAnywhere, Category="Boss|Sound")
	TSoftObjectPtr<USoundBase> VictoryMusic = WandererAudio::Path(TEXT("MUS_Victory"));

	/** How close the player has to be for the fight (roar and boss music) to start. */
	UPROPERTY(EditAnywhere, Category="Boss|Sound", meta=(ClampMin=0, Units="cm"))
	float FightStartRadius = 3000.f;

	UPROPERTY(EditAnywhere, Category="Boss|Sound", meta=(ClampMin=0, UIMin=0, UIMax=2))
	float SoundVolume = 1.f;

	UPROPERTY(EditAnywhere, Category="Boss|Sound", meta=(ClampMin=0, UIMin=0, UIMax=2))
	float MusicVolume = 0.5f;

	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void HandleDeath() override;

	virtual void DoAttackTrace(FName DamageSourceBone) override;

	virtual void Tick(float DeltaSeconds) override;

	virtual void FellOutOfWorld(const class UDamageType& DamageType) override;

	/** Falling this far below where the boss spawned counts as a ring-out kill. */
	UPROPERTY(EditAnywhere, Category="Boss|Victory", meta=(ClampMin=100, Units="cm"))
	float RingOutDepth = 1000.f;

protected:

	virtual void BeginPlay() override;

	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Kills the boss (death, music and victory screen) after a ring-out. Runs once. */
	void KillByRingOut();

	float RingOutZ = -UE_BIG_NUMBER;

	/** Fades out the level music, then starts the boss music and roars. Runs once. */
	void StartFight();

	bool bFightStarted = false;

	UPROPERTY()
	TObjectPtr<UAudioComponent> BossMusicComponent;


	UFUNCTION(BlueprintNativeEvent, Category="Boss")
	void OnEnterPhase(EBossPhase NewPhase);
	virtual void OnEnterPhase_Implementation(EBossPhase NewPhase);
};
