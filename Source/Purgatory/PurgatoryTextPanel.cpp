#include "PurgatoryTextPanel.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PurgatorySettings.h"
#include "PurgatoryVisuals.h"

APurgatoryTextPanel::APurgatoryTextPanel()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Content = CreateDefaultSubobject<USceneComponent>(TEXT("Content"));
	Content->SetupAttachment(Root);

	TitleText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Title"));
	TitleText->SetupAttachment(Content);

	BodyText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Body"));
	BodyText->SetupAttachment(Content);
}

void APurgatoryTextPanel::Configure(float InWidth, float InHeight, int32 InWrapChars, float BodySize, const FLinearColor& Accent)
{
	Width = InWidth;
	Height = InHeight;
	WrapChars = InWrapChars;

	if (!bBuilt)
	{
		bBuilt = true;
		const float HalfW = Width * 0.5f;
		const float HalfH = Height * 0.5f;

		// Backing slab: a deep violet rather than black, so the panel stands apart from the void.
		UMaterialInstanceDynamic* BackMID = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.02f, 0.012f, 0.04f), 1.f);
		PurgatoryVisuals::AddMesh(this, Content, EPurgShape::Cube,
			FTransform(FRotator::ZeroRotator, FVector(-2.f, 0.f, 0.f), FVector(0.02f, Width / 100.f, Height / 100.f)), BackMID);

		// Thin white frame, a divider under the title, and diamond corners.
		AccentMID = PurgatoryVisuals::MakeGlow(this, FLinearColor(0.92f, 0.9f, 1.f), 1.6f);
		for (const float Z : { HalfH, -HalfH })
		{
			PurgatoryVisuals::AddMesh(this, Content, EPurgShape::Cube,
				FTransform(FRotator::ZeroRotator, FVector(-1.f, 0.f, Z), FVector(0.02f, (Width + 4.f) / 100.f, 0.008f)), AccentMID);
			for (const float Y : { HalfW + 2.f, -HalfW - 2.f })
			{
				PurgatoryVisuals::AddMesh(this, Content, EPurgShape::Cube,
					FTransform(FRotator(0.f, 0.f, 45.f), FVector(-0.5f, Y, Z), FVector(0.02f, 0.045f, 0.045f)), AccentMID);
			}
		}
		// Thinner sides complete the frame.
		for (const float Y : { HalfW + 2.f, -HalfW - 2.f })
		{
			PurgatoryVisuals::AddMesh(this, Content, EPurgShape::Cube,
				FTransform(FRotator::ZeroRotator, FVector(-1.f, Y, 0.f), FVector(0.02f, 0.005f, Height / 100.f)), AccentMID);
		}
		PurgatoryVisuals::AddMesh(this, Content, EPurgShape::Cube,
			FTransform(FRotator::ZeroRotator, FVector(-1.f, 0.f, HalfH - 21.f), FVector(0.01f, Width * 0.55f / 100.f, 0.004f)), AccentMID);

		PurgatoryVisuals::StyleText(TitleText, 10.f, Accent.ToFColor(true), true);
		TitleText->SetRelativeLocation(FVector(0.5f, 0.f, HalfH - 7.f));

		// Text advances toward local -Y, so the left margin is at +Y.
		PurgatoryVisuals::StyleText(BodyText, BodySize, FColor(225, 228, 240), false);
		BodyText->SetRelativeLocation(FVector(0.5f, HalfW - 7.f, HalfH - 27.f));
	}
}

void APurgatoryTextPanel::SetContent(const FString& Title, const FString& Body, bool bTypewriter)
{
	TitleText->SetText(FText::FromString(Title));
	FullBody = PurgatoryVisuals::WrapText(Body, WrapChars);
	const bool bType = bTypewriter && FPurgatorySettings::Get().CharsPerSecond() > 0.f;
	Revealed = bType ? 0.f : static_cast<float>(FullBody.Len());
	BodyText->SetText(FText::FromString(FullBody.Left(FMath::FloorToInt(Revealed))));
}

void APurgatoryTextPanel::AppendBody(const FString& More)
{
	// Finish whatever was still typing, then type the new part.
	Revealed = static_cast<float>(FullBody.Len());
	FullBody += PurgatoryVisuals::WrapText(More, WrapChars);
}

void APurgatoryTextPanel::SetPanelVisible(bool bVisible)
{
	SetActorHiddenInGame(!bVisible);
}

void APurgatoryTextPanel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;

	if (Revealed < FullBody.Len())
	{
		const float Speed = FPurgatorySettings::Get().CharsPerSecond();
		Revealed = Speed > 0.f ? FMath::Min(static_cast<float>(FullBody.Len()), Revealed + Speed * DeltaSeconds) : static_cast<float>(FullBody.Len());
		BodyText->SetText(FText::FromString(FullBody.Left(FMath::FloorToInt(Revealed))));
	}

	const float Breath = FMath::Sin(Age * 1.3f);
	if (AccentMID)
	{
		AccentMID->SetScalarParameterValue(TEXT("Intensity"), 1.5f + 0.3f * Breath);
	}

	// A slow drift so the panel feels like it is hanging in the air.
	Content->SetRelativeLocation(FVector(0.f, 0.f, 1.5f * FMath::Sin(Age * 0.8f)));
}
