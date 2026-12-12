#include "PurgatorySoul.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PurgatoryEnvironment.h"
#include "PurgatoryVisuals.h"

APurgatorySoul::APurgatorySoul()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Body);
	Light->SetRelativeLocation(FVector(40.f, 0.f, 140.f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(6.f);
	Light->SetAttenuationRadius(450.f);
	Light->SetCastShadows(false);
}

void APurgatorySoul::Init(const FLinearColor& InTint)
{
	Tint = InTint;

	SpiritMID = PurgatoryVisuals::MakeGhost(this, Tint, 2.2f, 0.55f, 1.f);
	CoreMID = PurgatoryVisuals::MakeGhost(this, Tint, 3.f, 0.12f, 0.f);
	EyeMID = PurgatoryVisuals::MakeGlow(this, FLinearColor(1.f, 0.97f, 0.9f), 6.f);
	WispMID = PurgatoryVisuals::MakeGlow(this, Tint, 5.f);

	using namespace PurgatoryVisuals;
	// Robe (cone, wide at the hem), torso, hood/head, a faint inner core, and two bright eyes.
	AddMesh(this, Body, EPurgShape::Cone, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 55.f), FVector(0.85f, 0.85f, 1.1f)), SpiritMID);
	AddMesh(this, Body, EPurgShape::Sphere, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 112.f), FVector(0.5f, 0.6f, 0.75f)), SpiritMID);
	AddMesh(this, Body, EPurgShape::Sphere, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 162.f), FVector(0.36f, 0.34f, 0.42f)), SpiritMID);
	AddMesh(this, Body, EPurgShape::Sphere, FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 118.f), FVector(0.22f, 0.22f, 0.3f)), CoreMID);
	for (const float Y : { -6.5f, 6.5f })
	{
		AddMesh(this, Body, EPurgShape::Sphere, FTransform(FRotator::ZeroRotator, FVector(15.f, Y, 165.f), FVector(0.035f, 0.035f, 0.02f)), EyeMID);
	}

	for (int32 i = 0; i < 4; ++i)
	{
		Wisps.Add(AddMesh(this, Body, EPurgShape::Sphere, FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(0.05f)), WispMID));
	}

	Light->SetLightColor(Tint);
}

void APurgatorySoul::Approach(const FVector& Target, float InDuration, FSoulEvent OnArrived)
{
	Start = GetActorLocation();
	End = Target;
	P1 = FMath::Lerp(Start, End, 0.33f) + FVector(0.f, 0.f, 40.f);
	P2 = FMath::Lerp(Start, End, 0.66f) + FVector(0.f, 0.f, 20.f);
	Duration = InDuration;
	T = 0.f;
	Pending = OnArrived;
	State = EState::Approaching;
	SetFade(0.f);
}

void APurgatorySoul::Depart(bool bHeaven, FSoulEvent OnDone)
{
	Start = GetActorLocation();
	T = 0.f;
	Pending = OnDone;
	if (bHeaven)
	{
		// Up the stairs and through the door of light.
		const FVector Gate = APurgatoryEnvironment::HeavenDoor;
		P1 = FVector(Start.X - 60.f, -500.f, 60.f);
		P2 = FVector(Gate.X, Gate.Y + 350.f, Gate.Z - 150.f);
		End = Gate;
		Duration = 6.5f;
		State = EState::Ascending;
		Light->SetLightColor(FLinearColor(1.f, 0.85f, 0.55f));
	}
	else
	{
		// Down the broken path and into the pit.
		const FVector Pit = APurgatoryEnvironment::HellPit;
		P1 = FVector(Start.X - 40.f, 450.f, -20.f);
		P2 = FVector(Pit.X, Pit.Y - 350.f, 40.f);
		End = Pit + FVector(0.f, 0.f, -700.f);
		Duration = 6.f;
		State = EState::Falling;
		Light->SetLightColor(FLinearColor(1.f, 0.25f, 0.08f));
	}
}

FVector APurgatorySoul::Bezier(const FVector& A, const FVector& B, const FVector& C, const FVector& D, float U)
{
	const float V = 1.f - U;
	return V * V * V * A + 3.f * V * V * U * B + 3.f * V * U * U * C + U * U * U * D;
}

void APurgatorySoul::SetFade(float Alpha)
{
	PurgatoryVisuals::SetOpacity(SpiritMID, 0.55f * Alpha);
	PurgatoryVisuals::SetOpacity(CoreMID, 0.12f * Alpha);
	PurgatoryVisuals::SetGlow(EyeMID, FLinearColor(1.f, 0.97f, 0.9f), 6.f * Alpha);
	PurgatoryVisuals::SetGlow(WispMID, Tint, 5.f * Alpha);
	Light->SetIntensity(6.f * Alpha);
}

void APurgatorySoul::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	// Hover, breathe, and orbiting wisps.
	Body->SetRelativeLocation(FVector(0.f, 0.f, 8.f + 5.f * FMath::Sin(Age * 1.4f)));
	for (int32 i = 0; i < Wisps.Num(); ++i)
	{
		const float A = Age * (0.9f + 0.15f * i) + i * UE_HALF_PI;
		const float R = 45.f + 10.f * FMath::Sin(Age + i);
		Wisps[i]->SetRelativeLocation(FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 60.f + 50.f * i + 15.f * FMath::Sin(Age * 2.f + i)));
	}

	switch (State)
	{
	case EState::Approaching:
	{
		T = FMath::Min(1.f, T + DeltaSeconds / Duration);
		const float E = FMath::InterpEaseInOut(0.f, 1.f, T, 2.f);
		SetActorLocation(Bezier(Start, P1, P2, End, E));
		SetFade(FMath::Min(1.f, T * 3.f));
		if (T >= 1.f)
		{
			State = EState::Waiting;
			FSoulEvent Done = Pending;
			Pending.Unbind();
			Done.ExecuteIfBound();
		}
		break;
	}
	case EState::Ascending:
	case EState::Falling:
	{
		T = FMath::Min(1.f, T + DeltaSeconds / Duration);
		const float E = FMath::InterpEaseInOut(0.f, 1.f, T, 2.f);
		SetActorLocation(Bezier(Start, P1, P2, End, E));
		SetFade(FMath::Clamp((1.f - T) / 0.35f, 0.f, 1.f));
		const float S = State == EState::Ascending ? FMath::Lerp(1.f, 0.6f, E) : FMath::Lerp(1.f, 0.8f, E);
		Body->SetRelativeScale3D(FVector(S));
		if (T >= 1.f)
		{
			FSoulEvent Done = Pending;
			Pending.Unbind();
			Done.ExecuteIfBound();
			Destroy();
			return;
		}
		break;
	}
	default:
		break;
	}

	// Always face the judge (yaw only) while waiting or approaching; face the destination when leaving.
	FVector Facing = LookTarget - GetActorLocation();
	if (State == EState::Ascending || State == EState::Falling)
	{
		Facing = End - GetActorLocation();
	}
	Facing.Z = 0.f;
	if (!Facing.IsNearlyZero())
	{
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing.Rotation(), DeltaSeconds, 3.f));
	}
}
