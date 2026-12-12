#pragma once

#include "CoreMinimal.h"

class UAudioComponent;
class USoundBase;

/** Player options. Saved to GameUserSettings.ini, so they survive a restart and the next session. */
struct FPurgatorySettings
{
	float MasterVolume = 0.8f;
	float MusicVolume = 0.7f;
	float EffectsVolume = 0.9f;
	int32 SnapTurnDegrees = 30;
	bool bHaptics = true;
	/** 0 slow, 1 normal, 2 fast, 3 instant. */
	int32 TextSpeed = 1;
	/** Index into the game-speed options (0.75x .. 2x); 1 is normal speed. */
	int32 GameSpeedIndex = 1;

	static FPurgatorySettings& Get();
	void Save() const;

	float MusicGain() const { return MasterVolume * MusicVolume; }
	float EffectsGain() const { return MasterVolume * EffectsVolume; }
	/** Typewriter speed for the panels; 0 means show text instantly. */
	float CharsPerSecond() const;
	FString TextSpeedName() const;
	/** Multiplier for the whole world: soul movement, departures, pauses between souls, typewriter. */
	float GameSpeed() const;
	FString GameSpeedName() const;
	void CycleGameSpeed();

	void CycleSnapTurn();
	void CycleTextSpeed();
	static float StepVolume(float Volume, int32 Direction, bool bWrap);

private:
	void Load();
};

/** Frame index while the cinematic is saving frames to disk (-PurgCapture); -1 otherwise. Sounds log it. */
extern PURGATORY_API int32 GPurgatoryMovieFrame;

enum class EPurgSound : uint8 { Click, Hover, Heaven, Hell, Gate, Soul };

namespace PurgatoryAudio
{
	USoundBase* GetSound(EPurgSound Sound);

	/** Fire-and-forget 2D effect at the player's effects volume. UI sounds keep playing while the game is paused. */
	void Play(const UObject* WorldContext, EPurgSound Sound, float Volume = 1.f, bool bUISound = false);

	/** The looping ambience bed, faded in. Keeps playing in the settings menu so volume changes can be heard. */
	UAudioComponent* StartAmbience(UObject* WorldContext);
}
