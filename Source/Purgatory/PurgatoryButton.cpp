#include "PurgatoryButton.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PurgatoryVisuals.h"

APurgatoryButton::APurgatoryButton()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Visual = CreateDefaultSubobject<USceneComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Root);

	Plate = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
	Plate->SetupAttachment(Visual);
	Plate->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Plate->SetCollisionResponseToAllChannels(ECR_Block);
	Plate->SetCastShadow(false);

	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(Visual);
	Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Frame->SetCastShadow(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Visual);
}

void APurgatoryButton::Setup(int32 InId, const FString& InLabel, const FLinearColor& InColor, float Width, float Height)
{
	Id = InId;
	BaseColor = InColor;
	PlateWidth = Width;
	PlateHeight = Height;

	UStaticMesh* Cube = PurgatoryVisuals::GetShape(EPurgShape::Cube);
	Plate->SetStaticMesh(Cube);
	Frame->SetStaticMesh(Cube);

	// The actor's +X faces the player; the plate is a thin slab in the YZ plane.
	Plate->SetRelativeLocation(FVector(0.f, 0.f, 0.f));
	Plate->SetRelativeScale3D(FVector(0.03f, Width / 100.f, Height / 100.f));
	Frame->SetRelativeLocation(FVector(-1.5f, 0.f, 0.f));
	Frame->SetRelativeScale3D(FVector(0.02f, (Width + 3.f) / 100.f, (Height + 3.f) / 100.f));

	PlateMID = PurgatoryVisuals::MakeGlow(this, BaseColor * 0.12f, 1.f);
	FrameMID = PurgatoryVisuals::MakeGlow(this, BaseColor, 2.f);
	Plate->SetMaterial(0, PlateMID);
	Frame->SetMaterial(0, FrameMID);

	PurgatoryVisuals::StyleText(Label, Height * 0.5f, FColor(255, 250, 235), true);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetRelativeLocation(FVector(2.f, 0.f, 0.f));
	SetLabel(InLabel);

	SetButtonEnabled(false);
}

void APurgatoryButton::SetLabel(const FString& InLabel)
{
	// Half the plate height, shrunk if needed so long labels still fit across the plate.
	const float FitSize = (PlateWidth - 8.f) / (0.5f * FMath::Max(1, InLabel.Len()));
	Label->SetWorldSize(FMath::Min(PlateHeight * 0.5f, FitSize));
	Label->SetText(FText::FromString(InLabel));
}

void APurgatoryButton::SetButtonEnabled(bool bInEnabled)
{
	bEnabled = bInEnabled;
	SetActorHiddenInGame(!bEnabled);
	SetActorEnableCollision(bEnabled);
	if (bEnabled)
	{
		Appear = 0.f;
	}
	else
	{
		bHovered = false;
		HoverAlpha = 0.f;
	}
}

void APurgatoryButton::SetHovered(bool bInHovered)
{
	bHovered = bInHovered && bEnabled;
}

void APurgatoryButton::Press()
{
	if (!bEnabled)
	{
		return;
	}
	Flash = 1.f;
	OnPressed.ExecuteIfBound(this);
}

void APurgatoryButton::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bEnabled)
	{
		return;
	}

	Age += DeltaSeconds;
	Appear = FMath::Min(1.f, Appear + DeltaSeconds * 3.f);
	HoverAlpha = FMath::FInterpTo(HoverAlpha, bHovered ? 1.f : 0.f, DeltaSeconds, 14.f);
	Flash = FMath::Max(0.f, Flash - DeltaSeconds * 2.5f);

	const float Breath = 0.5f + 0.5f * FMath::Sin(Age * 2.2f);
	const float AppearEase = FMath::InterpEaseOut(0.f, 1.f, Appear, 3.f);
	const float Scale = (0.85f + 0.15f * AppearEase) * (1.f + 0.08f * HoverAlpha);
	Visual->SetRelativeScale3D(FVector(Scale));

	PurgatoryVisuals::SetGlow(PlateMID, BaseColor * (0.10f + 0.35f * HoverAlpha + 0.8f * Flash), 1.f);
	PurgatoryVisuals::SetGlow(FrameMID, BaseColor, 1.2f + 0.6f * Breath + 3.f * HoverAlpha + 8.f * Flash);
}
