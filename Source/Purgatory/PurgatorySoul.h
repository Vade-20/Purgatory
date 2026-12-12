#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PurgatorySoul.generated.h"

class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

DECLARE_DELEGATE(FSoulEvent);

/** A translucent robed spirit that drifts in from the queue, waits for judgement, then ascends or falls. */
UCLASS()
class PURGATORY_API APurgatorySoul : public AActor
{
	GENERATED_BODY()

public:
	APurgatorySoul();

	void Init(const FLinearColor& InTint);
	void Approach(const FVector& Target, float Duration, FSoulEvent OnArrived);
	void Depart(bool bHeaven, FSoulEvent OnDone);
	void SetLookTarget(const FVector& InLookTarget) { LookTarget = InLookTarget; }

	virtual void Tick(float DeltaSeconds) override;

private:
	enum class EState : uint8 { Idle, Approaching, Waiting, Ascending, Falling };

	void SetFade(float Alpha);
	static FVector Bezier(const FVector& A, const FVector& B, const FVector& C, const FVector& D, float T);

	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<USceneComponent> Body;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Wisps;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SpiritMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CoreMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> EyeMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> WispMID;

	EState State = EState::Idle;
	FLinearColor Tint = FLinearColor::White;
	FVector Start = FVector::ZeroVector;
	FVector P1 = FVector::ZeroVector;
	FVector P2 = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	FVector LookTarget = FVector(0.f, 0.f, 160.f);
	float Duration = 1.f;
	float T = 0.f;
	float Age = 0.f;
	FSoulEvent Pending;
};
