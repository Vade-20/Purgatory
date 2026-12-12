#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PurgatoryVisuals.h"
#include "PurgatoryEnvironment.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;

/**
 * Builds the whole world of PURGATORY at runtime from primitives:
 * the judge's dais floating in a violet void, a stairway rising to a door of light (left),
 * a burning pit ringed with obsidian spikes (right), a bridge to the Gate of the Dead (ahead),
 * whose doors open to let each soul out, and a watching eye high in the void.
 */
UCLASS()
class PURGATORY_API APurgatoryEnvironment : public AActor
{
	GENERATED_BODY()

public:
	APurgatoryEnvironment();

	static const FVector HeavenDoor;
	static const FVector HellPit;
	/** X of the Gate of the Dead at the far end of the bridge. Souls wait behind it. */
	static const float GateX;

	/** Swing the gate's doors open (a soul is coming) or shut. On the title screen: fling the great doors wide. */
	void SetGateOpen(bool bOpen);

	/** Build the title-screen hall instead of the judgement world. Set before BeginPlay. */
	void SetMenuMode(bool bInMenu) { bMenuMode = bInMenu; }

	/** Flare the gate (or pit) a soul was just sent to. */
	void Pulse(bool bHeaven);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildAtmosphere();
	void BuildDais();
	void BuildHeaven();
	void BuildHell();
	void BuildBridgeAndGate();
	void BuildEye();
	void BuildTitleHall();
	void BuildGrandGate(float X, bool bWithScales, float HallDepth);
	void BuildMotes();

	UInstancedStaticMeshComponent* AddISM(USceneComponent* Parent, EPurgShape Shape, UMaterialInterface* Material);
	UStaticMeshComponent* Mesh(EPurgShape Shape, const FVector& Loc, const FRotator& Rot, const FVector& Scale, UMaterialInterface* Material, USceneComponent* Parent = nullptr);
	UPointLightComponent* AddLight(const FVector& Loc, const FLinearColor& Color, float Candela, float Radius);
	UMaterialInstanceDynamic* Solid(const FLinearColor& Color);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<USceneComponent> RunePivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> GateLeftHinge;

	UPROPERTY()
	TObjectPtr<USceneComponent> GateRightHinge;


	UPROPERTY()
	TObjectPtr<UPointLightComponent> GateLight;

	// Title hall
	UPROPERTY()
	TObjectPtr<USceneComponent> ScalesBeam;

	UPROPERTY()
	TObjectPtr<USceneComponent> PanLeft;

	UPROPERTY()
	TObjectPtr<USceneComponent> PanRight;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Logo;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> ShaftMID;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> HallInnerLight;

	bool bMenuMode = false;
	FVector LogoBase = FVector::ZeroVector;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> HeavenLight;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> HellLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> DoorMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LavaMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EyeMID;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Motes;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> Embers;

	UPROPERTY()
	TObjectPtr<UInstancedStaticMeshComponent> HeavenMotes;


	struct FParticle
	{
		FVector Pos;
		float Speed;
		float Phase;
		float Scale;
	};

	TArray<FParticle> MoteData;
	TArray<FParticle> EmberData;
	TArray<FParticle> HeavenMoteData;
	TArray<FTransform> Scratch;

	float Age = 0.f;
	float HeavenPulse = 0.f;
	float HellPulse = 0.f;
	float GateOpen = 0.f;
	float GateTarget = 0.f;
};
