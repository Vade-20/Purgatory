#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PurgatoryButton.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;
class APurgatoryButton;

DECLARE_DELEGATE_OneParam(FPurgatoryButtonPressed, APurgatoryButton*);

/** A floating glowing plate the player points a laser (or the mouse crosshair) at and pulls the trigger. */
UCLASS()
class PURGATORY_API APurgatoryButton : public AActor
{
	GENERATED_BODY()

public:
	APurgatoryButton();

	void Setup(int32 InId, const FString& InLabel, const FLinearColor& InColor, float Width, float Height);
	void SetLabel(const FString& InLabel);
	void SetButtonEnabled(bool bInEnabled);
	bool IsButtonEnabled() const { return bEnabled; }
	void SetHovered(bool bInHovered);
	void Press();
	int32 GetId() const { return Id; }

	FPurgatoryButtonPressed OnPressed;

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<USceneComponent> Visual;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plate;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Frame;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> PlateMID;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FrameMID;

	int32 Id = 0;
	float PlateWidth = 60.f;
	float PlateHeight = 15.f;
	FLinearColor BaseColor = FLinearColor::White;
	bool bEnabled = false;
	bool bHovered = false;
	float HoverAlpha = 0.f;
	float Flash = 0.f;
	float Appear = 0.f;
	float Age = 0.f;
};
