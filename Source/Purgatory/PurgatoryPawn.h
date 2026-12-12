#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PurgatoryPawn.generated.h"

class APurgatoryButton;
class UCameraComponent;
class UInputAction;
class UMaterialInstanceDynamic;
class UMotionControllerComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * The Arbiter. Stands still on the dais (no locomotion, so no motion sickness).
 * VR: head-tracked camera, a laser from each controller, trigger to choose, right stick to snap-turn.
 * Desktop fallback (no headset): mouse to look, centre crosshair, left click / space to choose.
 */
UCLASS()
class PURGATORY_API APurgatoryPawn : public APawn
{
	GENERATED_BODY()

public:
	APurgatoryPawn();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;

	bool IsInVR() const { return bVR; }

	/** Face the souls and stand on the dais centre, wherever the player is in their room. */
	void Recenter();

private:
	struct FPointer
	{
		TWeakObjectPtr<APurgatoryButton> Hovered;
		bool bRight = true;
	};

	void UpdatePointer(FPointer& Pointer, const FVector& Start, const FVector& Dir, UStaticMeshComponent* Laser, UStaticMeshComponent* Dot, UMaterialInstanceDynamic* LaserMID);
	void Select(FPointer& Pointer);
	void Buzz(bool bRight, float Amplitude, float Seconds);

	void OnSelectRight(const FInputActionValue& Value);
	void OnSelectLeft(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnTurn(const FInputActionValue& Value);
	void OnRecenter(const FInputActionValue& Value);
	void OnMenu(const FInputActionValue& Value);
	void ApplyRecenter();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> PawnRoot;

	/** Tracking space. Offset at runtime to re-centre the player and to fix eye-level (non-floor) origins. */
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> VROrigin;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMotionControllerComponent> LeftAim;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UMotionControllerComponent> RightAim;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LeftHand;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RightHand;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LeftLaser;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RightLaser;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> LeftDot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RightDot;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> LeftLaserMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RightLaserMID;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_SelectRight;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_SelectLeft;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Look;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Turn;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Recenter;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Menu;

	/** Seconds of vibration left per hand (0 left, 1 right). Counted down in Tick, which runs while paused. */
	float HapticTime[2] = { 0.f, 0.f };

	FPointer LeftPointer;
	FPointer RightPointer;
	bool bVR = false;
	float TurnCooldown = 0.f;
	float WornTime = 0.f;
	bool bCalibrated = false;
	bool bPendingRecenter = false;
};
