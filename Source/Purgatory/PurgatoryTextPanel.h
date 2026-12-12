#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PurgatoryTextPanel.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;
class UTextRenderComponent;

/** A floating slab of text in world space (readable in VR), with a typewriter reveal. */
UCLASS()
class PURGATORY_API APurgatoryTextPanel : public AActor
{
	GENERATED_BODY()

public:
	APurgatoryTextPanel();

	void Configure(float InWidth, float InHeight, int32 InWrapChars, float BodySize, const FLinearColor& Accent);
	void SetContent(const FString& Title, const FString& Body, bool bTypewriter = true);
	void AppendBody(const FString& More);
	void SetPanelVisible(bool bVisible);

	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;

	UPROPERTY()
	TObjectPtr<USceneComponent> Content;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> TitleText;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> BodyText;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> AccentMID;

	FString FullBody;
	float Revealed = 0.f;
	int32 WrapChars = 40;
	float Width = 150.f;
	float Height = 150.f;
	float Age = 0.f;
	bool bBuilt = false;
};
