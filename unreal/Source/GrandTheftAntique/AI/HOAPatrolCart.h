#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "HOAPatrolCart.generated.h"

class USceneComponent;
class UBoxComponent;
class UPointLightComponent;
class AGTAGameState;
class ADonutBoxActor;

/**
 * Comedic low-speed San Patina HOA Security Golf Cart pursuer.
 * Patrols cul-de-sac waypoints when Polite Heat is 0, chases Pappy or his vintage VW
 * with spinning amber beacon and clipboard-waving HOA guard during Polite Heat,
 * stops happily for Glazed Donut Boxes, and freezes to nod intently during Dad Stories.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AHOAPatrolCart : public APawn
{
	GENERATED_BODY()

public:
	AHOAPatrolCart();

	UPROPERTY(EditAnywhere, Category = "HOA")
	TArray<FVector> PatrolWaypoints;

	UPROPERTY(EditAnywhere, Category = "HOA")
	float PatrolSpeedCm = 480.0f;

	UPROPERTY(EditAnywhere, Category = "HOA")
	float ChaseSpeedCm = 1160.0f;

	UPROPERTY(EditAnywhere, Category = "HOA")
	float CitationRangeCm = 560.0f;

	void ApplyDadStoryFreeze(float Duration);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildCartVisuals();
	void SteerToward(const FVector& TargetPos, float SpeedCm, float DeltaSeconds);
	void DoPatrol(float DeltaSeconds);
	void AnimateCartAndGuard(float DeltaSeconds, bool bChasing, bool bListeningToStory, bool bEatingDonuts);
	void SettleToGround(float DeltaSeconds);
	ADonutBoxActor* FindNearestDonut() const;
	FVector GetActivePlayerPosition() const;

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UBoxComponent> CollisionBox;

	UPROPERTY()
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> LightbarPivot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> BeaconLight;

	UPROPERTY()
	TObjectPtr<USceneComponent> GuardPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> GuardHead;

	UPROPERTY()
	TObjectPtr<USceneComponent> GuardLeftArm;

	UPROPERTY()
	TObjectPtr<USceneComponent> GuardRightArm;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> SteerPivots;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> SpinPivots;

	FVector HorizontalVelocity = FVector::ZeroVector;
	int32 WaypointIndex = 0;
	float FreezeTimer = 0.0f;
	float ShoutCooldown = 3.0f;
	bool bDonutShoutDone = false;
	float AnimTime = 0.0f;
	float PrevYawDeg = 0.0f;
	int32 ShoutIndex = 0;
	bool bVisualsBuilt = false;
};
