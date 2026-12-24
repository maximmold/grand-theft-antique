#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GTAGameMode.generated.h"

class ASanPatinaWorldBuilder;
class AGTAMusicRadioManager;

UCLASS()
class GRANDTHEFTANTIQUE_API AGTAGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AGTAGameMode();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<ASanPatinaWorldBuilder> WorldBuilder;

	UPROPERTY()
	TObjectPtr<AGTAMusicRadioManager> MusicRadioManager;
};
