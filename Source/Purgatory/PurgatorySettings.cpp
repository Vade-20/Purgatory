#include "PurgatorySettings.h"

#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundBase.h"

namespace
{
	const TCHAR* Section = TEXT("Purgatory.Settings");
	const int32 SnapOptions[] = { 15, 30, 45, 60 };
	const float SpeedOptions[] = { 0.75f, 1.f, 1.25f, 1.5f, 2.f };
	const TCHAR* SpeedNames[] = { TEXT("0.75x"), TEXT("1x"), TEXT("1.25x"), TEXT("1.5x"), TEXT("2x") };
}

FPurgatorySettings& FPurgatorySettings::Get()
{
	static FPurgatorySettings Instance;
	static bool bLoaded = false;
	if (!bLoaded)
	{
		bLoaded = true;
		Instance.Load();
	}
	return Instance;
}

void FPurgatorySettings::Load()
{
	if (!GConfig)
	{
		return;
	}
	GConfig->GetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->GetFloat(Section, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
	GConfig->GetFloat(Section, TEXT("EffectsVolume"), EffectsVolume, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("SnapTurnDegrees"), SnapTurnDegrees, GGameUserSettingsIni);
	GConfig->GetBool(Section, TEXT("Haptics"), bHaptics, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("TextSpeed"), TextSpeed, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("GameSpeed"), GameSpeedIndex, GGameUserSettingsIni);

	MasterVolume = FMath::Clamp(MasterVolume, 0.f, 1.f);
	MusicVolume = FMath::Clamp(MusicVolume, 0.f, 1.f);
	EffectsVolume = FMath::Clamp(EffectsVolume, 0.f, 1.f);
	SnapTurnDegrees = FMath::Clamp(SnapTurnDegrees, 15, 90);
	TextSpeed = FMath::Clamp(TextSpeed, 0, 3);
	GameSpeedIndex = FMath::Clamp(GameSpeedIndex, 0, (int32)UE_ARRAY_COUNT(SpeedOptions) - 1);
}

void FPurgatorySettings::Save() const
{
	if (!GConfig)
	{
		return;
	}
	GConfig->SetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->SetFloat(Section, TEXT("MusicVolume"), MusicVolume, GGameUserSettingsIni);
	GConfig->SetFloat(Section, TEXT("EffectsVolume"), EffectsVolume, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("SnapTurnDegrees"), SnapTurnDegrees, GGameUserSettingsIni);
	GConfig->SetBool(Section, TEXT("Haptics"), bHaptics, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("TextSpeed"), TextSpeed, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("GameSpeed"), GameSpeedIndex, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

float FPurgatorySettings::CharsPerSecond() const
{
	switch (TextSpeed)
	{
	case 0: return 30.f;
	case 2: return 120.f;
	case 3: return 0.f;
	default: return 60.f;
	}
}

FString FPurgatorySettings::TextSpeedName() const
{
	switch (TextSpeed)
	{
	case 0: return TEXT("SLOW");
	case 2: return TEXT("FAST");
	case 3: return TEXT("INSTANT");
	default: return TEXT("NORMAL");
	}
}

float FPurgatorySettings::GameSpeed() const
{
	return SpeedOptions[FMath::Clamp(GameSpeedIndex, 0, (int32)UE_ARRAY_COUNT(SpeedOptions) - 1)];
}

FString FPurgatorySettings::GameSpeedName() const
{
	return SpeedNames[FMath::Clamp(GameSpeedIndex, 0, (int32)UE_ARRAY_COUNT(SpeedNames) - 1)];
}

void FPurgatorySettings::CycleGameSpeed()
{
	GameSpeedIndex = (GameSpeedIndex + 1) % UE_ARRAY_COUNT(SpeedOptions);
}

void FPurgatorySettings::CycleSnapTurn()
{
	int32 Next = SnapOptions[0];
	for (int32 i = 0; i < UE_ARRAY_COUNT(SnapOptions); ++i)
	{
		if (SnapOptions[i] == SnapTurnDegrees)
		{
			Next = SnapOptions[(i + 1) % UE_ARRAY_COUNT(SnapOptions)];
			break;
		}
	}
	SnapTurnDegrees = Next;
}

void FPurgatorySettings::CycleTextSpeed()
{
	TextSpeed = (TextSpeed + 1) % 4;
}

float FPurgatorySettings::StepVolume(float Volume, int32 Direction, bool bWrap)
{
	// Work in whole tens so repeated steps never drift.
	int32 Tens = FMath::RoundToInt(Volume * 10.f) + Direction;
	if (bWrap && Tens > 10)
	{
		Tens = 0;
	}
	return FMath::Clamp(Tens, 0, 10) / 10.f;
}

// -------------------------------------------------------------------------------------------------

int32 GPurgatoryMovieFrame = -1;

USoundBase* PurgatoryAudio::GetSound(EPurgSound Sound)
{
	const TCHAR* Path = nullptr;
	switch (Sound)
	{
	case EPurgSound::Click: Path = TEXT("/Game/Purgatory/Audio/A_Click.A_Click"); break;
	case EPurgSound::Hover: Path = TEXT("/Game/Purgatory/Audio/A_Hover.A_Hover"); break;
	case EPurgSound::Heaven: Path = TEXT("/Game/Purgatory/Audio/A_Heaven.A_Heaven"); break;
	case EPurgSound::Hell: Path = TEXT("/Game/Purgatory/Audio/A_Hell.A_Hell"); break;
	case EPurgSound::Gate: Path = TEXT("/Game/Purgatory/Audio/A_Gate.A_Gate"); break;
	case EPurgSound::Soul: Path = TEXT("/Game/Purgatory/Audio/A_Soul.A_Soul"); break;
	}
	return Path ? LoadObject<USoundBase>(nullptr, Path) : nullptr;
}

void PurgatoryAudio::Play(const UObject* WorldContext, EPurgSound Sound, float Volume, bool bUISound)
{
	const float Gain = FPurgatorySettings::Get().EffectsGain() * Volume;
	if (Gain <= 0.001f)
	{
		return;
	}
	if (USoundBase* S = GetSound(Sound))
	{
		// Logged so a recording can be given a matching soundtrack (see Scripts/make_video.py).
		static const TCHAR* Names[] = { TEXT("Click"), TEXT("Hover"), TEXT("Heaven"), TEXT("Hell"), TEXT("Gate"), TEXT("Soul") };
		UE_LOG(LogTemp, Display, TEXT("PURGATORY_SOUND %s %.3f %d"), Names[static_cast<int32>(Sound)], Gain, GPurgatoryMovieFrame);
		UGameplayStatics::PlaySound2D(WorldContext, S, Gain, 1.f, 0.f, nullptr, nullptr, bUISound);
	}
}

UAudioComponent* PurgatoryAudio::StartAmbience(UObject* WorldContext)
{
	USoundBase* S = LoadObject<USoundBase>(nullptr, TEXT("/Game/Purgatory/Audio/A_Ambience.A_Ambience"));
	if (!S)
	{
		return nullptr;
	}
	// Volume lives in the multiplier (changed live from the menu); the fade only ramps 0 -> 1 on top of it.
	UAudioComponent* AC = UGameplayStatics::CreateSound2D(WorldContext, S, FPurgatorySettings::Get().MusicGain(), 1.f, 0.f, nullptr, false, false);
	if (AC)
	{
		AC->bIsUISound = true;
		UE_LOG(LogTemp, Display, TEXT("PURGATORY_SOUND Ambience %.3f %d"), FPurgatorySettings::Get().MusicGain(), GPurgatoryMovieFrame);
		AC->FadeIn(4.f, 1.f);
	}
	return AC;
}
