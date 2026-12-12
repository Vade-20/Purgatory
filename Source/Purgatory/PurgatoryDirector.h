#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoulLedger.h"
#include "PurgatoryDirector.generated.h"

class APurgatoryButton;
class APurgatoryEnvironment;
class APurgatorySoul;
class APurgatoryTextPanel;
class UAudioComponent;

/**
 * Runs the judgement:
 *   Intro -> for each soul: approach, testimony (optional questions), verdict, departure
 *   -> the Ledger (the player's moral profile) -> the last soul is the Arbiter -> Epilogue.
 */
UCLASS()
class PURGATORY_API APurgatoryDirector : public AActor
{
	GENERATED_BODY()

public:
	APurgatoryDirector();

	/** The judgement level. */
	void Begin(APurgatoryEnvironment* InEnvironment);
	/** The title level: ENTER PURGATORY / SETTINGS / QUIT in front of the great gate. */
	void BeginMenu(APurgatoryEnvironment* InEnvironment);
	virtual void Tick(float DeltaSeconds) override;

	/** Open or close the settings menu (controller menu button, Esc/Tab/M, or the SETTINGS plate on the bench). */
	void ToggleSettings();
	bool IsSettingsOpen() const { return bSettingsOpen; }

private:
	enum class EPhase : uint8 { Intro, Approaching, Judging, Departing, Ledger, SelfApproaching, SelfJudging, Epilogue };

	enum EButtonId : int32
	{
		Btn_Continue = 0,
		Btn_Heaven = 1,
		Btn_Hell = 2,
		Btn_Inquiry0 = 10,
		Btn_Inquiry1 = 11,

		// Settings menu: everything from Btn_Settings up is handled by HandleSettingsButton.
		Btn_Settings = 20,
		Btn_MasterDown = 30, Btn_Master, Btn_MasterUp,
		Btn_MusicDown, Btn_Music, Btn_MusicUp,
		Btn_EffectsDown, Btn_Effects, Btn_EffectsUp,
		Btn_SnapTurn = 40,
		Btn_Haptics,
		Btn_TextSpeed,
		Btn_Recenter,
		Btn_GameSpeed,
		Btn_Resume = 50,
		Btn_Restart,
		Btn_Quit,
		Btn_MainMenu,
	};

	APurgatoryButton* MakeButton(int32 Id, const FVector& Location, const FString& Label, const FLinearColor& Color, float Width, float Height);
	APurgatoryTextPanel* MakePanel(const FVector& Location, float Width, float Height, int32 Wrap, float BodySize, const FLinearColor& Accent);

	void HandleButton(APurgatoryButton* Button);
	void ShowIntro();
	void StartNextSoul();
	void PresentSoul();
	void AskInquiry(int32 Index);
	void Judge(bool bHeaven);
	void AfterDeparture();
	void ShowLedger();
	void SummonSelf();
	void PresentSelf();
	void JudgeSelf(bool bHeaven);
	void ShowEpilogue();
	void Restart();

	void StartGame();
	void ApplyGameSpeed();
	void FadeFromBlack(float Seconds);

	void BuildSettingsMenu();
	void OpenSettings();
	void CloseSettings();
	void HandleSettingsButton(int32 Id);
	void RefreshSettingsLabels();
	APurgatoryButton* SettingsMenuButton(int32 Id) const;

	void HideAllButtons();
	void ShowContinue(const FString& Label);
	void ShowJudgement(bool bWithInquiries);

	FString BuildProfile() const;
	FString BuildSelfStory() const;
	FString BuildVerdictList() const;

	UPROPERTY()
	TObjectPtr<APurgatoryEnvironment> Environment;

	UPROPERTY()
	TObjectPtr<APurgatoryTextPanel> RecordPanel;

	UPROPERTY()
	TObjectPtr<APurgatoryTextPanel> TestimonyPanel;

	UPROPERTY()
	TObjectPtr<APurgatoryTextPanel> CenterPanel;

	UPROPERTY()
	TObjectPtr<APurgatoryButton> ContinueButton;

	UPROPERTY()
	TObjectPtr<APurgatoryButton> HeavenButton;

	UPROPERTY()
	TObjectPtr<APurgatoryButton> HellButton;

	UPROPERTY()
	TArray<TObjectPtr<APurgatoryButton>> InquiryButtons;

	UPROPERTY()
	TObjectPtr<APurgatorySoul> CurrentSoul;

	UPROPERTY()
	TObjectPtr<APurgatoryButton> SettingsButton;

	/** Title screen only. */
	UPROPERTY()
	TObjectPtr<APurgatoryButton> MenuQuitButton;
	bool bMenuMode = false;
	bool bStarting = false;

	UPROPERTY()
	TObjectPtr<APurgatoryTextPanel> SettingsPanel;

	UPROPERTY()
	TArray<TObjectPtr<APurgatoryButton>> SettingsButtons;

	/** Gameplay buttons that were showing when the menu opened, to bring back when it closes. */
	TArray<TWeakObjectPtr<APurgatoryButton>> HiddenBySettings;
	bool bSettingsOpen = false;

	UPROPERTY()
	TObjectPtr<UAudioComponent> Ambience;

	TArray<FSoulRecord> Souls;
	TArray<int32> Verdicts; // 1 = Heaven, 0 = Hell, per soul
	EPhase Phase = EPhase::Intro;
	int32 SoulIndex = -1;
	int32 QuestionsAsked = 0;
	int32 QuestionsThisSoul = 0;
	bool bAsked[2] = { false, false };
	float Mercy = 0.f;
	float Outcome = 0.f;
	float Conscience = 0.f;
	/** Largest possible magnitude of each axis for the souls actually judged, to normalise the ledger. */
	float OutcomeRange = 0.f;
	float ConscienceRange = 0.f;
	bool bSelfToHeaven = false;

	// Dev-only scripted playthrough (-PurgAutoTest): presses buttons and takes screenshots.
	void AutoTestTick(float DeltaSeconds);
	void AutoShot(const FString& Name, float Yaw, float Pitch);
	bool bAutoTest = false;

	/** -PurgCinematic: a smooth, real-speed scripted playthrough of a two-soul round, for recording. */
	bool bCinematic = false;
	/** -PurgShots (with -PurgCinematic): also take 2x high-resolution stills at the best moments. */
	bool bShots = false;
	FRotator CineTarget = FRotator::ZeroRotator;
	float CineSpeed = 1.f;
	bool bCineHeaven = true;
	void CinematicTick(float DeltaSeconds);
	void CineLook(float Pitch, float Yaw, float Speed) { CineTarget = FRotator(Pitch, Yaw, 0.f); CineSpeed = Speed; }
	void CineSnap(float Pitch, float Yaw);
	void CineShot(const TCHAR* Name);
	float AutoClock = 0.f;
	float PhaseClock = 0.f;
	EPhase LastPhase = EPhase::Intro;
	int32 AutoStep = 0;
};
