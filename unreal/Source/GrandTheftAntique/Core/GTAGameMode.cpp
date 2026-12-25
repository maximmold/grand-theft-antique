#include "Core/GTAGameMode.h"
#include "Audio/GTAMusicRadioManager.h"
#include "Core/GTAGameState.h"
#include "Characters/PappyCharacter.h"
#include "UI/GTAHud.h"
#include "World/SanPatinaWorldBuilder.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AGTAGameMode::AGTAGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = APappyCharacter::StaticClass();
	HUDClass = AGTAHud::StaticClass();
	GameStateClass = AGTAGameState::StaticClass();
}

void AGTAGameMode::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Ensure a SanPatinaWorldBuilder exists (auto-spawns the 5-district Lumen open world in blank Entry map!)
	AActor* Existing = UGameplayStatics::GetActorOfClass(World, ASanPatinaWorldBuilder::StaticClass());
	if (Existing)
	{
		WorldBuilder = Cast<ASanPatinaWorldBuilder>(Existing);
	}
	else
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WorldBuilder = World->SpawnActor<ASanPatinaWorldBuilder>(ASanPatinaWorldBuilder::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}

	// Auto-spawn procedural 1960s Beatles-style Brit-Rock radio & vintage SFX manager
	if (!AGTAMusicRadioManager::Get(World))
	{
		FActorSpawnParameters AudioParams;
		AudioParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		MusicRadioManager = World->SpawnActor<AGTAMusicRadioManager>(AGTAMusicRadioManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, AudioParams);
	}

	// Place Pappy right outside his 1910 Farmhouse front porch overlooking the gravel drive & '65 VW Bus!
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		PlayerPawn->SetActorLocation(FVector(-26000.0f, -1200.0f, 120.0f), false, nullptr, ETeleportType::TeleportPhysics);
		PlayerPawn->SetActorRotation(FRotator(0.0f, 0.0f, 0.0f));
	}
}

void AGTAGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AGTAGameState* GS = GetGameState<AGTAGameState>())
	{
		GS->TickSystems(DeltaSeconds);
		if (WorldBuilder)
		{
			WorldBuilder->UpdateDayNightCycle(GS->TimeOfDayHours, GS->GetNightBlendAlpha(), GS->CurrentZone);
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
			{
				GS->CurrentDistrictName = WorldBuilder->ResolveDistrictName(PlayerPawn->GetActorLocation(), GS->CurrentZone);
			}
		}
	}
}
