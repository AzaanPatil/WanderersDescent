#include "WandererCharacter.h"
#include "StaminaComponent.h"
#include "PowerUpComponent.h"
#include "WandererHUD.h"
#include "WanderersDescent.h"
#include "CombatDamageable.h"
#include "CombatLifeBar.h"
#include "EnhancedInputComponent.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"

AWandererCharacter::AWandererCharacter()
{
	Stamina = CreateDefaultSubobject<UStaminaComponent>(TEXT("Stamina"));
	PowerUps = CreateDefaultSubobject<UPowerUpComponent>(TEXT("PowerUps"));
}

void AWandererCharacter::BeginPlay()
{
	Super::BeginPlay();

	WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	BaseMeleeDamage = MeleeDamage;

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->OnMontageStarted.AddDynamic(this, &AWandererCharacter::HandleMontageStarted);
	}
}

void AWandererCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(DodgeTimer);
	GetWorld()->GetTimerManager().ClearTimer(InvincibilityTimer);
	GetWorld()->GetTimerManager().ClearTimer(DamageBuffTimer);

	// Don't leave the whole game in slow motion if we're destroyed mid hit-stop.
	if (GetWorld()->GetTimerManager().IsTimerActive(HitStopTimer))
	{
		GetWorld()->GetTimerManager().ClearTimer(HitStopTimer);
		EndHitStop();
	}

	// The respawned character creates its own HUD.
	if (HUD)
	{
		HUD->RemoveFromParent();
		HUD = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

void AWandererCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	// Not in BeginPlay: a respawned character is only possessed after it has spawned.
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !PlayerController->IsLocalController())
	{
		return;
	}

	// The title and victory screens switch to UI input with a cursor, and that setting
	// outlives the level they open, so hand the mouse back to the game here.
	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->SetShowMouseCursor(false);

	if (!HUD && HUDClass)
	{
		HUD = CreateWidget<UWandererHUD>(PlayerController, HUDClass);
		if (HUD)
		{
			HUD->AddToViewport();
		}
	}
}

void AWandererCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	if (DodgeAction)
	{
		EnhancedInput->BindAction(DodgeAction, ETriggerEvent::Started, this, &AWandererCharacter::DoDodge);
	}

	if (SprintAction)
	{
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AWandererCharacter::DoSprintStart);
		EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AWandererCharacter::DoSprintEnd);
	}

	for (int32 SlotIndex = 0; SlotIndex < PowerUpActions.Num(); ++SlotIndex)
	{
		if (PowerUpActions[SlotIndex])
		{
			EnhancedInput->BindAction(PowerUpActions[SlotIndex], ETriggerEvent::Started, this, &AWandererCharacter::DoActivatePowerUp, SlotIndex);
		}
	}
}

void AWandererCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bIsMovingOnGround = GetVelocity().SizeSquared2D() > 1.f && !GetCharacterMovement()->IsFalling();
	if (bIsSprinting && bIsMovingOnGround && !Stamina->TrySpend(SprintStaminaPerSecond * DeltaSeconds))
	{
		DoSprintEnd();
		DebugMessage(TEXT("Sprint stopped: out of stamina"));
	}
}

void AWandererCharacter::DoComboAttackStart()
{
	if (bIsDodging)
	{
		return;
	}

	if (!Stamina->CanAfford(LightAttackStaminaCost))
	{
		DebugMessage(TEXT("Light attack blocked: not enough stamina"));
		return;
	}

	Super::DoComboAttackStart();
}

void AWandererCharacter::DoChargedAttackStart()
{
	if (bIsDodging)
	{
		return;
	}

	if (!Stamina->CanAfford(HeavyAttackStaminaCost))
	{
		DebugMessage(TEXT("Heavy attack blocked: not enough stamina"));
		return;
	}

	Super::DoChargedAttackStart();
}

void AWandererCharacter::CheckCombo()
{
	// Mirrors the condition ACombatCharacter::CheckCombo uses to continue the string.
	const bool bWantsNextHit = bIsAttacking && !bIsChargingAttack
		&& GetWorld()->GetTimeSeconds() - CachedAttackInputTime <= ComboInputCacheTimeTolerance;

	if (bWantsNextHit && !Stamina->CanAfford(LightAttackStaminaCost))
	{
		// Drop the buffered input so the combo ends here instead of continuing for free.
		CachedAttackInputTime = 0.f;
		DebugMessage(TEXT("Combo ended: not enough stamina"));
	}

	const int32 PreviousComboCount = ComboCount;
	Super::CheckCombo();

	if (ComboCount > PreviousComboCount && ComboCount < ComboSectionNames.Num())
	{
		Stamina->TrySpend(LightAttackStaminaCost);
		DebugMessage(FString::Printf(TEXT("Combo hit %d"), ComboCount + 1));
	}
}

void AWandererCharacter::DoAttackTrace(FName DamageSourceBone)
{
	// The trace fires at the moment each swing connects, for both combo and charged attacks.
	const bool bHeavy = ChargedAttackMontage && GetCurrentMontage() == ChargedAttackMontage;
	PlaySfx(SwingSound, bHeavy ? 0.8f : FMath::FRandRange(0.95f, 1.1f));

	Super::DoAttackTrace(DamageSourceBone);
}

void AWandererCharacter::HandleDeath()
{
	Super::HandleDeath();
	PlaySfx(DeathSound);
}

void AWandererCharacter::HandleMontageStarted(UAnimMontage* Montage)
{
	if (Montage == ComboAttackMontage)
	{
		Stamina->TrySpend(LightAttackStaminaCost);
		DebugMessage(TEXT("Light attack"));
	}
	else if (Montage == ChargedAttackMontage)
	{
		Stamina->TrySpend(HeavyAttackStaminaCost);
		DebugMessage(TEXT("Heavy attack"));
	}
}

void AWandererCharacter::DoDodge()
{
	if (bIsDodging || bIsAttacking || CurrentHP <= 0.f || GetCharacterMovement()->IsFalling())
	{
		return;
	}

	if (!Stamina->TrySpend(DodgeStaminaCost))
	{
		DebugMessage(TEXT("Dodge blocked: not enough stamina"));
		return;
	}

	// A montage with root motion moves the character itself, along the way it faces.
	const bool bMontageMovesCharacter = DodgeMontage && DodgeMontage->HasRootMotion();

	// Dodge the way the player is steering. With no input, hop backwards, or roll forward
	// when the animation does the moving.
	FVector Direction = GetLastMovementInputVector().GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = bMontageMovesCharacter ? GetActorForwardVector() : -GetActorForwardVector();
	}
	else
	{
		SetActorRotation(Direction.Rotation());
	}

	if (!bMontageMovesCharacter)
	{
		LaunchCharacter(Direction * DodgeSpeed, true, false);
	}

	if (DodgeMontage)
	{
		PlayAnimMontage(DodgeMontage);
	}
	PlaySfx(DodgeSound);

	bIsDodging = true;
	bIsInvincible = true;

	FTimerManager& TimerManager = GetWorld()->GetTimerManager();
	TimerManager.SetTimer(DodgeTimer, this, &AWandererCharacter::EndDodge, DodgeDuration, false);
	TimerManager.SetTimer(InvincibilityTimer, this, &AWandererCharacter::EndInvincibility, DodgeInvincibilityDuration, false);

	DebugMessage(TEXT("Dodge"));
}

void AWandererCharacter::EndDodge()
{
	bIsDodging = false;
}

void AWandererCharacter::EndInvincibility()
{
	bIsInvincible = false;
}

void AWandererCharacter::DoSprintStart()
{
	bIsSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AWandererCharacter::DoSprintEnd()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AWandererCharacter::DoActivatePowerUp(int32 SlotIndex)
{
	if (CurrentHP <= 0.f)
	{
		return;
	}

	const EPowerUp PowerUp = PowerUps->GetPowerUpInSlot(SlotIndex);
	const FString Label = FString::Printf(TEXT("Power-up %d (%s)"), SlotIndex + 1, *UEnum::GetDisplayValueAsText(PowerUp).ToString());

	if (PowerUp == EPowerUp::None)
	{
		DebugMessage(FString::Printf(TEXT("Power-up %d: no power-up in this slot"), SlotIndex + 1));
		return;
	}

	if (!PowerUps->IsUnlocked(PowerUp))
	{
		DebugMessage(Label + TEXT(": not unlocked yet"));
		return;
	}

	// Don't burn the cooldown on a heal that would do nothing.
	if (PowerUp == EPowerUp::Heal && CurrentHP >= MaxHP)
	{
		DebugMessage(Label + TEXT(": already at full health"));
		return;
	}

	if (!PowerUps->TryActivate(SlotIndex))
	{
		DebugMessage(FString::Printf(TEXT("%s: on cooldown (%.1fs)"), *Label, PowerUps->GetCooldownRemaining()));
		return;
	}

	switch (PowerUp)
	{
	case EPowerUp::Heal:
		ApplyHealing(HealAmount, this);
		PlaySfx(HealSound);
		break;
	case EPowerUp::DamageBuff:
		StartDamageBuff();
		PlaySfx(DamageBuffSound);
		break;
	case EPowerUp::Shockwave:
		DoShockwave();
		PlaySfx(ShockwaveSound);
		break;
	default:
		break;
	}

	DebugMessage(Label);
}

void AWandererCharacter::ApplyHealing(float Healing, AActor* Healer)
{
	if (CurrentHP <= 0.f)
	{
		return;
	}

	CurrentHP = FMath::Min(CurrentHP + Healing, MaxHP);
	LifeBarWidget->SetLifePercentage(CurrentHP / MaxHP);
}

void AWandererCharacter::StartDamageBuff()
{
	MeleeDamage = BaseMeleeDamage * DamageBuffMultiplier;
	GetWorld()->GetTimerManager().SetTimer(DamageBuffTimer, this, &AWandererCharacter::EndDamageBuff, DamageBuffDuration, false);
}

void AWandererCharacter::EndDamageBuff()
{
	MeleeDamage = BaseMeleeDamage;
	DebugMessage(TEXT("Damage buff ended"));
}

bool AWandererCharacter::IsDamageBuffActive() const
{
	return GetWorld()->GetTimerManager().IsTimerActive(DamageBuffTimer);
}

void AWandererCharacter::DoShockwave()
{
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);

	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(ShockwaveRadius), QueryParams);

	// An actor can overlap through several components; hit each one once.
	TSet<AActor*> HitActors;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		if (!Target || HitActors.Contains(Target))
		{
			continue;
		}
		HitActors.Add(Target);

		if (ICombatDamageable* Damageable = Cast<ICombatDamageable>(Target))
		{
			const FVector Away = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
			const FVector Impulse = (Away * ShockwaveKnockbackImpulse) + (FVector::UpVector * ShockwaveLaunchImpulse);
			Damageable->ApplyDamage(ShockwaveDamage, this, Target->GetActorLocation(), Impulse);
		}
	}
}

float AWandererCharacter::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsInvincible)
	{
		DebugMessage(TEXT("Hit avoided (i-frames)"));
		return 0.f;
	}

	const float ActualDamage = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage > 0.f)
	{
		PlaySfx(HurtSound);
		HitStop();
	}
	return ActualDamage;
}

void AWandererCharacter::HitStop()
{
	// Every hit-stop is an impact: one the player landed (via the Blueprint's DealtDamage) or took.
	PlaySfx(ImpactSound, FMath::FRandRange(0.9f, 1.1f));

	if (HitStopDuration <= 0.f)
	{
		return;
	}

	UGameplayStatics::SetGlobalTimeDilation(this, HitStopTimeDilation);

	// Timers run on slowed-down game time, so scale the delay to last HitStopDuration in real time.
	GetWorld()->GetTimerManager().SetTimer(HitStopTimer, this, &AWandererCharacter::EndHitStop,
		HitStopDuration * HitStopTimeDilation, false);
}

void AWandererCharacter::EndHitStop()
{
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
}

void AWandererCharacter::PlaySfx(const TSoftObjectPtr<USoundBase>& Sound, float Pitch) const
{
	WandererAudio::PlayAt(this, Sound, GetActorLocation(), SoundVolume, Pitch);
}

void AWandererCharacter::DebugMessage(const FString& Message) const
{
	if (!bShowDebugMessages)
	{
		return;
	}

	const FString FullMessage = FString::Printf(TEXT("%s  [stamina %.0f]"), *Message, Stamina->CurrentStamina);
	UE_LOG(LogWanderersDescent, Log, TEXT("%s"), *FullMessage);

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Cyan, FullMessage);
	}
}
