#include "PurgatoryDirector.h"

#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PurgatoryButton.h"
#include "PurgatoryEnvironment.h"
#include "PurgatoryPawn.h"
#include "PurgatorySettings.h"
#include "PurgatorySoul.h"
#include "PurgatoryTextPanel.h"
#include "PurgatoryVisuals.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/Paths.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// Everything faces the Arbiter's eyes.
	const FVector Viewer(0.f, 0.f, 165.f);
	// Souls wait behind the gate at the far end of the bridge and walk out through its doors.
	const FVector SoulSpawn(APurgatoryEnvironment::GateX + 220.f, 0.f, 0.f);
	const FVector SoulStand(390.f, 0.f, 0.f);

	const FLinearColor GoldAccent(1.f, 0.8f, 0.45f);
	const FLinearColor PaleAccent(0.65f, 0.75f, 1.f);
	const FLinearColor HeavenColor(1.f, 0.78f, 0.35f);
	const FLinearColor HellColor(1.f, 0.2f, 0.06f);
	const FLinearColor AskColor(0.45f, 0.6f, 1.f);
	const FLinearColor ContinueColor(0.7f, 0.55f, 1.f);
	const FLinearColor MenuColor(0.6f, 0.66f, 0.95f);
	const FLinearColor RestartColor(1.f, 0.72f, 0.35f);
	const FLinearColor QuitColor(1.f, 0.3f, 0.2f);

	/** Souls judged per round, drawn at random from the full pool. */
	constexpr int32 SoulsPerRound = 8;
}

APurgatoryDirector::APurgatoryDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

APurgatoryButton* APurgatoryDirector::MakeButton(int32 Id, const FVector& Location, const FString& Label, const FLinearColor& Color, float Width, float Height)
{
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APurgatoryButton* B = GetWorld()->SpawnActor<APurgatoryButton>(Location, PurgatoryVisuals::FaceToward(Location, Viewer), P);
	B->Setup(Id, Label, Color, Width, Height);
	B->OnPressed.BindUObject(this, &APurgatoryDirector::HandleButton);
	return B;
}

APurgatoryTextPanel* APurgatoryDirector::MakePanel(const FVector& Location, float Width, float Height, int32 Wrap, float BodySize, const FLinearColor& Accent)
{
	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APurgatoryTextPanel* Panel = GetWorld()->SpawnActor<APurgatoryTextPanel>(Location, PurgatoryVisuals::FaceToward(Location, Viewer), P);
	Panel->Configure(Width, Height, Wrap, BodySize, Accent);
	Panel->SetPanelVisible(false);
	return Panel;
}

void APurgatoryDirector::Begin(APurgatoryEnvironment* InEnvironment)
{
	Environment = InEnvironment;
	// The cinematic recording plays a short two-soul round so it reaches the ledger and the ending.
	Souls = SoulLedger::DrawRound(FParse::Param(FCommandLine::Get(), TEXT("PurgCinematic")) ? 2 : SoulsPerRound);
	FString Order;
	for (const FSoulRecord& S : Souls)
	{
		Order += S.Name + TEXT(" | ");
	}
	UE_LOG(LogTemp, Display, TEXT("PURGATORY_ROUND %s"), *Order);

	// Soul's record on the left, testimony on the right, the soul between them.
	// Large text for VR: about 9cm letters at under 3m reads comfortably on a Quest.
	// Side panels sit high and wide, clear of the question and verdict buttons on the bench.
	RecordPanel = MakePanel(FVector(265.f, -134.f, 204.f), 180.f, 150.f, 36, 8.6f, GoldAccent);
	TestimonyPanel = MakePanel(FVector(265.f, 134.f, 204.f), 180.f, 150.f, 36, 8.6f, PaleAccent);
	CenterPanel = MakePanel(FVector(270.f, 0.f, 192.f), 240.f, 205.f, 44, 9.6f, GoldAccent);

	// Each pair of buttons shares one flat facing so it reads as a neat row, not a crooked V.
	InquiryButtons.Add(MakeButton(Btn_Inquiry0, FVector(118.f, -42.f, 139.f), TEXT("?"), AskColor, 78.f, 15.f));
	InquiryButtons.Add(MakeButton(Btn_Inquiry1, FVector(118.f, 42.f, 139.f), TEXT("?"), AskColor, 78.f, 15.f));
	HeavenButton = MakeButton(Btn_Heaven, FVector(112.f, -38.f, 110.f), TEXT("HEAVEN"), HeavenColor, 68.f, 20.f);
	HellButton = MakeButton(Btn_Hell, FVector(112.f, 38.f, 110.f), TEXT("HELL"), HellColor, 68.f, 20.f);
	const FRotator InquiryFacing = PurgatoryVisuals::FaceToward(FVector(118.f, 0.f, 139.f), Viewer);
	for (APurgatoryButton* B : InquiryButtons)
	{
		B->SetActorRotation(InquiryFacing);
	}
	const FRotator VerdictFacing = PurgatoryVisuals::FaceToward(FVector(112.f, 0.f, 110.f), Viewer);
	HeavenButton->SetActorRotation(VerdictFacing);
	HellButton->SetActorRotation(VerdictFacing);
	ContinueButton = MakeButton(Btn_Continue, FVector(114.f, 0.f, 118.f), TEXT("BEGIN"), ContinueColor, 96.f, 18.f);

	// A small plate on the front of the bench, always there.
	SettingsButton = MakeButton(Btn_Settings, FVector(109.f, 0.f, 76.f), TEXT("SETTINGS"), MenuColor, 58.f, 11.f);
	SettingsButton->SetButtonEnabled(true);
	BuildSettingsMenu();

	Ambience = PurgatoryAudio::StartAmbience(this);
	ApplyGameSpeed();
	FadeFromBlack(2.f);

	ShowIntro();

#if !UE_BUILD_SHIPPING
	bCinematic = FParse::Param(FCommandLine::Get(), TEXT("PurgCinematic"));
	bShots = bCinematic && FParse::Param(FCommandLine::Get(), TEXT("PurgShots"));
	bAutoTest = bCinematic || FParse::Param(FCommandLine::Get(), TEXT("PurgAutoTest"));
	SetActorTickEnabled(bAutoTest);
	SetTickableWhenPaused(bAutoTest);
#endif
}

void APurgatoryDirector::BeginMenu(APurgatoryEnvironment* InEnvironment)
{
	Environment = InEnvironment;
	bMenuMode = true;
	if (FParse::Param(FCommandLine::Get(), TEXT("PurgCapture")) && GPurgatoryMovieFrame < 0)
	{
		GPurgatoryMovieFrame = 0;
	}

	// On the bench: the way in, and the way out.
	// One flat group sharing a single facing, with clear gaps between the rows and the two small buttons.
	ContinueButton = MakeButton(Btn_Continue, FVector(114.f, 0.f, 127.f), TEXT("ENTER PURGATORY"), HeavenColor, 116.f, 20.f);
	SettingsButton = MakeButton(Btn_Settings, FVector(114.f, -32.f, 101.f), TEXT("SETTINGS"), MenuColor, 52.f, 13.f);
	MenuQuitButton = MakeButton(Btn_Quit, FVector(114.f, 32.f, 101.f), TEXT("QUIT"), QuitColor, 52.f, 13.f);
	const FRotator MenuFacing = PurgatoryVisuals::FaceToward(FVector(114.f, 0.f, 114.f), Viewer);
	for (APurgatoryButton* B : { ContinueButton.Get(), SettingsButton.Get(), MenuQuitButton.Get() })
	{
		B->SetActorRotation(MenuFacing);
		B->SetButtonEnabled(true);
	}
	BuildSettingsMenu();

	Ambience = PurgatoryAudio::StartAmbience(this);
	UGameplayStatics::SetGlobalTimeDilation(this, 1.f);
	FadeFromBlack(2.5f);

	// Desktop: start looking up at the title rather than down at the bench.
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetControlRotation(FRotator(-3.f, 0.f, 0.f));
	}

#if !UE_BUILD_SHIPPING
	bCinematic = FParse::Param(FCommandLine::Get(), TEXT("PurgCinematic"));
	bShots = bCinematic && FParse::Param(FCommandLine::Get(), TEXT("PurgShots"));
	bAutoTest = bCinematic || FParse::Param(FCommandLine::Get(), TEXT("PurgAutoTest"));
	SetActorTickEnabled(bAutoTest);
	SetTickableWhenPaused(bAutoTest);
#endif
}

void APurgatoryDirector::StartGame()
{
	if (bStarting)
	{
		return;
	}
	bStarting = true;
	for (APurgatoryButton* B : { ContinueButton.Get(), SettingsButton.Get(), MenuQuitButton.Get() })
	{
		B->SetButtonEnabled(false);
	}
	// The great doors swing wide, the light swells, and the world fades into the judgement hall.
	if (Environment)
	{
		Environment->SetGateOpen(true);
		Environment->Pulse(true);
	}
	PurgatoryAudio::Play(this, EPurgSound::Soul, 0.9f);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, 2.4f, FLinearColor::Black, false, true);
		}
	}
	if (Ambience)
	{
		UE_LOG(LogTemp, Display, TEXT("PURGATORY_SOUND AmbienceFadeOut 2.4 %d"), GPurgatoryMovieFrame);
		Ambience->FadeOut(2.4f, 0.f);
	}
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		UGameplayStatics::OpenLevel(this, FName(TEXT("Purgatory")));
	}), 2.6f, false);
}

void APurgatoryDirector::ApplyGameSpeed()
{
	// The cinematic recording always plays at normal speed, whatever the saved setting.
	const bool bNormalSpeed = bMenuMode || bCinematic || FParse::Param(FCommandLine::Get(), TEXT("PurgCinematic"));
	UGameplayStatics::SetGlobalTimeDilation(this, bNormalSpeed ? 1.f : FPurgatorySettings::Get().GameSpeed());
}

void APurgatoryDirector::FadeFromBlack(float Seconds)
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, Seconds, FLinearColor::Black, false, false);
		}
	}
}

void APurgatoryDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
#if !UE_BUILD_SHIPPING
	if (bAutoTest)
	{
		AutoTestTick(DeltaSeconds);
	}
#endif
}

void APurgatoryDirector::AutoShot(const FString& Name, float Yaw, float Pitch)
{
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
	}
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AutoTest") / (Name + TEXT(".png")));
	FScreenshotRequest::RequestScreenshot(File, false, false);
	UE_LOG(LogTemp, Display, TEXT("PURGATORY_AUTOTEST shot %s phase=%d soul=%d"), *File, (int32)Phase, SoulIndex);
}

void APurgatoryDirector::CineSnap(float Pitch, float Yaw)
{
	CineLook(Pitch, Yaw, 1.f);
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetControlRotation(CineTarget);
	}
}

void APurgatoryDirector::CineShot(const TCHAR* Name)
{
	UE_LOG(LogTemp, Display, TEXT("PURGATORY_SHOT %s %d"), Name, GPurgatoryMovieFrame);
	if (bShots)
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			PC->ConsoleCommand(TEXT("HighResShot 2"));
		}
	}
}

void APurgatoryDirector::CinematicTick(float DeltaSeconds)
{
	// -PurgCapture: save every rendered frame to Saved/Frames. Run with -UseFixedTimeStep -FPS=30 so the
	// game advances exactly 1/30 s per frame however long saving takes; Scripts/make_video.py assembles them.
	if (GPurgatoryMovieFrame >= 0)
	{
		const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Frames") / FString::Printf(TEXT("f%05d.png"), GPurgatoryMovieFrame));
		FScreenshotRequest::RequestScreenshot(File, false, false);
		++GPurgatoryMovieFrame;
	}
	// Ease the view toward the current target so every move reads as a deliberate camera pan.
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		const FRotator Now = PC->GetControlRotation().GetNormalized();
		PC->SetControlRotation(FMath::RInterpTo(Now, CineTarget, FApp::GetDeltaTime(), CineSpeed));
	}
	const float T = bMenuMode ? AutoClock : PhaseClock;
	auto At = [&](int32 Step, float Time) { if (AutoStep == Step && T > Time) { ++AutoStep; return true; } return false; };

	if (bMenuMode)
	{
		if (At(0, 0.f)) { CineSnap(16.f, 0.f); }
		if (At(1, 4.5f)) { CineShot(TEXT("01_title")); }
		if (At(2, 5.5f)) { CineLook(-10.f, 0.f, 0.7f); }
		if (At(3, 9.5f)) { CineShot(TEXT("02_title_buttons")); }
		if (At(4, 10.5f)) { StartGame(); CineLook(4.f, 0.f, 0.6f); }
		return;
	}

	switch (Phase)
	{
	case EPhase::Intro:
		if (At(0, 0.f)) { CineSnap(-4.f, 0.f); CineLook(4.f, 0.f, 0.8f); }
		if (At(1, 6.f)) { CineShot(TEXT("03_intro")); }
		if (At(2, 9.f)) { CineLook(12.f, -68.f, 0.55f); }
		if (At(3, 13.5f)) { CineShot(TEXT("04_heaven")); }
		if (At(4, 14.5f)) { CineLook(-14.f, 68.f, 0.5f); }
		if (At(5, 19.5f)) { CineShot(TEXT("05_hell")); }
		if (At(6, 20.5f)) { CineLook(1.f, 0.f, 0.6f); }
		if (At(7, 24.f)) { StartNextSoul(); }
		break;
	case EPhase::Approaching:
		if (At(0, 0.f)) { CineLook(1.f, 0.f, 0.8f); }
		if (At(1, 2.2f)) { CineShot(SoulIndex == 0 ? TEXT("06_gate_opens") : TEXT("06b_gate_second")); }
		if (At(2, 4.5f)) { CineLook(-4.f, 0.f, 0.6f); }
		break;
	case EPhase::Judging:
		if (At(0, 0.f)) { CineLook(-6.f, 0.f, 0.8f); }
		if (At(1, 2.5f)) { CineLook(7.f, -24.f, 0.7f); }
		if (At(2, 8.f)) { CineShot(SoulIndex == 0 ? TEXT("07_record") : TEXT("07b_record_second")); }
		if (At(3, 9.f)) { CineLook(-16.f, 0.f, 0.8f); }
		if (At(4, 11.f)) { CineShot(TEXT("08_questions")); AskInquiry(0); }
		if (At(5, 12.f)) { CineLook(7.f, 24.f, 0.7f); }
		if (At(6, 16.f)) { AskInquiry(1); }
		if (At(7, 20.5f)) { CineShot(SoulIndex == 0 ? TEXT("09_testimony") : TEXT("09b_testimony_second")); }
		if (At(8, 21.5f)) { CineLook(-13.f, 0.f, 0.8f); }
		if (At(9, 24.5f)) { CineShot(TEXT("10_verdict")); bCineHeaven = (SoulIndex == 0); Judge(bCineHeaven); }
		break;
	case EPhase::Departing:
		if (bCineHeaven)
		{
			if (At(0, 0.f)) { CineLook(14.f, -50.f, 0.5f); }
			if (At(1, 4.f)) { CineShot(Phase == EPhase::Departing && SoulIndex >= Souls.Num() ? TEXT("16_self_ascending") : TEXT("11_ascending")); }
		}
		else
		{
			if (At(0, 0.f)) { CineLook(-22.f, 50.f, 0.5f); }
			if (At(1, 4.f)) { CineShot(TEXT("12_falling")); }
		}
		break;
	case EPhase::Ledger:
		if (At(0, 0.f)) { CineLook(4.f, 0.f, 0.7f); }
		if (At(1, 5.f)) { CineShot(TEXT("13_ledger")); }
		if (At(2, 10.f)) { SummonSelf(); }
		break;
	case EPhase::SelfApproaching:
		if (At(0, 0.f)) { CineLook(0.f, 0.f, 0.7f); }
		break;
	case EPhase::SelfJudging:
		if (At(0, 0.f)) { CineLook(-6.f, 0.f, 0.8f); }
		if (At(1, 4.f)) { CineShot(TEXT("14_judge_yourself")); }
		if (At(2, 8.f)) { CineLook(-13.f, 0.f, 0.8f); }
		if (At(3, 10.5f)) { bCineHeaven = true; JudgeSelf(true); }
		break;
	case EPhase::Epilogue:
		if (At(0, 0.f)) { CineLook(4.f, 0.f, 0.6f); }
		if (At(1, 7.f)) { CineShot(TEXT("15_epilogue")); }
		if (At(2, 13.f)) { UE_LOG(LogTemp, Display, TEXT("PURGATORY_CINEMATIC_DONE %d"), GPurgatoryMovieFrame); FGenericPlatformMisc::RequestExit(false); }
		break;
	default:
		break;
	}
}

void APurgatoryDirector::AutoTestTick(float DeltaSeconds)
{
	AutoClock += DeltaSeconds;
	if (Phase != LastPhase)
	{
		LastPhase = Phase;
		PhaseClock = 0.f;
		AutoStep = 0;
	}
	PhaseClock += DeltaSeconds;

	if (bCinematic)
	{
		CinematicTick(DeltaSeconds);
		return;
	}

	if (bMenuMode)
	{
		if (AutoStep == 0 && AutoClock > 6.f) { AutoShot(TEXT("00a_menu_buttons"), 0.f, -30.f); AutoStep = 10; }
		else if (AutoStep == 10 && AutoClock > 7.f) { AutoShot(TEXT("00_menu"), 0.f, -3.f); AutoStep = 1; }
		else if (AutoStep == 1 && AutoClock > 8.f) { AutoShot(TEXT("00b_menu_up"), 0.f, 12.f); AutoStep = 2; }
		else if (AutoStep == 2 && AutoClock > 9.f) { if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-3.f, 0.f, 0.f)); } StartGame(); AutoStep = 3; }
		else if (AutoStep == 3 && AutoClock > 10.f) { AutoShot(TEXT("00c_menu_doors_open"), 0.f, -3.f); AutoStep = 4; }
		return;
	}

	// Each phase runs a tiny script keyed on time spent in that phase.

	switch (Phase)
	{
	case EPhase::Intro:
		if (AutoStep == 0 && PhaseClock > 8.f) { AutoShot(TEXT("01_intro"), 0.f, -14.f); AutoStep = 1; }
		else if (AutoStep == 1 && PhaseClock > 9.f) { AutoShot(TEXT("02_look_left_heaven"), -75.f, 8.f); AutoStep = 2; }
		else if (AutoStep == 2 && PhaseClock > 10.f) { AutoShot(TEXT("03_look_right_hell"), 75.f, -2.f); AutoStep = 3; }
		else if (AutoStep == 3 && PhaseClock > 11.f) { AutoShot(TEXT("04_look_ahead_queue"), 0.f, 6.f); AutoStep = 4; }
		else if (AutoStep == 4 && PhaseClock > 12.f) { if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-14.f, 0.f, 0.f)); } ToggleSettings(); AutoStep = 5; }
		else if (AutoStep == 5 && PhaseClock > 13.f) { HandleSettingsButton(Btn_MusicDown); HandleSettingsButton(Btn_SnapTurn); HandleSettingsButton(Btn_TextSpeed); AutoStep = 6; }
		else if (AutoStep == 6 && PhaseClock > 14.f) { AutoShot(TEXT("04b_settings"), 0.f, -8.f); AutoStep = 7; }
		else if (AutoStep == 7 && PhaseClock > 15.f)
		{
			// Put the options back the way they were, then carry on.
			HandleSettingsButton(Btn_MusicUp);
			for (int32 i = 0; i < 3; ++i) { HandleSettingsButton(Btn_SnapTurn); HandleSettingsButton(Btn_TextSpeed); } // 4 options each: full circle
			HandleSettingsButton(Btn_Resume);
			UE_LOG(LogTemp, Display, TEXT("PURGATORY_AUTOTEST settings paused=%d"), UGameplayStatics::IsGamePaused(this) ? 1 : 0);
			if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-14.f, 0.f, 0.f)); }
			StartNextSoul();
			AutoStep = 8;
		}
		break;
	case EPhase::Approaching:
		if (SoulIndex == 0 && AutoStep == 0 && PhaseClock > 2.5f) { AutoShot(TEXT("05_soul_approaching"), 0.f, -2.f); AutoStep = 1; }
		break;
	case EPhase::Judging:
		if (SoulIndex == 0)
		{
			if (AutoStep == 0 && PhaseClock > 5.f) { AutoShot(TEXT("06_soul_presented"), 0.f, -14.f); AutoStep = 1; }
			else if (AutoStep == 1 && PhaseClock > 6.f) { AskInquiry(0); AutoStep = 2; }
			else if (AutoStep == 2 && PhaseClock > 10.f) { AskInquiry(1); AutoStep = 3; }
			else if (AutoStep == 3 && PhaseClock > 15.f) { AutoShot(TEXT("07_testimony"), 0.f, -14.f); AutoStep = 4; }
			else if (AutoStep == 4 && PhaseClock > 16.f) { Judge(true); }
		}
		else if (PhaseClock > 1.f)
		{
			Judge(SoulIndex != 1 && SoulIndex % 2 == 0);
		}
		break;
	case EPhase::Departing:
		if (SoulIndex == 0 && AutoStep == 0 && PhaseClock > 2.5f) { AutoShot(TEXT("08_ascending"), -55.f, 5.f); AutoStep = 1; }
		if (SoulIndex == 1 && AutoStep == 0 && PhaseClock > 3.0f) { AutoShot(TEXT("09_falling"), 60.f, -8.f); AutoStep = 1; }
		if (SoulIndex == 1 && AutoStep == 1) { if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { if (PhaseClock > 3.5f) PC->SetControlRotation(FRotator(-14.f, 0.f, 0.f)); } }
		if (SoulIndex >= 2) { UGameplayStatics::SetGlobalTimeDilation(this, 4.f); }
		break;
	case EPhase::Ledger:
		ApplyGameSpeed();
		if (AutoStep == 0 && PhaseClock > 13.f) { AutoShot(TEXT("10_ledger"), 0.f, -14.f); AutoStep = 1; }
		else if (AutoStep == 1 && PhaseClock > 14.f) { SummonSelf(); }
		break;
	case EPhase::SelfJudging:
		if (AutoStep == 0 && PhaseClock > 8.f) { AutoShot(TEXT("11_self"), 0.f, -14.f); AutoStep = 1; }
		else if (AutoStep == 1 && PhaseClock > 9.f) { JudgeSelf(false); }
		break;
	case EPhase::Epilogue:
		if (AutoStep == 0 && PhaseClock > 10.f) { AutoShot(TEXT("12_epilogue"), 0.f, -14.f); AutoStep = 1; }
		else if (AutoStep == 1 && PhaseClock > 12.f) { UE_LOG(LogTemp, Display, TEXT("PURGATORY_AUTOTEST_DONE")); FGenericPlatformMisc::RequestExit(false); AutoStep = 2; }
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------------------------------------

void APurgatoryDirector::HideAllButtons()
{
	ContinueButton->SetButtonEnabled(false);
	HeavenButton->SetButtonEnabled(false);
	HellButton->SetButtonEnabled(false);
	for (APurgatoryButton* B : InquiryButtons)
	{
		B->SetButtonEnabled(false);
	}
}

void APurgatoryDirector::ShowContinue(const FString& Label)
{
	HideAllButtons();
	ContinueButton->SetLabel(Label);
	ContinueButton->SetButtonEnabled(true);
}

void APurgatoryDirector::ShowJudgement(bool bWithInquiries)
{
	HideAllButtons();
	HeavenButton->SetButtonEnabled(true);
	HellButton->SetButtonEnabled(true);
	if (bWithInquiries && Souls.IsValidIndex(SoulIndex))
	{
		const FSoulRecord& S = Souls[SoulIndex];
		for (int32 i = 0; i < InquiryButtons.Num() && i < S.Inquiries.Num(); ++i)
		{
			if (!bAsked[i])
			{
				InquiryButtons[i]->SetLabel(S.Inquiries[i].Question);
				InquiryButtons[i]->SetButtonEnabled(true);
			}
		}
	}
}

void APurgatoryDirector::HandleButton(APurgatoryButton* Button)
{
	if (Button->GetId() >= Btn_Settings)
	{
		HandleSettingsButton(Button->GetId());
		return;
	}
	if (bSettingsOpen)
	{
		return;
	}
	if (bMenuMode)
	{
		if (Button->GetId() == Btn_Continue)
		{
			StartGame();
		}
		return;
	}
	switch (Button->GetId())
	{
	case Btn_Continue:
		if (Phase == EPhase::Intro)
		{
			StartNextSoul();
		}
		else if (Phase == EPhase::Ledger)
		{
			SummonSelf();
		}
		else if (Phase == EPhase::Epilogue)
		{
			Restart();
		}
		break;
	case Btn_Heaven:
	case Btn_Hell:
		if (Phase == EPhase::Judging)
		{
			Judge(Button->GetId() == Btn_Heaven);
		}
		else if (Phase == EPhase::SelfJudging)
		{
			JudgeSelf(Button->GetId() == Btn_Heaven);
		}
		break;
	case Btn_Inquiry0:
		AskInquiry(0);
		break;
	case Btn_Inquiry1:
		AskInquiry(1);
		break;
	default:
		break;
	}
}

// ---------------------------------------------------------------------------------------------

void APurgatoryDirector::ShowIntro()
{
	Phase = EPhase::Intro;
	RecordPanel->SetPanelVisible(false);
	TestimonyPanel->SetPanelVisible(false);
	CenterPanel->SetPanelVisible(true);
	CenterPanel->SetContent(TEXT("P U R G A T O R Y"),
		TEXT("You were not born for this. You were chosen.\n\n")
		TEXT("The dead come here to be weighed. Hear what they did. Question them if you wish. Then decide: Heaven, or Hell.\n\n")
		TEXT("No appeal. No undo. No right answer, only yours.\n\n")
		TEXT("Left: the stair of light. Right: the pit. Ahead: the waiting dead.\n\n")
		TEXT("Trigger to choose. Thumbstick click to re-centre. Menu button for settings."));
	ShowContinue(TEXT("BEGIN THE JUDGEMENT"));
}

void APurgatoryDirector::StartNextSoul()
{
	++SoulIndex;
	if (!Souls.IsValidIndex(SoulIndex))
	{
		ShowLedger();
		return;
	}

	Phase = EPhase::Approaching;
	HideAllButtons();
	CenterPanel->SetPanelVisible(false);
	RecordPanel->SetPanelVisible(true);
	TestimonyPanel->SetPanelVisible(false);
	RecordPanel->SetContent(FString::Printf(TEXT("SOUL %d OF %d"), SoulIndex + 1, Souls.Num()), TEXT("\nThe gate opens. A soul steps through and drifts toward you..."));

	bAsked[0] = bAsked[1] = false;
	QuestionsThisSoul = 0;

	if (Environment)
	{
		Environment->SetGateOpen(true);
	}

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CurrentSoul = GetWorld()->SpawnActor<APurgatorySoul>(SoulSpawn, FRotator(0.f, 180.f, 0.f), P);
	CurrentSoul->Init(Souls[SoulIndex].Tint);
	CurrentSoul->Approach(SoulStand, 7.5f, FSoulEvent::CreateUObject(this, &APurgatoryDirector::PresentSoul));
}

void APurgatoryDirector::PresentSoul()
{
	Phase = EPhase::Judging;
	const FSoulRecord& S = Souls[SoulIndex];
	PurgatoryAudio::Play(this, EPurgSound::Soul, 0.7f);
	if (Environment)
	{
		Environment->SetGateOpen(false);
	}

	RecordPanel->SetContent(S.Name, FString::Printf(TEXT("%s\n\"%s\"\n\n%s"), *S.Years, *S.Epithet, *S.Story));
	TestimonyPanel->SetPanelVisible(true);
	TestimonyPanel->SetContent(TEXT("TESTIMONY"), TEXT("Question the soul, or pass judgement now.\n"));
	ShowJudgement(true);
}

void APurgatoryDirector::AskInquiry(int32 Index)
{
	if (Phase != EPhase::Judging || !Souls.IsValidIndex(SoulIndex) || bAsked[Index])
	{
		return;
	}
	const FSoulInquiry& Q = Souls[SoulIndex].Inquiries[Index];
	bAsked[Index] = true;
	++QuestionsAsked;
	++QuestionsThisSoul;

	if (QuestionsThisSoul == 1)
	{
		// Replace the prompt with the first answer.
		TestimonyPanel->SetContent(TEXT("TESTIMONY"), FString::Printf(TEXT("> %s\n%s\n"), *Q.Question, *Q.Answer));
	}
	else
	{
		TestimonyPanel->AppendBody(FString::Printf(TEXT("\n> %s\n%s\n"), *Q.Question, *Q.Answer));
	}
	InquiryButtons[Index]->SetButtonEnabled(false);
}

void APurgatoryDirector::Judge(bool bHeaven)
{
	Phase = EPhase::Departing;
	HideAllButtons();

	const FSoulRecord& S = Souls[SoulIndex];
	const float Sign = bHeaven ? 1.f : -1.f;
	Mercy += Sign * S.Mercy;
	Outcome += Sign * S.Outcome;
	Conscience += Sign * S.Conscience;
	OutcomeRange += FMath::Abs(S.Outcome);
	ConscienceRange += FMath::Abs(S.Conscience);
	Verdicts.Add(bHeaven ? 1 : 0);

	TestimonyPanel->SetContent(bHeaven ? TEXT("HEAVEN") : TEXT("HELL"), bHeaven ? S.HeavenEcho : S.HellEcho);
	PurgatoryAudio::Play(this, bHeaven ? EPurgSound::Heaven : EPurgSound::Hell);
	if (Environment)
	{
		Environment->Pulse(bHeaven);
	}
	if (CurrentSoul)
	{
		CurrentSoul->Depart(bHeaven, FSoulEvent::CreateUObject(this, &APurgatoryDirector::AfterDeparture));
	}
	else
	{
		AfterDeparture();
	}
}

void APurgatoryDirector::AfterDeparture()
{
	CurrentSoul = nullptr;
	FTimerHandle Handle;
	GetWorldTimerManager().SetTimer(Handle, FTimerDelegate::CreateUObject(this, &APurgatoryDirector::StartNextSoul), 1.5f, false);
}

// ---------------------------------------------------------------------------------------------

void APurgatoryDirector::ShowLedger()
{
	Phase = EPhase::Ledger;
	RecordPanel->SetPanelVisible(false);
	TestimonyPanel->SetPanelVisible(false);
	CenterPanel->SetPanelVisible(true);
	CenterPanel->SetContent(TEXT("THE LEDGER OF THE ARBITER"), BuildProfile() + TEXT("\n\nThe line has ended. But one soul remains unjudged."));
	ShowContinue(TEXT("SUMMON THE LAST SOUL"));
}

FString APurgatoryDirector::BuildProfile() const
{
	int32 HeavenCount = 0;
	for (const int32 V : Verdicts)
	{
		HeavenCount += V;
	}
	const int32 HellCount = Verdicts.Num() - HeavenCount;
	const int32 MaxQuestions = Verdicts.Num() * 2;
	const float MercyRatio = Verdicts.Num() > 0 ? float(HeavenCount) / Verdicts.Num() : 0.5f;
	// Each round draws different souls, so score axes against what was actually possible this round.
	const float OutcomeScore = OutcomeRange > 0.f ? Outcome / OutcomeRange : 0.f;
	const float ConscienceScore = ConscienceRange > 0.f ? Conscience / ConscienceRange : 0.f;
	const float Curiosity = MaxQuestions > 0 ? float(QuestionsAsked) / MaxQuestions : 0.f;

	FString Out = FString::Printf(TEXT("Heaven: %d    Hell: %d    Questions: %d of %d\n\n"), HeavenCount, HellCount, QuestionsAsked, MaxQuestions);

	if (MercyRatio >= 0.75f)
	{
		Out += TEXT("MERCIFUL. You found the good in nearly every soul.\n");
	}
	else if (MercyRatio <= 0.25f)
	{
		Out += TEXT("UNFORGIVING. You held the dead to a hard standard. Few met it.\n");
	}
	else
	{
		Out += TEXT("MEASURED. You forgave some, condemned others, and drew a line between.\n");
	}

	if (OutcomeScore >= 0.3f)
	{
		Out += TEXT("You judged by CONSEQUENCES: what a deed caused mattered more than the rule it broke.\n");
	}
	else if (OutcomeScore <= -0.3f)
	{
		Out += TEXT("You judged by PRINCIPLE: some acts are wrong whatever good they bring.\n");
	}
	else
	{
		Out += TEXT("You wavered between PRINCIPLE and CONSEQUENCE, as honest judges do.\n");
	}

	if (ConscienceScore >= 0.3f)
	{
		Out += TEXT("You trusted CONSCIENCE over law.\n");
	}
	else if (ConscienceScore <= -0.3f)
	{
		Out += TEXT("You trusted LAW over private conscience.\n");
	}
	else
	{
		Out += TEXT("Law and conscience pulled at you equally.\n");
	}

	if (Curiosity < 0.3f)
	{
		Out += TEXT("You judged SWIFTLY. Was that certainty, or fear of what you might hear?");
	}
	else if (Curiosity > 0.8f)
	{
		Out += TEXT("You LISTENED before you judged. Knowing more did not make it easier.");
	}
	else
	{
		Out += TEXT("Sometimes you asked. Sometimes you had heard enough.");
	}
	return Out;
}

FString APurgatoryDirector::BuildVerdictList() const
{
	FString Out;
	for (int32 i = 0; i < Verdicts.Num() && i < Souls.Num(); ++i)
	{
		Out += FString::Printf(TEXT("%s - %s\n"), *Souls[i].Name, Verdicts[i] ? TEXT("HEAVEN") : TEXT("HELL"));
	}
	return Out;
}

FString APurgatoryDirector::BuildSelfStory() const
{
	int32 HeavenCount = 0;
	for (const int32 V : Verdicts)
	{
		HeavenCount += V;
	}
	return FString::Printf(
		TEXT("?  -  now\n\"The Arbiter\"\n\nArrived in Purgatory recently, and was handed a power no one should hold. ")
		TEXT("Sent %d souls to Heaven and %d to Hell. Asked %d questions. ")
		TEXT("Of its own life, the record is strangely blank, as if it hoped no one would look.\n\n")
		TEXT("It stands where they stood. It is your turn."),
		HeavenCount, Verdicts.Num() - HeavenCount, QuestionsAsked);
}

void APurgatoryDirector::SummonSelf()
{
	Phase = EPhase::SelfApproaching;
	HideAllButtons();
	CenterPanel->SetPanelVisible(false);
	RecordPanel->SetPanelVisible(true);
	RecordPanel->SetContent(TEXT("THE LAST SOUL"), TEXT("\nSomething familiar walks toward you out of the mist..."));
	if (Environment)
	{
		Environment->SetGateOpen(true);
	}

	FActorSpawnParameters P;
	P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CurrentSoul = GetWorld()->SpawnActor<APurgatorySoul>(SoulSpawn, FRotator(0.f, 180.f, 0.f), P);
	CurrentSoul->Init(FLinearColor(0.92f, 0.92f, 0.95f));
	CurrentSoul->Approach(SoulStand, 8.f, FSoulEvent::CreateUObject(this, &APurgatoryDirector::PresentSelf));
}

void APurgatoryDirector::PresentSelf()
{
	Phase = EPhase::SelfJudging;
	PurgatoryAudio::Play(this, EPurgSound::Soul, 0.7f);
	if (Environment)
	{
		Environment->SetGateOpen(false);
	}
	RecordPanel->SetContent(TEXT("YOU"), BuildSelfStory());
	TestimonyPanel->SetPanelVisible(true);
	TestimonyPanel->SetContent(TEXT("YOUR VERDICTS"), BuildVerdictList());
	ShowJudgement(false);
}

void APurgatoryDirector::JudgeSelf(bool bHeaven)
{
	Phase = EPhase::Departing;
	bSelfToHeaven = bHeaven;
	HideAllButtons();
	PurgatoryAudio::Play(this, bHeaven ? EPurgSound::Heaven : EPurgSound::Hell);
	if (Environment)
	{
		Environment->Pulse(bHeaven);
	}
	TestimonyPanel->SetContent(bHeaven ? TEXT("HEAVEN") : TEXT("HELL"), bHeaven ? TEXT("You watch yourself climb toward the light.") : TEXT("You watch yourself walk into the fire."));
	if (CurrentSoul)
	{
		CurrentSoul->Depart(bHeaven, FSoulEvent::CreateUObject(this, &APurgatoryDirector::ShowEpilogue));
	}
	else
	{
		ShowEpilogue();
	}
}

void APurgatoryDirector::ShowEpilogue()
{
	Phase = EPhase::Epilogue;
	CurrentSoul = nullptr;

	int32 HeavenCount = 0;
	for (const int32 V : Verdicts)
	{
		HeavenCount += V;
	}
	const int32 HellCount = Verdicts.Num() - HeavenCount;
	const bool bHarsh = HellCount > HeavenCount;

	FString Reflection;
	if (bSelfToHeaven && bHarsh)
	{
		Reflection = FString::Printf(TEXT("You condemned %d souls, yet spared yourself. Perhaps every judge believes they are the exception."), HellCount);
	}
	else if (bSelfToHeaven)
	{
		Reflection = TEXT("You showed mercy, and you asked for mercy in return. Perhaps that is all justice ever was.");
	}
	else if (bHarsh)
	{
		Reflection = TEXT("You held yourself to the same hard law you held them to. Consistent. But was it just, or only consistent?");
	}
	else
	{
		Reflection = TEXT("You forgave nearly everyone but yourself. Grace is easiest to give, and hardest to receive.");
	}

	RecordPanel->SetPanelVisible(false);
	TestimonyPanel->SetPanelVisible(false);
	CenterPanel->SetPanelVisible(true);
	CenterPanel->SetContent(TEXT("JUDGEMENT IS PASSED"),
		Reflection +
		TEXT("\n\nEvery soul you met carried a reason. Every verdict you gave carried one too. ")
		TEXT("Nobody here was simply good, or simply evil, and neither, it turns out, are you.\n\n")
		TEXT("Purgatory was never a place for them.\nIt was a place for you.\n\n")
		TEXT("Thank you for playing PURGATORY."));
	ShowContinue(TEXT("BEGIN AGAIN"));
}

void APurgatoryDirector::Restart()
{
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

// ---------------------------------------------------------------------------------------------
// Settings menu. Opening it pauses the world (souls, timers, typewriters); the pawn, these buttons
// and the ambience keep running so the player can point, click and hear volume changes.

void APurgatoryDirector::BuildSettingsMenu()
{
	SettingsPanel = MakePanel(FVector(205.f, 0.f, 165.f), 200.f, 190.f, 40, 8.f, PaleAccent);
	SettingsPanel->SetTickableWhenPaused(true);
	SettingsPanel->SetContent(TEXT("SETTINGS"), TEXT(""), false);

	// All menu buttons share the panel's facing so the grid stays flat and evenly spaced.
	const FRotator PanelFacing = PurgatoryVisuals::FaceToward(FVector(205.f, 0.f, 165.f), Viewer);
	auto Add = [this, PanelFacing](int32 Id, float Y, float Z, float W, float H, const FLinearColor& Color)
	{
		APurgatoryButton* B = MakeButton(Id, FVector(196.f, Y, Z), TEXT(""), Color, W, H);
		B->SetActorRotation(PanelFacing);
		B->SetTickableWhenPaused(true);
		SettingsButtons.Add(B);
	};

	// Three volume rows:  [-]  [ MASTER 80% ]  [+]
	const int32 Rows[3] = { Btn_MasterDown, Btn_MusicDown, Btn_EffectsDown };
	for (int32 r = 0; r < 3; ++r)
	{
		const float Z = 224.f - 20.f * r;
		Add(Rows[r], -76.f, Z, 24.f, 16.f, MenuColor);
		Add(Rows[r] + 1, 0.f, Z, 114.f, 16.f, MenuColor);
		Add(Rows[r] + 2, 76.f, Z, 24.f, 16.f, MenuColor);
	}
	Add(Btn_SnapTurn, -46.f, 160.f, 86.f, 16.f, MenuColor);
	Add(Btn_Haptics, 46.f, 160.f, 86.f, 16.f, MenuColor);
	Add(Btn_GameSpeed, -46.f, 140.f, 86.f, 16.f, MenuColor);
	Add(Btn_TextSpeed, 46.f, 140.f, 86.f, 16.f, MenuColor);
	Add(Btn_Recenter, 0.f, 120.f, 120.f, 16.f, MenuColor);
	Add(Btn_Resume, -72.f, 94.f, 44.f, 18.f, ContinueColor);
	Add(Btn_Restart, -24.f, 94.f, 44.f, 18.f, RestartColor);
	Add(Btn_MainMenu, 24.f, 94.f, 44.f, 18.f, MenuColor);
	Add(Btn_Quit, 72.f, 94.f, 44.f, 18.f, QuitColor);
	RefreshSettingsLabels();
}

APurgatoryButton* APurgatoryDirector::SettingsMenuButton(int32 Id) const
{
	for (APurgatoryButton* B : SettingsButtons)
	{
		if (B && B->GetId() == Id)
		{
			return B;
		}
	}
	return nullptr;
}

void APurgatoryDirector::RefreshSettingsLabels()
{
	const FPurgatorySettings& S = FPurgatorySettings::Get();
	auto Set = [this](int32 Id, const FString& Label)
	{
		if (APurgatoryButton* B = SettingsMenuButton(Id))
		{
			B->SetLabel(Label);
		}
	};
	auto Pct = [](float V) { return FMath::RoundToInt(V * 100.f); };
	for (const int32 Id : { (int32)Btn_MasterDown, (int32)Btn_MusicDown, (int32)Btn_EffectsDown })
	{
		Set(Id, TEXT("-"));
		Set(Id + 2, TEXT("+"));
	}
	Set(Btn_Master, FString::Printf(TEXT("MASTER  %d%%"), Pct(S.MasterVolume)));
	Set(Btn_Music, FString::Printf(TEXT("MUSIC  %d%%"), Pct(S.MusicVolume)));
	Set(Btn_Effects, FString::Printf(TEXT("EFFECTS  %d%%"), Pct(S.EffectsVolume)));
	Set(Btn_SnapTurn, FString::Printf(TEXT("TURN  %d DEG"), S.SnapTurnDegrees));
	Set(Btn_Haptics, S.bHaptics ? TEXT("VIBRATION  ON") : TEXT("VIBRATION  OFF"));
	Set(Btn_TextSpeed, TEXT("TEXT  ") + S.TextSpeedName());
	Set(Btn_GameSpeed, TEXT("GAME SPEED  ") + S.GameSpeedName());
	Set(Btn_MainMenu, TEXT("MAIN MENU"));
	Set(Btn_Recenter, TEXT("RE-CENTRE VIEW"));
	Set(Btn_Resume, TEXT("RESUME"));
	Set(Btn_Restart, TEXT("RESTART"));
	Set(Btn_Quit, TEXT("QUIT"));
}

void APurgatoryDirector::ToggleSettings()
{
	if (bSettingsOpen)
	{
		CloseSettings();
	}
	else
	{
		OpenSettings();
	}
}

void APurgatoryDirector::OpenSettings()
{
	if (bSettingsOpen)
	{
		return;
	}
	bSettingsOpen = true;

	// Tuck away whatever gameplay choices were showing so they can't be pressed or block the menu.
	HiddenBySettings.Reset();
	TArray<APurgatoryButton*> Gameplay = { ContinueButton, HeavenButton, HellButton, SettingsButton, MenuQuitButton };
	for (APurgatoryButton* B : InquiryButtons)
	{
		Gameplay.Add(B);
	}
	for (APurgatoryButton* B : Gameplay)
	{
		if (B && B->IsButtonEnabled())
		{
			HiddenBySettings.Add(B);
			B->SetButtonEnabled(false);
		}
	}

	RefreshSettingsLabels();
	SettingsPanel->SetPanelVisible(true);
	for (APurgatoryButton* B : SettingsButtons)
	{
		// On the title screen there is no round to restart or menu to return to.
		const bool bGameOnly = B->GetId() == Btn_Restart || B->GetId() == Btn_MainMenu;
		B->SetButtonEnabled(!(bMenuMode && bGameOnly));
	}
	UGameplayStatics::SetGamePaused(this, true);
}

void APurgatoryDirector::CloseSettings()
{
	if (!bSettingsOpen)
	{
		return;
	}
	bSettingsOpen = false;
	FPurgatorySettings::Get().Save();

	SettingsPanel->SetPanelVisible(false);
	for (APurgatoryButton* B : SettingsButtons)
	{
		B->SetButtonEnabled(false);
	}
	for (const TWeakObjectPtr<APurgatoryButton>& B : HiddenBySettings)
	{
		if (B.IsValid())
		{
			B->SetButtonEnabled(true);
		}
	}
	HiddenBySettings.Reset();
	UGameplayStatics::SetGamePaused(this, false);
	ApplyGameSpeed();
}

void APurgatoryDirector::HandleSettingsButton(int32 Id)
{
	FPurgatorySettings& S = FPurgatorySettings::Get();
	switch (Id)
	{
	case Btn_Settings: OpenSettings(); return;
	case Btn_Resume: CloseSettings(); return;
	case Btn_Restart: S.Save(); Restart(); return;
	case Btn_MainMenu:
		S.Save();
		UGameplayStatics::SetGamePaused(this, false);
		UGameplayStatics::OpenLevel(this, FName(TEXT("MainMenu")));
		return;
	case Btn_Quit:
		S.Save();
		UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false);
		return;
	case Btn_Recenter:
		if (APurgatoryPawn* Pawn = Cast<APurgatoryPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Pawn->Recenter();
		}
		return;

	case Btn_MasterDown: S.MasterVolume = FPurgatorySettings::StepVolume(S.MasterVolume, -1, false); break;
	case Btn_MasterUp: S.MasterVolume = FPurgatorySettings::StepVolume(S.MasterVolume, 1, false); break;
	case Btn_Master: S.MasterVolume = FPurgatorySettings::StepVolume(S.MasterVolume, 1, true); break;
	case Btn_MusicDown: S.MusicVolume = FPurgatorySettings::StepVolume(S.MusicVolume, -1, false); break;
	case Btn_MusicUp: S.MusicVolume = FPurgatorySettings::StepVolume(S.MusicVolume, 1, false); break;
	case Btn_Music: S.MusicVolume = FPurgatorySettings::StepVolume(S.MusicVolume, 1, true); break;
	case Btn_EffectsDown: S.EffectsVolume = FPurgatorySettings::StepVolume(S.EffectsVolume, -1, false); break;
	case Btn_EffectsUp: S.EffectsVolume = FPurgatorySettings::StepVolume(S.EffectsVolume, 1, false); break;
	case Btn_Effects: S.EffectsVolume = FPurgatorySettings::StepVolume(S.EffectsVolume, 1, true); break;
	case Btn_SnapTurn: S.CycleSnapTurn(); break;
	case Btn_Haptics: S.bHaptics = !S.bHaptics; break;
	case Btn_TextSpeed: S.CycleTextSpeed(); break;
	case Btn_GameSpeed: S.CycleGameSpeed(); break;
	default: return;
	}

	if (Ambience)
	{
		Ambience->SetVolumeMultiplier(FMath::Max(S.MusicGain(), 0.001f));
	}
	RefreshSettingsLabels();
}
