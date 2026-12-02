#include "PowerUpPickup.h"
#include "WandererCharacter.h"
#include "WandererProgressSubsystem.h"
#include "WanderersDescent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Engine.h"
#include "UObject/ConstructorHelpers.h"

APowerUpPickup::APowerUpPickup()
{
	PrimaryActorTick.bCanEverTick = false;

	Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Trigger"));
	Trigger->InitSphereRadius(100.f);
	Trigger->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Trigger;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Trigger);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeScale3D(FVector(0.5f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		Mesh->SetStaticMesh(SphereMesh.Object);
	}

	Rotation = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("Rotation"));
	Rotation->RotationRate = FRotator(0.f, 90.f, 0.f);
}

void APowerUpPickup::BeginPlay()
{
	Super::BeginPlay();

	// Already collected earlier in the run, e.g. the player is revisiting the zone.
	const UWandererProgressSubsystem* Progress = UWandererProgressSubsystem::Get(this);
	if (Progress && Progress->IsPowerUpUnlocked(PowerUp))
	{
		Destroy();
		return;
	}

	Trigger->OnComponentBeginOverlap.AddDynamic(this, &APowerUpPickup::HandleOverlap);
}

void APowerUpPickup::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AWandererCharacter* Collector = Cast<AWandererCharacter>(OtherActor);
	UWandererProgressSubsystem* Progress = UWandererProgressSubsystem::Get(this);
	if (!Collector || !Progress)
	{
		return;
	}

	Progress->UnlockPowerUp(PowerUp);

	if (GEngine)
	{
		const FString Message = FString::Printf(TEXT("Unlocked power-up: %s"), *UEnum::GetDisplayValueAsText(PowerUp).ToString());
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Yellow, Message);
	}

	WandererAudio::PlayAt(this, PickupSound, GetActorLocation());
	OnCollected(Collector);
	Destroy();
}
