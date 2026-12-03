#include "BossCharacter.h"
#include "WanderersDescent.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Sound/AmbientSound.h"
#include "Components/AudioComponent.h"

ABossCharacter::ABossCharacter()
{
	MaxHP = 30.f;
}

void ABossCharacter::BeginPlay()
{
	Super::BeginPlay();

	RingOutZ = GetActorLocation().Z - RingOutDepth;
}

void ABossCharacter::KillByRingOut()
{
	if (CurrentHP <= 0.f)
	{
		return;
	}

	UE_LOG(LogWanderersDescent, Log, TEXT("%s rung out"), *GetName());
	CurrentHP = 0.f;
	HandleDeath();
}

void ABossCharacter::FellOutOfWorld(const UDamageType& DamageType)
{
	// Below Kill Z the engine destroys the actor without a death, so count it first.
	KillByRingOut();
	Super::FellOutOfWorld(DamageType);
}

void ABossCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CurrentHP <= 0.f)
	{
		return;
	}

	// Knocked off the arena: don't wait to reach the lava or Kill Z.
	if (GetActorLocation().Z < RingOutZ)
	{
		KillByRingOut();
		return;
	}

	if (bFightStarted)
	{
		return;
	}

	const APawn* Player = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	if (Player && FVector::Dist(Player->GetActorLocation(), GetActorLocation()) <= FightStartRadius)
	{
		StartFight();
	}
}

void ABossCharacter::StartFight()
{
	bFightStarted = true;

	for (TActorIterator<AAmbientSound> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Music")) && It->GetAudioComponent())
		{
			It->GetAudioComponent()->FadeOut(2.f, 0.f);
		}
	}

	BossMusicComponent = WandererAudio::Play2D(this, BossMusic, MusicVolume, 2.f);
	WandererAudio::PlayAt(this, RoarSound, GetActorLocation(), SoundVolume);
}

void ABossCharacter::DoAttackTrace(FName DamageSourceBone)
{
	WandererAudio::PlayAt(this, AttackSound, GetActorLocation(), SoundVolume, FMath::FRandRange(0.9f, 1.05f));
	Super::DoAttackTrace(DamageSourceBone);
}

void ABossCharacter::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (BossMusicComponent)
	{
		BossMusicComponent->Stop();
		BossMusicComponent = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}

float ABossCharacter::TakeDamage(float Damage, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);

	if (ActualDamage <= 0.f || CurrentHP <= 0.f)
	{
		return ActualDamage;
	}

	const float HealthFraction = CurrentHP / MaxHP;

	EBossPhase NewPhase = EBossPhase::Phase1;
	if (HealthFraction <= Phase3HealthThreshold)
	{
		NewPhase = EBossPhase::Phase3;
	}
	else if (HealthFraction <= Phase2HealthThreshold)
	{
		NewPhase = EBossPhase::Phase2;
	}

	// Phases only ever advance, even if the boss is healed back above a threshold.
	if (NewPhase > CurrentPhase)
	{
		CurrentPhase = NewPhase;
		UE_LOG(LogWanderersDescent, Log, TEXT("%s entered phase %d"), *GetName(), static_cast<int32>(NewPhase) + 1);
		OnEnterPhase(NewPhase);
		OnBossPhaseChanged.Broadcast(NewPhase);
	}

	return ActualDamage;
}

void ABossCharacter::OnEnterPhase_Implementation(EBossPhase NewPhase)
{
	if (NewPhase >= EBossPhase::Phase2)
	{
		MeleeKnockbackImpulse = Phase2KnockbackImpulse;
		MeleeLaunchImpulse = Phase2LaunchImpulse;
	}

	WandererAudio::PlayAt(this, RoarSound, GetActorLocation(), SoundVolume, 0.85f);
}

void ABossCharacter::HandleDeath()
{
	Super::HandleDeath();

	UE_LOG(LogWanderersDescent, Log, TEXT("%s defeated"), *GetName());

	WandererAudio::PlayAt(this, DeathSound, GetActorLocation(), SoundVolume);
	if (BossMusicComponent)
	{
		BossMusicComponent->FadeOut(1.5f, 0.f);
	}
	WandererAudio::Play2D(this, VictoryMusic, MusicVolume);

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (!VictoryWidgetClass || !PlayerController)
	{
		return;
	}

	if (UUserWidget* VictoryWidget = CreateWidget<UUserWidget>(PlayerController, VictoryWidgetClass))
	{
		VictoryWidget->AddToViewport();

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(VictoryWidget->TakeWidget());
		PlayerController->SetInputMode(InputMode);
		PlayerController->SetShowMouseCursor(true);
	}
}
