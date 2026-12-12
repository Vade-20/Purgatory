#include "PurgatoryGameMode.h"

#include "Engine/World.h"
#include "PurgatoryDirector.h"
#include "PurgatoryEnvironment.h"
#include "PurgatoryPawn.h"
#include "PurgatoryPlayerController.h"

APurgatoryGameMode::APurgatoryGameMode()
{
	DefaultPawnClass = APurgatoryPawn::StaticClass();
	PlayerControllerClass = APurgatoryPlayerController::StaticClass();
}

void APurgatoryGameMode::StartPlay()
{
	Super::StartPlay();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// One game mode for both levels: the title screen (MainMenu) and the judgement (Purgatory).
	const bool bMenu = GetWorld()->GetMapName().Contains(TEXT("MainMenu"));

	APurgatoryEnvironment* Environment = GetWorld()->SpawnActorDeferred<APurgatoryEnvironment>(
		APurgatoryEnvironment::StaticClass(), FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Environment)
	{
		Environment->SetMenuMode(bMenu);
		Environment->FinishSpawning(FTransform::Identity);
	}

	APurgatoryDirector* Director = GetWorld()->SpawnActor<APurgatoryDirector>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Director)
	{
		if (bMenu)
		{
			Director->BeginMenu(Environment);
		}
		else
		{
			Director->Begin(Environment);
		}
	}
}
