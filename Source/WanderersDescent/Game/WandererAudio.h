#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundBase.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

/**
 *  Sounds live in /Game/Wanderer/Audio and are imported (and named) by Scripts/import_audio.py.
 *  Sound slots default to those paths, so an imported file is picked up with no Blueprint edits,
 *  and a missing one is simply silent. The folder is always cooked (DefaultGame.ini), because
 *  these soft references alone wouldn't pull the files into a packaged build.
 */
namespace WandererAudio
{
	inline TSoftObjectPtr<USoundBase> Path(const TCHAR* AssetName)
	{
		return TSoftObjectPtr<USoundBase>(FSoftObjectPath(FString::Printf(TEXT("/Game/Wanderer/Audio/%s.%s"), AssetName, AssetName)));
	}

	/** Plays a one-shot in the world. Does nothing if the sound isn't imported. */
	inline void PlayAt(const UObject* WorldContext, const TSoftObjectPtr<USoundBase>& Sound, const FVector& Location, float Volume = 1.f, float Pitch = 1.f)
	{
		if (USoundBase* Loaded = Sound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(WorldContext, Loaded, Location, Volume, Pitch);
		}
	}

	/** Starts a non-positional sound (music, stingers), optionally fading in. Returns null if not imported. */
	inline UAudioComponent* Play2D(const UObject* WorldContext, const TSoftObjectPtr<USoundBase>& Sound, float Volume = 1.f, float FadeInSeconds = 0.f)
	{
		USoundBase* Loaded = Sound.LoadSynchronous();
		UAudioComponent* Component = Loaded ? UGameplayStatics::CreateSound2D(WorldContext, Loaded, Volume) : nullptr;
		if (Component)
		{
			Component->FadeIn(FadeInSeconds, Volume);
		}
		return Component;
	}
}
