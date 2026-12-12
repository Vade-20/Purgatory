#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PurgatoryGameMode.generated.h"

/** Spawns the VR pawn, builds the world, and starts the Director. Works in any (even empty) level. */
UCLASS()
class PURGATORY_API APurgatoryGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APurgatoryGameMode();
	virtual void StartPlay() override;
};
