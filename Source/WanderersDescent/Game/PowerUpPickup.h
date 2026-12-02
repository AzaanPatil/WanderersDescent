#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PowerUpComponent.h"
#include "WandererAudio.h"
#include "PowerUpPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URotatingMovementComponent;
class AWandererCharacter;

/**
 *  Placed at the end of a zone. Walking into it unlocks its power-up for the rest of the run.
 *  Works as-is when dragged into a level (a spinning sphere); make a Blueprint child for a
 *  proper mesh, VFX and sound.
 */
UCLASS()
class WANDERERSDESCENT_API APowerUpPickup : public AActor
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<USphereComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, Category="Components")
	TObjectPtr<URotatingMovementComponent> Rotation;

public:

	APowerUpPickup();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PowerUp")
	EPowerUp PowerUp = EPowerUp::Heal;

	UPROPERTY(EditAnywhere, Category="PowerUp")
	TSoftObjectPtr<USoundBase> PickupSound = WandererAudio::Path(TEXT("SFX_Pickup"));

protected:

	virtual void BeginPlay() override;

	/** Runs just before the pickup is destroyed; spawn VFX and sound here. */
	UFUNCTION(BlueprintImplementableEvent, Category="PowerUp")
	void OnCollected(AWandererCharacter* Collector);

private:

	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
