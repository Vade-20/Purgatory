#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Engine basic shapes. All are 100cm and centred on their pivot. */
enum class EPurgShape : uint8
{
	Cube,
	Sphere,
	Cylinder,
	Cone,
	Plane
};

/**
 * Everything in PURGATORY is built from engine primitives and two generated materials,
 * so there are no art assets to import. These helpers keep that construction short.
 */
namespace PurgatoryVisuals
{
	UStaticMesh* GetShape(EPurgShape Shape);

	/** Opaque unlit emissive. Falls back to the engine's lit shape material if M_Glow is missing. */
	UMaterialInstanceDynamic* MakeGlow(UObject* Outer, const FLinearColor& Color, float Intensity);

	/** Translucent fresnel "spirit" material. Rim 1 = bright edges, Rim 0 = flat haze. */
	UMaterialInstanceDynamic* MakeGhost(UObject* Outer, const FLinearColor& Color, float Intensity, float Opacity, float Rim = 1.f);

	void SetGlow(UMaterialInstanceDynamic* MID, const FLinearColor& Color, float Intensity);
	void SetOpacity(UMaterialInstanceDynamic* MID, float Opacity);

	/** Creates, attaches and registers a collision-free mesh component on Owner. */
	UStaticMeshComponent* AddMesh(AActor* Owner, USceneComponent* Parent, EPurgShape Shape, const FTransform& Relative, UMaterialInterface* Material);

	/** Word-wraps to MaxChars per line, keeping existing line breaks. */
	FString WrapText(const FString& In, int32 MaxChars);

	/** Rotation that points +X from From toward To (text renders face +X). */
	FRotator FaceToward(const FVector& From, const FVector& To);

	void StyleText(UTextRenderComponent* Text, float WorldSize, const FColor& Color, bool bCentered);
}
