#pragma once

#include "CoreMinimal.h"
#include "CombatEnemy.h"
#include "BossCharacter.generated.h"

class UUserWidget;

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

	virtual float TakeDamage(float Damage, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void HandleDeath() override;

protected:

	UFUNCTION(BlueprintNativeEvent, Category="Boss")
	void OnEnterPhase(EBossPhase NewPhase);
	virtual void OnEnterPhase_Implementation(EBossPhase NewPhase);
};
