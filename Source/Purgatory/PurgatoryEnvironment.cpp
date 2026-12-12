#include "PurgatoryEnvironment.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PurgatorySettings.h"

// Player stands at the origin facing +X. Heaven is to the left (-Y), Hell to the right (+Y).
const FVector APurgatoryEnvironment::HeavenDoor(650.f, -1760.f, 1080.f);
const FVector APurgatoryEnvironment::HellPit(650.f, 1750.f, 0.f);
const float APurgatoryEnvironment::GateX = 2850.f;

namespace
{
	const FLinearColor Gold(1.f, 0.78f, 0.42f);
	const FLinearColor Ember(1.f, 0.22f, 0.04f);
	const FLinearColor Violet(0.55f, 0.45f, 1.f);
	const FLinearColor Pale(0.7f, 0.8f, 1.f);
}

APurgatoryEnvironment::APurgatoryEnvironment()
{
	PrimaryActorTick.bCanEverTick = true;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

void APurgatoryEnvironment::BeginPlay()
{
	Super::BeginPlay();
	BuildAtmosphere();
	BuildDais();
	if (bMenuMode)
	{
		BuildTitleHall();
		BuildMotes();
		return;
	}
	BuildHeaven();
	BuildHell();
	BuildBridgeAndGate();
	BuildEye();
	BuildMotes();
}

// ---------------------------------------------------------------------------------------------
// Helpers

UInstancedStaticMeshComponent* APurgatoryEnvironment::AddISM(USceneComponent* Parent, EPurgShape Shape, UMaterialInterface* Material)
{
	UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this);
	ISM->SetStaticMesh(PurgatoryVisuals::GetShape(Shape));
	ISM->SetMobility(EComponentMobility::Movable);
	ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ISM->SetCastShadow(false);
	ISM->SetMaterial(0, Material);
	ISM->SetupAttachment(Parent ? Parent : Root.Get());
	ISM->RegisterComponent();
	AddInstanceComponent(ISM);
	return ISM;
}

UStaticMeshComponent* APurgatoryEnvironment::Mesh(EPurgShape Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale, UMaterialInterface* Material, USceneComponent* Parent)
{
	return PurgatoryVisuals::AddMesh(this, Parent ? Parent : Root.Get(), Shape, FTransform(Rot, Loc, Scale), Material);
}

UPointLightComponent* APurgatoryEnvironment::AddLight(const FVector& Loc, const FLinearColor& Color, float Candela, float Radius)
{
	UPointLightComponent* L = NewObject<UPointLightComponent>(this);
	L->SetupAttachment(Root);
	L->SetRelativeLocation(Loc);
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Candelas);
	L->SetIntensity(Candela);
	L->SetLightColor(Color);
	L->SetAttenuationRadius(Radius);
	L->SetCastShadows(false);
	L->RegisterComponent();
	AddInstanceComponent(L);
	return L;
}

UMaterialInstanceDynamic* APurgatoryEnvironment::Solid(const FLinearColor& Color)
{
	// The engine's lit shape material, tinted. Lit surfaces pick up the gate and pit lights.
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Base, this);
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
	return MID;
}

// ---------------------------------------------------------------------------------------------
// Atmosphere: fog, moonlight, exposure, bloom

void APurgatoryEnvironment::BuildAtmosphere()
{
	UWorld* World = GetWorld();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>(FVector(0.f, 0.f, -400.f), FRotator::ZeroRotator, Params))
	{
		UExponentialHeightFogComponent* F = Fog->GetComponent();
		F->SetMobility(EComponentMobility::Movable);
		F->SetFogDensity(0.045f);
		F->SetFogHeightFalloff(0.08f);
		F->SetFogInscatteringColor(FLinearColor(0.05f, 0.035f, 0.1f));
		F->SetDirectionalInscatteringColor(FLinearColor(0.12f, 0.08f, 0.2f));
		F->SetDirectionalInscatteringExponent(6.f);
		F->SetStartDistance(150.f);
		F->SetFogMaxOpacity(1.f);
	}

	if (ADirectionalLight* Moon = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-38.f, 160.f, 0.f), Params))
	{
		if (UDirectionalLightComponent* D = Cast<UDirectionalLightComponent>(Moon->GetLightComponent()))
		{
			D->SetMobility(EComponentMobility::Movable);
			D->SetIntensity(0.8f);
			D->SetLightColor(FLinearColor(0.55f, 0.6f, 1.f));
			D->SetCastShadows(false);
		}
	}

	if (APostProcessVolume* PPV = World->SpawnActor<APostProcessVolume>(FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		PPV->bUnbound = true;
		FPostProcessSettings& S = PPV->Settings;
		S.bOverride_AutoExposureMethod = true;
		S.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
		S.bOverride_AutoExposureApplyPhysicalCameraExposure = true;
		S.AutoExposureApplyPhysicalCameraExposure = 0;
		S.bOverride_AutoExposureBias = true;
		S.AutoExposureBias = 0.5f;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 1.1f;
		S.bOverride_BloomThreshold = true;
		S.BloomThreshold = 0.8f;
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.55f;
	}

	// Cool overhead light so the dais and bench read as solid objects.
	AddLight(FVector(60.f, 0.f, 380.f), FLinearColor(0.6f, 0.65f, 1.f), 40.f, 900.f);
}

// ---------------------------------------------------------------------------------------------
// The judge's dais and bench

void APurgatoryEnvironment::BuildDais()
{
	UMaterialInstanceDynamic* Stone = Solid(FLinearColor(0.05f, 0.045f, 0.06f));
	UMaterialInstanceDynamic* Trim = PurgatoryVisuals::MakeGlow(this, Violet, 2.5f);

	// Floating disc with a tapering underside.
	Mesh(EPurgShape::Cylinder, FVector(0.f, 0.f, -10.f), FRotator::ZeroRotator, FVector(5.2f, 5.2f, 0.2f), Stone);
	Mesh(EPurgShape::Cone, FVector(0.f, 0.f, -170.f), FRotator(180.f, 0.f, 0.f), FVector(5.0f, 5.0f, 3.0f), Stone);

	// Two rings of runes, slowly turning.
	RunePivot = NewObject<USceneComponent>(this);
	RunePivot->SetupAttachment(Root);
	RunePivot->RegisterComponent();
	AddInstanceComponent(RunePivot);
	UInstancedStaticMeshComponent* Runes = AddISM(RunePivot, EPurgShape::Cube, Trim);
	for (int32 i = 0; i < 48; ++i)
	{
		const float A = UE_TWO_PI * i / 48.f;
		Runes->AddInstance(FTransform(FRotator(0.f, FMath::RadiansToDegrees(A), 0.f), FVector(FMath::Cos(A) * 245.f, FMath::Sin(A) * 245.f, 1.f), FVector(0.03f, (i % 3 == 0) ? 0.14f : 0.07f, 0.01f)));
	}
	for (int32 i = 0; i < 24; ++i)
	{
		const float A = UE_TWO_PI * i / 24.f;
		Runes->AddInstance(FTransform(FRotator(0.f, FMath::RadiansToDegrees(A) + 45.f, 0.f), FVector(FMath::Cos(A) * 160.f, FMath::Sin(A) * 160.f, 1.f), FVector(0.05f, 0.05f, 0.01f)));
	}

	// The judgement bench in front of the Arbiter.
	Mesh(EPurgShape::Cube, FVector(135.f, 0.f, 44.f), FRotator::ZeroRotator, FVector(0.35f, 1.5f, 0.88f), Stone);
	Mesh(EPurgShape::Cube, FVector(135.f, 0.f, 89.f), FRotator::ZeroRotator, FVector(0.42f, 1.58f, 0.03f), Stone);
	UMaterialInstanceDynamic* BenchEdge = PurgatoryVisuals::MakeGlow(this, Violet, 1.2f);
	Mesh(EPurgShape::Cube, FVector(114.f, 0.f, 90.f), FRotator::ZeroRotator, FVector(0.015f, 1.6f, 0.015f), BenchEdge);
}

// ---------------------------------------------------------------------------------------------
// Heaven: floating stairway to a door of light, with a pillar of radiance into the sky

void APurgatoryEnvironment::BuildHeaven()
{
	UMaterialInstanceDynamic* Marble = Solid(FLinearColor(0.75f, 0.72f, 0.65f));
	UMaterialInstanceDynamic* Edge = PurgatoryVisuals::MakeGlow(this, Gold, 3.f);

	const int32 Steps = 16;
	for (int32 i = 0; i < Steps; ++i)
	{
		const float U = i / float(Steps - 1);
		const FVector P(FMath::Lerp(150.f, HeavenDoor.X, U), -330.f - 80.f * i, 50.f * i - 10.f);
		Mesh(EPurgShape::Cube, P, FRotator(0.f, -15.f * (1.f - U), 0.f), FVector(2.8f, 0.75f, 0.2f), Marble);
		Mesh(EPurgShape::Cube, P + FVector(0.f, 37.f, 10.f), FRotator(0.f, -15.f * (1.f - U), 0.f), FVector(2.8f, 0.02f, 0.02f), Edge);
	}

	const float Top = 50.f * (Steps - 1);
	Mesh(EPurgShape::Cube, FVector(HeavenDoor.X, -1700.f, Top - 10.f), FRotator::ZeroRotator, FVector(6.5f, 3.2f, 0.2f), Marble);

	// Gate pillars, lintel and the door of light itself.
	for (const float DX : { -270.f, 270.f })
	{
		Mesh(EPurgShape::Cylinder, FVector(HeavenDoor.X + DX, -1780.f, Top + 425.f), FRotator::ZeroRotator, FVector(0.7f, 0.7f, 8.5f), Marble);
		Mesh(EPurgShape::Sphere, FVector(HeavenDoor.X + DX, -1780.f, Top + 880.f), FRotator::ZeroRotator, FVector(0.6f), Edge);
	}
	Mesh(EPurgShape::Cube, FVector(HeavenDoor.X, -1780.f, Top + 860.f), FRotator::ZeroRotator, FVector(6.6f, 0.9f, 0.5f), Marble);
	DoorMID = PurgatoryVisuals::MakeGlow(this, Gold, 6.f);
	Mesh(EPurgShape::Cube, FVector(HeavenDoor.X, -1790.f, Top + 410.f), FRotator::ZeroRotator, FVector(4.7f, 0.05f, 8.2f), DoorMID);


	HeavenLight = AddLight(FVector(HeavenDoor.X, -1600.f, Top + 350.f), Gold, 3000.f, 5500.f);

	// Slowly falling golden motes in the pillar.
	HeavenMotes = AddISM(nullptr, EPurgShape::Sphere, PurgatoryVisuals::MakeGlow(this, Gold, 8.f));
	for (int32 i = 0; i < 90; ++i)
	{
		FParticle P;
		const float A = FMath::FRandRange(0.f, UE_TWO_PI);
		const float R = FMath::FRandRange(0.f, 420.f);
		P.Pos = FVector(HeavenDoor.X + FMath::Cos(A) * R, -1820.f + FMath::Sin(A) * R, FMath::FRandRange(Top, Top + 3000.f));
		P.Speed = FMath::FRandRange(30.f, 80.f);
		P.Phase = FMath::FRandRange(0.f, UE_TWO_PI);
		P.Scale = FMath::FRandRange(0.04f, 0.1f);
		HeavenMoteData.Add(P);
		HeavenMotes->AddInstance(FTransform(FRotator::ZeroRotator, P.Pos, FVector(P.Scale)));
	}
}

// ---------------------------------------------------------------------------------------------
// Hell: a broken path down to a burning pit ringed with obsidian spikes

void APurgatoryEnvironment::BuildHell()
{
	UMaterialInstanceDynamic* Obsidian = Solid(FLinearColor(0.02f, 0.012f, 0.012f));
	UMaterialInstanceDynamic* Glow = PurgatoryVisuals::MakeGlow(this, Ember, 4.f);

	// Lava disc.
	LavaMID = PurgatoryVisuals::MakeGlow(this, Ember, 6.f);
	Mesh(EPurgShape::Cylinder, HellPit + FVector(0.f, 0.f, -90.f), FRotator::ZeroRotator, FVector(8.2f, 8.2f, 0.05f), LavaMID);

	// Jagged rim stones with glowing seams.
	for (int32 i = 0; i < 40; ++i)
	{
		const float A = UE_TWO_PI * i / 40.f;
		const FVector Dir(FMath::Cos(A), FMath::Sin(A), 0.f);
		const float H = FMath::FRandRange(0.3f, 0.7f);
		Mesh(EPurgShape::Cube, HellPit + Dir * 440.f + FVector(0.f, 0.f, -30.f), FRotator(FMath::FRandRange(-12.f, 12.f), FMath::RadiansToDegrees(A) + 90.f, FMath::FRandRange(-10.f, 10.f)), FVector(0.75f, 0.35f, H), Obsidian);
		if (i % 2 == 0)
		{
			Mesh(EPurgShape::Cube, HellPit + Dir * 410.f + FVector(0.f, 0.f, -50.f), FRotator(0.f, FMath::RadiansToDegrees(A) + 90.f, 0.f), FVector(0.4f, 0.04f, 0.06f), Glow);
		}
	}

	// Obsidian spikes leaning outward.
	for (int32 i = 0; i < 20; ++i)
	{
		const float A = UE_TWO_PI * (i + FMath::FRandRange(-0.3f, 0.3f)) / 20.f;
		const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.f);
		const float R = FMath::FRandRange(500.f, 620.f);
		const float H = FMath::FRandRange(2.5f, 6.5f);
		const FVector Axis = (FVector::UpVector + Out * FMath::FRandRange(0.15f, 0.45f)).GetSafeNormal();
		const FRotator Rot = FRotationMatrix::MakeFromZ(Axis).Rotator();
		Mesh(EPurgShape::Cone, HellPit + Out * R + Axis * (H * 50.f) + FVector(0.f, 0.f, -60.f), Rot, FVector(0.8f, 0.8f, H), Obsidian);
	}

	// Broken stepping stones descending from the dais.
	for (int32 i = 0; i < 9; ++i)
	{
		const float U = i / 8.f;
		const FVector P(FMath::Lerp(170.f, HellPit.X - 60.f, U) + FMath::FRandRange(-25.f, 25.f), FMath::Lerp(320.f, HellPit.Y - 520.f, U), FMath::Lerp(-15.f, -70.f, U));
		Mesh(EPurgShape::Cube, P, FRotator(FMath::FRandRange(-4.f, 4.f), FMath::FRandRange(0.f, 40.f), FMath::FRandRange(-4.f, 4.f)), FVector(FMath::FRandRange(0.8f, 1.2f), FMath::FRandRange(0.8f, 1.1f), 0.25f), Obsidian);
	}

	HellLight = AddLight(HellPit + FVector(0.f, 0.f, 160.f), Ember, 1600.f, 4500.f);

	// Embers rising out of the pit.
	Embers = AddISM(nullptr, EPurgShape::Sphere, PurgatoryVisuals::MakeGlow(this, FLinearColor(1.f, 0.35f, 0.05f), 10.f));
	for (int32 i = 0; i < 140; ++i)
	{
		FParticle P;
		const float A = FMath::FRandRange(0.f, UE_TWO_PI);
		const float R = FMath::FRandRange(0.f, 400.f);
		P.Pos = HellPit + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, FMath::FRandRange(-80.f, 900.f));
		P.Speed = FMath::FRandRange(80.f, 220.f);
		P.Phase = FMath::FRandRange(0.f, UE_TWO_PI);
		P.Scale = FMath::FRandRange(0.02f, 0.06f);
		EmberData.Add(P);
		Embers->AddInstance(FTransform(FRotator::ZeroRotator, P.Pos, FVector(P.Scale)));
	}
}

// ---------------------------------------------------------------------------------------------
// The bridge ahead, ending at the Gate of the Dead. Its doors swing open to let each soul out.

void APurgatoryEnvironment::BuildBridgeAndGate()
{
	UMaterialInstanceDynamic* Stone = Solid(FLinearColor(0.06f, 0.055f, 0.07f));
	UMaterialInstanceDynamic* Edge = PurgatoryVisuals::MakeGlow(this, Pale, 1.4f);

	// Bridge from the dais to just past the gate.
	const float BridgeStart = 250.f;
	const float BridgeEnd = GateX + 320.f;
	const float BridgeMid = 0.5f * (BridgeStart + BridgeEnd);
	const float BridgeLen = BridgeEnd - BridgeStart;
	Mesh(EPurgShape::Cube, FVector(BridgeMid, 0.f, -10.f), FRotator::ZeroRotator, FVector(BridgeLen / 100.f, 1.8f, 0.2f), Stone);
	for (const float Y : { -90.f, 90.f })
	{
		Mesh(EPurgShape::Cube, FVector(BridgeMid, Y, 1.f), FRotator::ZeroRotator, FVector(BridgeLen / 100.f, 0.02f, 0.02f), Edge);
	}

	// The same great gate as the title screen. The dead wait in the dark hall behind its doors.
	BuildGrandGate(GateX, false, 330.f);
}

void APurgatoryEnvironment::SetGateOpen(bool bOpen)
{
	const float NewTarget = bOpen ? 1.f : 0.f;
	if (NewTarget != GateTarget)
	{
		GateTarget = NewTarget;
		PurgatoryAudio::Play(this, EPurgSound::Gate, bOpen ? 0.8f : 0.55f);
	}
}

// ---------------------------------------------------------------------------------------------
// The eye: watching from high above the far end of the bridge

void APurgatoryEnvironment::BuildEye()
{
	const FVector Center(6500.f, 0.f, 2600.f);
	EyeMID = PurgatoryVisuals::MakeGlow(this, FLinearColor(1.f, 0.9f, 0.75f), 3.f);
	Mesh(EPurgShape::Sphere, Center, FRotator::ZeroRotator, FVector(1.5f, 6.f, 2.6f), EyeMID);
	Mesh(EPurgShape::Sphere, Center + FVector(-60.f, 0.f, 0.f), FRotator::ZeroRotator, FVector(1.f, 1.6f, 1.6f), PurgatoryVisuals::MakeGlow(this, FLinearColor(0.02f, 0.01f, 0.03f), 1.f));
}

// ---------------------------------------------------------------------------------------------
// The great gate: stepped violet pillars, a jewelled lintel, two panelled doors, a fan of light,
// and (on the title screen) the scales of justice in the doorway. HallDepth is how far behind the
// gate line the dark hall wall stands; the souls wait in front of it.

void APurgatoryEnvironment::BuildGrandGate(float X, bool bWithScales, float HallDepth)
{
	// Dark violet stone: the pearl lines and gems carry the shape, so the gate reads clearly against the light.
	UMaterialInstanceDynamic* Stone = Solid(FLinearColor(0.05f, 0.02f, 0.075f));
	UMaterialInstanceDynamic* Pearl = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.95f, 0.86f, 1.f), 1.3f);
	UMaterialInstanceDynamic* PearlDim = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.8f, 0.68f, 0.95f), 0.45f);
	UMaterialInstanceDynamic* Gem = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.55f, 0.2f, 1.f), 4.f);
	UMaterialInstanceDynamic* Silver = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.9f, 0.88f, 0.96f), 1.6f);

	// A flat diamond facing the player (a square rolled 45 degrees), optionally with a gem inside.
	auto Diamond = [&](const FVector& P, float Size, bool bGem)
	{
		Mesh(EPurgShape::Cube, P, FRotator(0.f, 0.f, 45.f), FVector(0.02f, Size, Size), Pearl);
		if (bGem)
		{
			Mesh(EPurgShape::Cube, P + FVector(-1.f, 0.f, 0.f), FRotator(0.f, 0.f, 45.f), FVector(0.02f, Size * 0.45f, Size * 0.45f), Gem);
		}
	};
	// A thin glowing line between two points.
	auto Line = [&](const FVector& A, const FVector& B, float Thick, UMaterialInterface* M, USceneComponent* Parent)
	{
		const FVector D = B - A;
		Mesh(EPurgShape::Cylinder, (A + B) * 0.5f, FRotationMatrix::MakeFromZ(D.GetSafeNormal()).Rotator(), FVector(Thick, Thick, D.Size() / 100.f), M, Parent);
	};

	// Three steps up to the threshold, each edged with light.
	for (int32 i = 0; i < 3; ++i)
	{
		const FVector C(X - 40.f + i * 14.f, 0.f, 4.f + i * 10.f);
		const FVector S(2.4f - i * 0.45f, 6.6f - i * 0.7f, 0.1f);
		Mesh(EPurgShape::Cube, C, FRotator::ZeroRotator, S, Stone);
		Mesh(EPurgShape::Cube, FVector(C.X - S.X * 50.f - 0.5f, 0.f, C.Z + 4.f), FRotator::ZeroRotator, FVector(0.01f, S.Y, 0.015f), Pearl);
	}
	const float Base = 29.f;

	// Stepped pillars, three deep on each side, fluted with pearl lines and set with diamonds.
	struct FPillar { float DX, Y, Height, Width; };
	const FPillar Pillars[] = { { 0.f, 175.f, 560.f, 0.7f }, { 35.f, 245.f, 480.f, 0.7f }, { 70.f, 312.f, 380.f, 0.6f } };
	for (const float Side : { -1.f, 1.f })
	{
		for (const FPillar& P : Pillars)
		{
			const float CX = X + P.DX;
			const float Y = P.Y * Side;
			const float Top = Base + P.Height;
			Mesh(EPurgShape::Cube, FVector(CX, Y, Base + P.Height * 0.5f), FRotator::ZeroRotator, FVector(0.9f, P.Width, P.Height / 100.f), Stone);
			Mesh(EPurgShape::Cube, FVector(CX - 3.f, Y, Base + 15.f), FRotator::ZeroRotator, FVector(1.05f, P.Width + 0.15f, 0.3f), Stone);
			Mesh(EPurgShape::Cube, FVector(CX - 3.f, Y, Top + 8.f), FRotator::ZeroRotator, FVector(1.05f, P.Width + 0.15f, 0.16f), Stone);
			Mesh(EPurgShape::Cube, FVector(CX - 56.f, Y, Top + 8.f), FRotator::ZeroRotator, FVector(0.01f, P.Width + 0.12f, 0.02f), Pearl);
			for (const float F : { -0.25f, 0.25f })
			{
				Mesh(EPurgShape::Cube, FVector(CX - 46.f, Y + F * P.Width * 100.f, Base + P.Height * 0.5f + 10.f), FRotator::ZeroRotator, FVector(0.01f, 0.012f, (P.Height - 90.f) / 100.f), PearlDim);
			}
		}
		Diamond(FVector(X - 47.f, 175.f * Side, 210.f), 0.12f, true);
		Diamond(FVector(X - 47.f, 175.f * Side, 470.f), 0.12f, true);
	}

	// Stepped lintel crowned with a jewel.
	Mesh(EPurgShape::Cube, FVector(X, 0.f, 610.f), FRotator::ZeroRotator, FVector(1.f, 4.2f, 0.4f), Stone);
	Mesh(EPurgShape::Cube, FVector(X + 10.f, 0.f, 655.f), FRotator::ZeroRotator, FVector(0.9f, 3.f, 0.5f), Stone);
	Mesh(EPurgShape::Cube, FVector(X + 20.f, 0.f, 700.f), FRotator::ZeroRotator, FVector(0.8f, 1.6f, 0.4f), Stone);
	for (const FVector& T : { FVector(X - 51.f, 4.1f, 592.f), FVector(X - 51.f, 4.1f, 628.f), FVector(X - 36.f, 2.9f, 678.f), FVector(X - 21.f, 1.5f, 718.f) })
	{
		Mesh(EPurgShape::Cube, FVector(T.X, 0.f, T.Z), FRotator::ZeroRotator, FVector(0.01f, T.Y, 0.018f), Pearl);
	}
	Diamond(FVector(X - 36.f, 0.f, 655.f), 0.14f, true);
	Diamond(FVector(X - 22.f, 0.f, 748.f), 0.3f, true);

	// The dark hall beyond the doors.
	Mesh(EPurgShape::Cube, FVector(X + HallDepth, 0.f, 310.f), FRotator::ZeroRotator, FVector(0.1f, 2.9f, 5.8f), PurgatoryVisuals::MakeGlow(this, FLinearColor(0.05f, 0.015f, 0.08f), 1.f));

	// Two great doors standing ajar toward the player, panelled in pearl lines on both faces.
	auto MakeDoor = [&](float HingeY, float Dir) -> USceneComponent*
	{
		USceneComponent* Hinge = NewObject<USceneComponent>(this);
		Hinge->SetupAttachment(Root);
		Hinge->SetRelativeLocation(FVector(X, HingeY, Base));
		Hinge->RegisterComponent();
		AddInstanceComponent(Hinge);
		Mesh(EPurgShape::Cube, FVector(0.f, 70.f * Dir, 270.f), FRotator::ZeroRotator, FVector(0.14f, 1.38f, 5.4f), Stone, Hinge);
		for (const float FX : { -7.5f, 7.5f })
		{
			for (const FVector2D& Panel : { FVector2D(70.f, 250.f), FVector2D(300.f, 520.f) })
			{
				const float Y0 = 15.f * Dir, Y1 = 125.f * Dir, Z0 = Panel.X, Z1 = Panel.Y;
				Line(FVector(FX, Y0, Z0), FVector(FX, Y1, Z0), 0.008f, PearlDim, Hinge);
				Line(FVector(FX, Y0, Z1), FVector(FX, Y1, Z1), 0.008f, PearlDim, Hinge);
				Line(FVector(FX, Y0, Z0), FVector(FX, Y0, Z1), 0.008f, PearlDim, Hinge);
				Line(FVector(FX, Y1, Z0), FVector(FX, Y1, Z1), 0.008f, PearlDim, Hinge);
			}
			Mesh(EPurgShape::Cube, FVector(FX * 1.05f, 70.f * Dir, 410.f), FRotator(0.f, 0.f, 45.f), FVector(0.02f, 0.09f, 0.09f), Pearl, Hinge);
		}
		return Hinge;
	};
	GateLeftHinge = MakeDoor(-140.f, 1.f);
	GateRightHinge = MakeDoor(140.f, -1.f);

	// A fan of light falling from the top of the doorway onto the scales.
	ShaftMID = PurgatoryVisuals::MakeGhost(this, FLinearColor(0.85f, 0.75f, 1.f), 2.5f, 0.16f, 0.f);
	const FVector Source(X + 60.f, 0.f, 585.f);
	for (int32 i = -4; i <= 4; ++i)
	{
		const FVector Foot(X + 40.f, i * 30.f, Base);
		const FVector D = Source - Foot;
		const FRotator R = FRotationMatrix::MakeFromZX(D.GetSafeNormal(), FVector(-1.f, 0.f, 0.f)).Rotator();
		Mesh(EPurgShape::Cone, (Source + Foot) * 0.5f, R, FVector(0.01f, 0.16f + 0.04f * (4 - FMath::Abs(i)), D.Size() / 100.f), ShaftMID);
	}
	Mesh(EPurgShape::Sphere, Source, FRotator::ZeroRotator, FVector(0.12f), PurgatoryVisuals::MakeGlow(this, FLinearColor(1.f, 0.95f, 1.f), 8.f));

	if (bWithScales)
	{
		// The scales of justice on a stepped pedestal, in the light.
		const float SX = X + 50.f;
		Mesh(EPurgShape::Cube, FVector(SX, 0.f, Base + 12.f), FRotator::ZeroRotator, FVector(1.2f, 1.2f, 0.24f), Stone);
		Mesh(EPurgShape::Cube, FVector(SX, 0.f, Base + 32.f), FRotator::ZeroRotator, FVector(0.9f, 0.9f, 0.16f), Stone);
		Mesh(EPurgShape::Cube, FVector(SX, 0.f, Base + 46.f), FRotator::ZeroRotator, FVector(0.6f, 0.6f, 0.12f), Stone);
		Mesh(EPurgShape::Cube, FVector(SX - 60.5f, 0.f, Base + 24.f), FRotator::ZeroRotator, FVector(0.01f, 1.2f, 0.015f), Pearl);
		Mesh(EPurgShape::Cylinder, FVector(SX, 0.f, 185.f), FRotator::ZeroRotator, FVector(0.07f, 0.07f, 2.1f), Silver);
		Mesh(EPurgShape::Sphere, FVector(SX, 0.f, 120.f), FRotator::ZeroRotator, FVector(0.14f), Silver);
		Mesh(EPurgShape::Sphere, FVector(SX, 0.f, 250.f), FRotator::ZeroRotator, FVector(0.11f), Silver);
		Mesh(EPurgShape::Sphere, FVector(SX, 0.f, 300.f), FRotator::ZeroRotator, FVector(0.12f), Silver);
		Mesh(EPurgShape::Cone, FVector(SX, 0.f, 335.f), FRotator::ZeroRotator, FVector(0.09f, 0.09f, 0.55f), Silver);

		ScalesBeam = NewObject<USceneComponent>(this);
		ScalesBeam->SetupAttachment(Root);
		ScalesBeam->SetRelativeLocation(FVector(SX, 0.f, 292.f));
		ScalesBeam->RegisterComponent();
		AddInstanceComponent(ScalesBeam);
		Mesh(EPurgShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, FVector(0.05f, 2.3f, 0.045f), Silver, ScalesBeam);
		for (const float Side : { -1.f, 1.f })
		{
			Mesh(EPurgShape::Sphere, FVector(0.f, 115.f * Side, 0.f), FRotator::ZeroRotator, FVector(0.07f), Silver, ScalesBeam);
			Mesh(EPurgShape::Cone, FVector(0.f, 111.f * Side, 12.f), FRotator::ZeroRotator, FVector(0.05f, 0.05f, 0.25f), Silver, ScalesBeam);
		}
		// Each pan hangs from its end of the beam on three chains and always stays level.
		auto MakePan = [&]() -> USceneComponent*
		{
			USceneComponent* Pan = NewObject<USceneComponent>(this);
			Pan->SetupAttachment(Root);
			Pan->RegisterComponent();
			AddInstanceComponent(Pan);
			for (int32 c = 0; c < 3; ++c)
			{
				const float A = UE_TWO_PI * c / 3.f;
				Line(FVector::ZeroVector, FVector(32.f * FMath::Cos(A), 32.f * FMath::Sin(A), -105.f), 0.006f, Silver, Pan);
			}
			Mesh(EPurgShape::Sphere, FVector(0.f, 0.f, -110.f), FRotator::ZeroRotator, FVector(0.78f, 0.78f, 0.16f), Silver, Pan);
			return Pan;
		};
		PanLeft = MakePan();
		PanRight = MakePan();
	}

	// Light: a cool wash on the stone and a lavender glow inside the hall.
	GateLight = AddLight(FVector(X - 380.f, 0.f, 520.f), FLinearColor(0.85f, 0.75f, 1.f), 35.f, 1700.f);
	HallInnerLight = AddLight(FVector(X + 40.f, 0.f, 380.f), FLinearColor(0.75f, 0.6f, 1.f), 220.f, 700.f);
}

// ---------------------------------------------------------------------------------------------
// Title hall: the great gate at the end of a short bridge, with the PURGATORY wordmark floating
// in front of it.

void APurgatoryEnvironment::BuildTitleHall()
{
	const float X = 900.f;
	const FVector Viewer(0.f, 0.f, 165.f);
	UMaterialInstanceDynamic* DarkStone = Solid(FLinearColor(0.03f, 0.014f, 0.045f));
	UMaterialInstanceDynamic* PearlDim = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.8f, 0.68f, 0.95f), 0.45f);

	// Bridge from the dais, and a plaza before the gate with lines of light fanning out from it.
	Mesh(EPurgShape::Cube, FVector(470.f, 0.f, -10.f), FRotator::ZeroRotator, FVector(4.4f, 1.8f, 0.2f), DarkStone);
	for (const float Y : { -90.f, 90.f })
	{
		Mesh(EPurgShape::Cube, FVector(470.f, Y, 1.f), FRotator::ZeroRotator, FVector(4.4f, 0.02f, 0.02f), PearlDim);
	}
	Mesh(EPurgShape::Cube, FVector(X - 150.f, 0.f, -12.f), FRotator::ZeroRotator, FVector(3.8f, 7.6f, 0.2f), DarkStone);
	for (int32 k = -4; k <= 4; ++k)
	{
		const FVector A(X - 60.f, 0.f, -1.f);
		const FVector B(X - 335.f, k * 85.f, -1.f);
		Mesh(EPurgShape::Cube, (A + B) * 0.5f, (B - A).Rotation(), FVector((B - A).Size() / 100.f, 0.012f, 0.01f), PearlDim);
	}

	BuildGrandGate(X, true, 130.f);

	// The wordmark, floating over the bridge, with a soft violet glow behind it.
	LogoBase = FVector(560.f, 0.f, 345.f);
	// The engine plane maps texture width (U) along its local +X and height (V) along local +Y.
	// Normal toward the viewer with +X to their right puts +Y pointing down, so the wordmark reads upright.
	const FRotator LogoFacing = FRotationMatrix::MakeFromZX((Viewer - LogoBase).GetSafeNormal(), FVector(0.f, 1.f, 0.f)).Rotator();
	UMaterialInterface* LogoMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Purgatory/UI/M_Logo.M_Logo"));
	Logo = Mesh(EPurgShape::Plane, LogoBase, LogoFacing, FVector(4.2f, 2.1f, 1.f), LogoMat);
	// The tagline and a soft dark shadow are baked into the texture by Scripts/make_logo.py,
	// so the wordmark reads against the gate without any visible backing shape.
}

// ---------------------------------------------------------------------------------------------
// Drifting motes in the void

void APurgatoryEnvironment::BuildMotes()
{
	Motes = AddISM(nullptr, EPurgShape::Sphere, PurgatoryVisuals::MakeGlow(this, FLinearColor(0.6f, 0.65f, 1.f), 4.f));
	for (int32 i = 0; i < 320; ++i)
	{
		FParticle P;
		P.Pos = FVector(FMath::FRandRange(-2500.f, 4000.f), FMath::FRandRange(-3000.f, 3000.f), FMath::FRandRange(-900.f, 1600.f));
		P.Speed = FMath::FRandRange(8.f, 30.f);
		P.Phase = FMath::FRandRange(0.f, UE_TWO_PI);
		P.Scale = FMath::FRandRange(0.03f, 0.09f);
		MoteData.Add(P);
		Motes->AddInstance(FTransform(FRotator::ZeroRotator, P.Pos, FVector(P.Scale)));
	}
}

// ---------------------------------------------------------------------------------------------

void APurgatoryEnvironment::Pulse(bool bHeaven)
{
	(bHeaven ? HeavenPulse : HellPulse) = 1.f;
}

void APurgatoryEnvironment::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	HeavenPulse = FMath::Max(0.f, HeavenPulse - DeltaSeconds * 0.4f);
	HellPulse = FMath::Max(0.f, HellPulse - DeltaSeconds * 0.4f);

	if (RunePivot)
	{
		RunePivot->SetRelativeRotation(FRotator(0.f, Age * 3.f, 0.f));
	}

	// Gate doors swing open toward the player with an eased, heavy motion.
	GateOpen = FMath::FInterpConstantTo(GateOpen, GateTarget, DeltaSeconds, 0.55f);
	const float Swing = FMath::SmoothStep(0.f, 1.f, GateOpen);

	if (bMenuMode)
	{
		// Title hall: doors stand ajar toward the player and fling wide on ENTER; the scales sway.
		if (GateLeftHinge && GateRightHinge)
		{
			GateLeftHinge->SetRelativeRotation(FRotator(0.f, 52.f + 40.f * Swing, 0.f));
			GateRightHinge->SetRelativeRotation(FRotator(0.f, -52.f - 40.f * Swing, 0.f));
		}
		const float Tilt = 5.f * FMath::Sin(Age * 0.5f) * (1.f - Swing);
		ScalesBeam->SetRelativeRotation(FRotator(0.f, 0.f, Tilt));
		PanLeft->SetWorldLocation(ScalesBeam->GetComponentTransform().TransformPosition(FVector(0.f, -115.f, 0.f)));
		PanRight->SetWorldLocation(ScalesBeam->GetComponentTransform().TransformPosition(FVector(0.f, 115.f, 0.f)));
		PurgatoryVisuals::SetOpacity(ShaftMID, (0.14f + 0.03f * FMath::Sin(Age * 0.8f)) * (1.f + 2.5f * HeavenPulse));
		HallInnerLight->SetIntensity(150.f * (1.f + 5.f * HeavenPulse));
		Logo->SetRelativeLocation(LogoBase + FVector(0.f, 0.f, 3.f * FMath::Sin(Age * 0.7f)));
	}
	else
	{
		// Judgement hall: the doors swing open toward the judge to let each soul through.
		if (GateLeftHinge && GateRightHinge)
		{
			GateLeftHinge->SetRelativeRotation(FRotator(0.f, 92.f * Swing, 0.f));
			GateRightHinge->SetRelativeRotation(FRotator(0.f, -92.f * Swing, 0.f));
		}
		PurgatoryVisuals::SetOpacity(ShaftMID, 0.04f + 0.12f * Swing + 0.015f * FMath::Sin(Age * 0.8f));
		if (HallInnerLight)
		{
			HallInnerLight->SetIntensity(60.f + 220.f * Swing);
		}
		if (GateLight)
		{
			GateLight->SetIntensity(30.f + 40.f * Swing);
		}
	}

	if (HeavenLight)
	{
		HeavenLight->SetIntensity(3000.f * (1.f + 3.f * HeavenPulse) * (0.95f + 0.05f * FMath::Sin(Age * 0.7f)));
	}
	PurgatoryVisuals::SetGlow(DoorMID, Gold, 6.f + 30.f * HeavenPulse + 0.8f * FMath::Sin(Age * 0.9f));

	if (HellLight)
	{
		const float Flicker = 0.8f + 0.12f * FMath::Sin(Age * 7.3f) + 0.08f * FMath::Sin(Age * 13.1f + 1.3f);
		HellLight->SetIntensity(1600.f * Flicker * (1.f + 3.f * HellPulse));
	}
	PurgatoryVisuals::SetGlow(LavaMID, Ember, (6.f + 25.f * HellPulse) * (0.9f + 0.1f * FMath::Sin(Age * 3.1f)));
	PurgatoryVisuals::SetGlow(EyeMID, FLinearColor(1.f, 0.9f, 0.75f), 2.5f + 1.5f * FMath::Pow(0.5f + 0.5f * FMath::Sin(Age * 0.35f), 4.f));

	// Void motes: rise, sway, wrap.
	Scratch.SetNum(MoteData.Num(), EAllowShrinking::No);
	for (int32 i = 0; i < MoteData.Num(); ++i)
	{
		FParticle& P = MoteData[i];
		P.Pos.Z += P.Speed * DeltaSeconds;
		if (P.Pos.Z > 1600.f)
		{
			P.Pos.Z = -900.f;
		}
		const FVector Sway(FMath::Sin(Age * 0.3f + P.Phase) * 40.f, FMath::Cos(Age * 0.25f + P.Phase) * 40.f, 0.f);
		Scratch[i] = FTransform(FRotator::ZeroRotator, P.Pos + Sway, FVector(P.Scale));
	}
	Motes->BatchUpdateInstancesTransforms(0, Scratch, false, true, false);

	if (bMenuMode)
	{
		return;
	}

	// Embers: fast rise out of the pit, shrink as they cool.
	Scratch.SetNum(EmberData.Num(), EAllowShrinking::No);
	for (int32 i = 0; i < EmberData.Num(); ++i)
	{
		FParticle& P = EmberData[i];
		P.Pos.Z += P.Speed * (1.f + 2.f * HellPulse) * DeltaSeconds;
		if (P.Pos.Z > HellPit.Z + 900.f)
		{
			P.Pos.Z = HellPit.Z - 80.f;
		}
		const float Life = FMath::Clamp((P.Pos.Z - HellPit.Z + 80.f) / 980.f, 0.f, 1.f);
		const FVector Sway(FMath::Sin(Age * 2.f + P.Phase) * 25.f, FMath::Cos(Age * 1.7f + P.Phase) * 25.f, 0.f);
		Scratch[i] = FTransform(FRotator::ZeroRotator, P.Pos + Sway, FVector(P.Scale * (1.f - 0.8f * Life)));
	}
	Embers->BatchUpdateInstancesTransforms(0, Scratch, false, true, false);

	// Heaven motes: drift down like snow made of light.
	Scratch.SetNum(HeavenMoteData.Num(), EAllowShrinking::No);
	const float Top = 750.f;
	for (int32 i = 0; i < HeavenMoteData.Num(); ++i)
	{
		FParticle& P = HeavenMoteData[i];
		P.Pos.Z -= P.Speed * DeltaSeconds;
		if (P.Pos.Z < Top)
		{
			P.Pos.Z = Top + 3000.f;
		}
		const FVector Sway(FMath::Sin(Age * 0.6f + P.Phase) * 30.f, FMath::Cos(Age * 0.5f + P.Phase) * 30.f, 0.f);
		Scratch[i] = FTransform(FRotator::ZeroRotator, P.Pos + Sway, FVector(P.Scale * (1.f + HeavenPulse)));
	}
	HeavenMotes->BatchUpdateInstancesTransforms(0, Scratch, false, true, false);
}
