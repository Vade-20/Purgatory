#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PurgatoryPlayerController.generated.h"

/** Keeps the camera and input fully alive while the settings menu has the game paused. */
UCLASS()
class PURGATORY_API APurgatoryPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	APurgatoryPlayerController()
	{
		bShouldPerformFullTickWhenPaused = true;
	}
};
