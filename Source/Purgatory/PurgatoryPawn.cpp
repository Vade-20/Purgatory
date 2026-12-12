#include "PurgatoryPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MotionControllerComponent.h"
#include "PurgatoryButton.h"
#include "PurgatoryDirector.h"
#include "PurgatorySettings.h"
#include "PurgatoryVisuals.h"
#include "TimerManager.h"

namespace
{
	const float LaserRange = 3000.f;
	const float DesktopEyeHeight = 170.f;
	const FLinearColor LaserIdle(0.55f, 0.6f, 1.f);
	const FLinearColor LaserHot(1.f, 0.9f, 0.6f);
}

APurgatoryPawn::APurgatoryPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	// The settings menu pauses the world; the player's hands and pointer must keep working.
	PrimaryActorTick.bTickEvenWhenPaused = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	PawnRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PawnRoot"));
	SetRootComponent(PawnRoot);

	VROrigin = CreateDefaultSubobject<USceneComponent>(TEXT("VROrigin"));
	VROrigin->SetupAttachment(PawnRoot);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(VROrigin);

	LeftAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("LeftAim"));
	LeftAim->SetupAttachment(VROrigin);
	LeftAim->SetTrackingMotionSource(FName(TEXT("LeftAim")));

	RightAim = CreateDefaultSubobject<UMotionControllerComponent>(TEXT("RightAim"));
	RightAim->SetupAttachment(VROrigin);
	RightAim->SetTrackingMotionSource(FName(TEXT("RightAim")));
	LeftAim->PrimaryComponentTick.bTickEvenWhenPaused = true;
	RightAim->PrimaryComponentTick.bTickEvenWhenPaused = true;

	auto MakePart = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(Parent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		return C;
	};

	LeftHand = MakePart(TEXT("LeftHand"), LeftAim);
	RightHand = MakePart(TEXT("RightHand"), RightAim);
	LeftLaser = MakePart(TEXT("LeftLaser"), LeftAim);
	RightLaser = MakePart(TEXT("RightLaser"), RightAim);
	// Dots are positioned in world space every frame.
	LeftDot = MakePart(TEXT("LeftDot"), PawnRoot);
	RightDot = MakePart(TEXT("RightDot"), PawnRoot);
	LeftDot->SetUsingAbsoluteLocation(true);
	RightDot->SetUsingAbsoluteLocation(true);

	LeftPointer.bRight = false;
	RightPointer.bRight = true;
}

void APurgatoryPawn::BeginPlay()
{
	Super::BeginPlay();

	// The Arbiter always stands at the centre of the dais, floor level, facing the souls.
	// (With no PlayerStart in the map, the editor's VR Preview would otherwise spawn the pawn
	// wherever the editor camera was - usually high above the platform.)
	SetActorLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);

	bVR = UHeadMountedDisplayFunctionLibrary::IsHeadMountedDisplayEnabled();

	UStaticMesh* Sphere = PurgatoryVisuals::GetShape(EPurgShape::Sphere);
	UStaticMesh* Cylinder = PurgatoryVisuals::GetShape(EPurgShape::Cylinder);

	UMaterialInstanceDynamic* OrbMID = PurgatoryVisuals::MakeGlow(this, LaserIdle, 3.f);
	UMaterialInstanceDynamic* DotMID = PurgatoryVisuals::MakeGlow(this, FLinearColor(1.f, 0.95f, 0.85f), 8.f);
	LeftLaserMID = PurgatoryVisuals::MakeGlow(this, LaserIdle, 2.f);
	RightLaserMID = PurgatoryVisuals::MakeGlow(this, LaserIdle, 2.f);

	for (UStaticMeshComponent* Hand : { LeftHand.Get(), RightHand.Get() })
	{
		Hand->SetStaticMesh(Sphere);
		Hand->SetRelativeScale3D(FVector(0.07f, 0.05f, 0.05f));
		Hand->SetMaterial(0, OrbMID);
	}
	for (UStaticMeshComponent* Laser : { LeftLaser.Get(), RightLaser.Get() })
	{
		Laser->SetStaticMesh(Cylinder);
		// Cylinder axis is Z; pitch -90 lays it along the controller's forward (+X).
		Laser->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	}
	LeftLaser->SetMaterial(0, LeftLaserMID);
	RightLaser->SetMaterial(0, RightLaserMID);
	for (UStaticMeshComponent* Dot : { LeftDot.Get(), RightDot.Get() })
	{
		Dot->SetStaticMesh(Sphere);
		Dot->SetMaterial(0, DotMID);
		Dot->SetRelativeScale3D(FVector(bVR ? 0.025f : 0.012f));
	}

	if (bVR)
	{
		// Floor-level origin. If the runtime falls back to an eye-level space, ApplyRecenter lifts the view.
		UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
		Camera->bUsePawnControlRotation = false;
	}
	else
	{
		Camera->SetRelativeLocation(FVector(0.f, 0.f, DesktopEyeHeight));
		Camera->bUsePawnControlRotation = true;
		for (UStaticMeshComponent* C : { LeftHand.Get(), RightHand.Get(), LeftLaser.Get(), RightLaser.Get(), LeftDot.Get() })
		{
			C->SetVisibility(false);
		}
	}

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (!bVR)
		{
			PC->SetControlRotation(FRotator(-12.f, 0.f, 0.f));
		}
	}
}

void APurgatoryPawn::PawnClientRestart()
{
	Super::PawnClientRestart();

	// Default mapping contexts (DefaultInput.ini) normally add this already; adding it again is harmless.
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (ULocalPlayer* LP = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Sub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				if (UInputMappingContext* IMC = LoadObject<UInputMappingContext>(nullptr, TEXT("/Game/Purgatory/Input/IMC_Purgatory.IMC_Purgatory")))
				{
					Sub->AddMappingContext(IMC, 0);
				}
			}
		}
	}
}

void APurgatoryPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		UE_LOG(LogTemp, Error, TEXT("PURGATORY: Enhanced Input component missing - check Config/DefaultInput.ini"));
		return;
	}

	IA_SelectRight = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_SelectRight.IA_SelectRight"));
	IA_SelectLeft = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_SelectLeft.IA_SelectLeft"));
	IA_Look = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_Look.IA_Look"));
	IA_Turn = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_Turn.IA_Turn"));
	IA_Recenter = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_Recenter.IA_Recenter"));
	IA_Menu = LoadObject<UInputAction>(nullptr, TEXT("/Game/Purgatory/Input/IA_Menu.IA_Menu"));

	if (IA_SelectRight)
	{
		EIC->BindAction(IA_SelectRight, ETriggerEvent::Started, this, &APurgatoryPawn::OnSelectRight);
	}
	if (IA_SelectLeft)
	{
		EIC->BindAction(IA_SelectLeft, ETriggerEvent::Started, this, &APurgatoryPawn::OnSelectLeft);
	}
	if (IA_Look)
	{
		EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APurgatoryPawn::OnLook);
	}
	if (IA_Turn)
	{
		EIC->BindAction(IA_Turn, ETriggerEvent::Triggered, this, &APurgatoryPawn::OnTurn);
	}
	if (IA_Recenter)
	{
		EIC->BindAction(IA_Recenter, ETriggerEvent::Started, this, &APurgatoryPawn::OnRecenter);
	}
	if (IA_Menu)
	{
		EIC->BindAction(IA_Menu, ETriggerEvent::Started, this, &APurgatoryPawn::OnMenu);
	}
}

void APurgatoryPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TurnCooldown = FMath::Max(0.f, TurnCooldown - DeltaSeconds);

	for (int32 h = 0; h < 2; ++h)
	{
		if (HapticTime[h] > 0.f)
		{
			HapticTime[h] -= DeltaSeconds;
			if (HapticTime[h] <= 0.f)
			{
				if (APlayerController* PC = Cast<APlayerController>(GetController()))
				{
					PC->SetHapticsByValue(0.f, 0.f, h == 1 ? EControllerHand::Right : EControllerHand::Left);
				}
			}
		}
	}

	if (bVR)
	{
		// Calibrate once the headset has been on the player's head for a moment
		// (not while it is still sitting on a desk at startup).
		if (!bCalibrated)
		{
			const EHMDWornState::Type Worn = UHeadMountedDisplayFunctionLibrary::GetHMDWornState();
			WornTime = (Worn == EHMDWornState::NotWorn) ? 0.f : WornTime + DeltaSeconds;
			if (WornTime > 1.5f)
			{
				bCalibrated = true;
				Recenter();
			}
		}
		else if (bPendingRecenter)
		{
			bPendingRecenter = false;
			ApplyRecenter();
		}

		UpdatePointer(LeftPointer, LeftAim->GetComponentLocation(), LeftAim->GetForwardVector(), LeftLaser, LeftDot, LeftLaserMID);
		UpdatePointer(RightPointer, RightAim->GetComponentLocation(), RightAim->GetForwardVector(), RightLaser, RightDot, RightLaserMID);
	}
	else
	{
		UpdatePointer(RightPointer, Camera->GetComponentLocation(), Camera->GetForwardVector(), nullptr, RightDot, nullptr);
	}
}

void APurgatoryPawn::UpdatePointer(FPointer& Pointer, const FVector& Start, const FVector& Dir, UStaticMeshComponent* Laser, UStaticMeshComponent* Dot, UMaterialInstanceDynamic* LaserMID)
{
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PurgatoryPointer), false, this);
	const FVector End = Start + Dir * LaserRange;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	APurgatoryButton* NewHover = bHit ? Cast<APurgatoryButton>(Hit.GetActor()) : nullptr;
	if (NewHover && !NewHover->IsButtonEnabled())
	{
		NewHover = nullptr;
	}

	APurgatoryButton* OldHover = Pointer.Hovered.Get();
	if (OldHover != NewHover)
	{
		FPointer& Other = Pointer.bRight ? LeftPointer : RightPointer;
		if (OldHover && Other.Hovered.Get() != OldHover)
		{
			OldHover->SetHovered(false);
		}
		if (NewHover)
		{
			NewHover->SetHovered(true);
			Buzz(Pointer.bRight, 0.25f, 0.04f);
			PurgatoryAudio::Play(this, EPurgSound::Hover, 0.6f, true);
		}
		Pointer.Hovered = NewHover;
	}

	// Short laser when idle, full length to whatever it touches when pointing at a choice.
	const float Length = bHit ? Hit.Distance : (NewHover ? LaserRange : 250.f);
	if (Laser)
	{
		Laser->SetRelativeLocation(FVector(Length * 0.5f, 0.f, 0.f));
		Laser->SetRelativeScale3D(FVector(0.004f, 0.004f, Length / 100.f));
		PurgatoryVisuals::SetGlow(LaserMID, NewHover ? LaserHot : LaserIdle, NewHover ? 6.f : 1.5f);
	}
	if (Dot)
	{
		const FVector DotPos = bHit ? Hit.ImpactPoint - Dir * 0.5f : Start + Dir * (bVR ? 250.f : 120.f);
		Dot->SetWorldLocation(DotPos);
	}
}

void APurgatoryPawn::Select(FPointer& Pointer)
{
	if (APurgatoryButton* Button = Pointer.Hovered.Get())
	{
		Buzz(Pointer.bRight, 0.8f, 0.12f);
		PurgatoryAudio::Play(this, EPurgSound::Click, 1.f, true);
		Button->Press();
	}
}

void APurgatoryPawn::Buzz(bool bRight, float Amplitude, float Seconds)
{
	if (!bVR || !FPurgatorySettings::Get().bHaptics)
	{
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}
	// Stopped from Tick rather than a timer: timers freeze while the settings menu pauses the game.
	PC->SetHapticsByValue(0.6f, Amplitude, bRight ? EControllerHand::Right : EControllerHand::Left);
	HapticTime[bRight ? 1 : 0] = Seconds;
}

void APurgatoryPawn::OnSelectRight(const FInputActionValue& Value)
{
	Select(RightPointer);
}

void APurgatoryPawn::OnSelectLeft(const FInputActionValue& Value)
{
	Select(LeftPointer);
}

void APurgatoryPawn::OnLook(const FInputActionValue& Value)
{
	if (bVR)
	{
		return;
	}
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		const FVector2D Delta = Value.Get<FVector2D>();
		FRotator R = PC->GetControlRotation();
		R.Yaw += Delta.X * 2.5f;
		R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch) + Delta.Y * 2.5, -80.0, 80.0);
		PC->SetControlRotation(R);
	}
}

void APurgatoryPawn::OnRecenter(const FInputActionValue& Value)
{
	if (bVR)
	{
		Recenter();
	}
}

void APurgatoryPawn::OnMenu(const FInputActionValue& Value)
{
	if (APurgatoryDirector* Director = Cast<APurgatoryDirector>(UGameplayStatics::GetActorOfClass(this, APurgatoryDirector::StaticClass())))
	{
		Director->ToggleSettings();
		PurgatoryAudio::Play(this, EPurgSound::Click, 1.f, true);
	}
}

void APurgatoryPawn::Recenter()
{
	if (!bVR)
	{
		// Desktop: just look straight ahead at the bench again.
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->SetControlRotation(FRotator(-12.f, 0.f, 0.f));
		}
		return;
	}

	// Yaw first; the position fix is applied next frame once the camera has the new pose.
	UHeadMountedDisplayFunctionLibrary::ResetOrientationAndPosition(0.f, EOrientPositionSelector::Orientation);
	bPendingRecenter = true;
}

void APurgatoryPawn::ApplyRecenter()
{
	// Camera's relative location is the raw head pose inside tracking space.
	const FVector Head = Camera->GetRelativeLocation();
	FVector Offset(-Head.X, -Head.Y, 0.f);
	// Only lift the view if the runtime really gave us an eye-level origin (no floor tracking).
	// A floor-level origin already puts the eyes at the player's real height, even if the headset
	// happened to be sitting low on a desk at the moment of calibration.
	const EHMDTrackingOrigin::Type Origin = UHeadMountedDisplayFunctionLibrary::GetTrackingOrigin();
	const bool bEyeLevelOrigin = (Origin == EHMDTrackingOrigin::Local || Origin == EHMDTrackingOrigin::View);
	if (bEyeLevelOrigin && FMath::Abs(Head.Z) < 50.f)
	{
		Offset.Z = 165.f - Head.Z;
	}
	VROrigin->SetRelativeLocation(Offset);
	UE_LOG(LogTemp, Display, TEXT("PURGATORY: recentred VR origin, tracking origin %d, head was %s, offset %s, pawn at %s"),
		(int32)Origin, *Head.ToString(), *Offset.ToString(), *GetActorLocation().ToString());
}

void APurgatoryPawn::OnTurn(const FInputActionValue& Value)
{
	const float X = Value.Get<float>();
	if (!bVR || TurnCooldown > 0.f || FMath::Abs(X) < 0.7f)
	{
		return;
	}
	// Snap turn around the player's head, not the play-space origin.
	const FVector Pivot = Camera->GetComponentLocation();
	const float Degrees = static_cast<float>(FPurgatorySettings::Get().SnapTurnDegrees);
	const FRotator Delta(0.f, X > 0.f ? Degrees : -Degrees, 0.f);
	const FVector Offset = GetActorLocation() - Pivot;
	SetActorLocation(Pivot + Delta.RotateVector(Offset));
	AddActorWorldRotation(Delta);
	TurnCooldown = 0.35f;
}
