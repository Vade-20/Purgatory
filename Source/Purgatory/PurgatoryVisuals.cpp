#include "PurgatoryVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* GlowPath = TEXT("/Game/Purgatory/Materials/M_Glow.M_Glow");
	const TCHAR* GhostPath = TEXT("/Game/Purgatory/Materials/M_Ghost.M_Ghost");
	const TCHAR* FallbackPath = TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial");

	UMaterialInterface* LoadMaterialOrFallback(const TCHAR* Path)
	{
		static TMap<FString, TWeakObjectPtr<UMaterialInterface>> Cache;
		const FString Key(Path);
		if (TWeakObjectPtr<UMaterialInterface>* Found = Cache.Find(Key))
		{
			if (Found->IsValid())
			{
				return Found->Get();
			}
		}
		UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, Path);
		if (!Mat)
		{
			Mat = LoadObject<UMaterialInterface>(nullptr, FallbackPath);
		}
		Cache.Add(Key, Mat);
		return Mat;
	}
}

UStaticMesh* PurgatoryVisuals::GetShape(EPurgShape Shape)
{
	static const TCHAR* Paths[] = {
		TEXT("/Engine/BasicShapes/Cube.Cube"),
		TEXT("/Engine/BasicShapes/Sphere.Sphere"),
		TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),
		TEXT("/Engine/BasicShapes/Cone.Cone"),
		TEXT("/Engine/BasicShapes/Plane.Plane"),
	};
	return LoadObject<UStaticMesh>(nullptr, Paths[static_cast<int32>(Shape)]);
}

UMaterialInstanceDynamic* PurgatoryVisuals::MakeGlow(UObject* Outer, const FLinearColor& Color, float Intensity)
{
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(LoadMaterialOrFallback(GlowPath), Outer);
	SetGlow(MID, Color, Intensity);
	return MID;
}

UMaterialInstanceDynamic* PurgatoryVisuals::MakeGhost(UObject* Outer, const FLinearColor& Color, float Intensity, float Opacity, float Rim)
{
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(LoadMaterialOrFallback(GhostPath), Outer);
	SetGlow(MID, Color, Intensity);
	SetOpacity(MID, Opacity);
	if (MID)
	{
		MID->SetScalarParameterValue(TEXT("Rim"), Rim);
	}
	return MID;
}

void PurgatoryVisuals::SetGlow(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Intensity)
{
	if (!MID)
	{
		return;
	}
	MID->SetVectorParameterValue(TEXT("Color"), Color);
	MID->SetScalarParameterValue(TEXT("Intensity"), Intensity);
}

void PurgatoryVisuals::SetOpacity(UMaterialInstanceDynamic* MID, float Opacity)
{
	if (MID)
	{
		MID->SetScalarParameterValue(TEXT("Opacity"), Opacity);
	}
}

UStaticMeshComponent* PurgatoryVisuals::AddMesh(AActor* Owner, USceneComponent* Parent, EPurgShape Shape, const FTransform& Relative, UMaterialInterface* Material)
{
	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
	Comp->SetStaticMesh(GetShape(Shape));
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetGenerateOverlapEvents(false);
	Comp->SetCastShadow(false);
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeTransform(Relative);
	if (Material)
	{
		Comp->SetMaterial(0, Material);
	}
	Comp->RegisterComponent();
	Owner->AddInstanceComponent(Comp);
	return Comp;
}

FString PurgatoryVisuals::WrapText(const FString& In, int32 MaxChars)
{
	TArray<FString> Paragraphs;
	In.ParseIntoArray(Paragraphs, TEXT("\n"), false);

	FString Out;
	for (int32 P = 0; P < Paragraphs.Num(); ++P)
	{
		TArray<FString> Words;
		Paragraphs[P].ParseIntoArrayWS(Words);

		FString Line;
		for (const FString& Word : Words)
		{
			if (!Line.IsEmpty() && Line.Len() + 1 + Word.Len() > MaxChars)
			{
				Out += Line + TEXT("\n");
				Line = Word;
			}
			else
			{
				Line = Line.IsEmpty() ? Word : Line + TEXT(" ") + Word;
			}
		}
		Out += Line.IsEmpty() ? TEXT(" ") : Line;
		if (P < Paragraphs.Num() - 1)
		{
			Out += TEXT("\n");
		}
	}
	return Out;
}

FRotator PurgatoryVisuals::FaceToward(const FVector& From, const FVector& To)
{
	return (To - From).GetSafeNormal().Rotation();
}

void PurgatoryVisuals::StyleText(UTextRenderComponent* Text, float WorldSize, const FColor& Color, bool bCentered)
{
	Text->SetWorldSize(WorldSize);
	Text->SetTextRenderColor(Color);
	Text->SetHorizontalAlignment(bCentered ? EHTA_Center : EHTA_Left);
	Text->SetVerticalAlignment(EVRTA_TextTop);
	Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Text->SetCastShadow(false);
}
