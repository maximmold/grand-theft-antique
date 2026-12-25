#include "AI/HOAPatrolCart.h"
#include "Core/GTAGameState.h"
#include "Procedural/GTAMeshHelper.h"
#include "World/GTAInteractables.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const TArray<FString> GHOAChaseShouts = {
		TEXT("SIR! NUMBERS 1 THROUGH 10 ONLY AT THIS ESTATE SALE!"),
		TEXT("GET THAT VOLKSWAGEN OFF THE HOA BEGONIAS!"),
		TEXT("PUT DOWN THE 1958 STARBURST CLOCK AND STEP AWAY FROM THE BUS!"),
		TEXT("DISPATCH! WE HAVE AN UNPERMITTED ROOF RACK IN MAPLEWOOD!"),
		TEXT("THAT'S A $150 MUNICIPAL ETIQUETTE CITATION, PAPPY!")
	};
}

AHOAPatrolCart::AHOAPatrolCart()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->InitBoxExtent(FVector(128.0f, 75.0f, 92.0f));
	CollisionBox->SetRelativeLocation(FVector(0.0f, 0.0f, 92.0f));
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionBox->SetupAttachment(SceneRoot);

	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
	BodyPivot->SetupAttachment(SceneRoot);

	LightbarPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LightbarPivot"));
	LightbarPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 206.0f));
	LightbarPivot->SetupAttachment(BodyPivot);

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetLightColor(FLinearColor(1.0f, 0.66f, 0.08f));
	BeaconLight->SetIntensity(3500.0f);
	BeaconLight->SetAttenuationRadius(1100.0f);
	BeaconLight->SetCastShadows(false);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 22.0f));
	BeaconLight->SetupAttachment(LightbarPivot);

	GuardPivot = CreateDefaultSubobject<USceneComponent>(TEXT("GuardPivot"));
	GuardPivot->SetRelativeLocation(FVector(-24.0f, -26.0f, 94.0f));
	GuardPivot->SetupAttachment(BodyPivot);

	GuardHead = CreateDefaultSubobject<USceneComponent>(TEXT("GuardHead"));
	GuardHead->SetRelativeLocation(FVector(0.0f, 0.0f, 56.0f));
	GuardHead->SetupAttachment(GuardPivot);

	GuardLeftArm = CreateDefaultSubobject<USceneComponent>(TEXT("GuardLeftArm"));
	GuardLeftArm->SetRelativeLocation(FVector(4.0f, -20.0f, 40.0f));
	GuardLeftArm->SetRelativeRotation(FRotator(54.0f, 0.0f, 10.0f));
	GuardLeftArm->SetupAttachment(GuardPivot);

	GuardRightArm = CreateDefaultSubobject<USceneComponent>(TEXT("GuardRightArm"));
	GuardRightArm->SetRelativeLocation(FVector(4.0f, 20.0f, 40.0f));
	GuardRightArm->SetRelativeRotation(FRotator(52.0f, 0.0f, -14.0f));
	GuardRightArm->SetupAttachment(GuardPivot);
}

void AHOAPatrolCart::BeginPlay()
{
	Super::BeginPlay();

	if (!bVisualsBuilt)
	{
		BuildCartVisuals();
		bVisualsBuilt = true;
	}

	PrevYawDeg = GetActorRotation().Yaw;
}

void AHOAPatrolCart::BuildCartVisuals()
{
	UMaterialInstanceDynamic* CreamMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.93f, 0.91f, 0.84f));
	UMaterialInstanceDynamic* NavyStripeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.12f, 0.28f, 0.58f));
	UMaterialInstanceDynamic* DarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.15f, 0.17f));
	UMaterialInstanceDynamic* TireMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.09f, 0.09f, 0.10f));
	UMaterialInstanceDynamic* SeatMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.68f, 0.56f, 0.42f));
	UMaterialInstanceDynamic* GlassMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.66f, 0.84f, 0.92f), 0.15f);
	UMaterialInstanceDynamic* AmberGlowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.68f, 0.06f), 2.8f);
	UMaterialInstanceDynamic* HeadlightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.96f, 0.78f), 1.8f);
	UMaterialInstanceDynamic* GuardShirtMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.35f, 0.62f));
	UMaterialInstanceDynamic* SkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.85f, 0.68f, 0.56f));
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.90f, 0.93f), 0.25f);
	UMaterialInstanceDynamic* ClipboardMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.54f, 0.35f, 0.18f));
	UMaterialInstanceDynamic* PaperMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.97f, 0.96f, 0.90f));

	// Curved cream HOA golf cart lower cowl & rear deck (+X = forward, +Z = up)
	const TArray<FVector2D> CartProfileXZ = {
		FVector2D(-124.0f, 34.0f),
		FVector2D(-118.0f, 78.0f),
		FVector2D(-28.0f, 78.0f),
		FVector2D(-18.0f, 42.0f),
		FVector2D(54.0f, 42.0f),
		FVector2D(74.0f, 84.0f),
		FVector2D(122.0f, 72.0f),
		FVector2D(126.0f, 32.0f)
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyPivot, CartProfileXZ, 68.0f, 8.0f, FVector::ZeroVector, CreamMat);

	// Classic San Patina HOA blue side livery stripe + front/rear bumpers
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(238.0f, 140.0f, 12.0f), FVector(0.0f, 0.0f, 56.0f), FRotator::ZeroRotator, NavyStripeMat);
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(12.0f, 128.0f, 14.0f), FVector(128.0f, 0.0f, 36.0f), FRotator::ZeroRotator, DarkMat);
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(12.0f, 128.0f, 14.0f), FVector(-128.0f, 0.0f, 36.0f), FRotator::ZeroRotator, DarkMat);

	// Dual round front headlights
	for (float SideY : { -42.0f, 42.0f })
	{
		FGTAMeshHelper::AddSphere(this, BodyPivot, 10.0f, FVector(124.0f, SideY, 60.0f), FVector(0.55f, 1.0f, 1.0f), HeadlightMat);
		FGTAMeshHelper::AddTorus(this, BodyPivot, 10.0f, 2.0f, 14, 8, FVector(125.0f, SideY, 60.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	}

	// Cushioned tan bench seat, backrest, armrests & steering wheel (driver sits left, -Y)
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(46.0f, 118.0f, 18.0f), FVector(-26.0f, 0.0f, 86.0f), FRotator::ZeroRotator, SeatMat);
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(16.0f, 116.0f, 48.0f), FVector(-56.0f, 0.0f, 114.0f), FRotator(8.0f, 0.0f, 0.0f), SeatMat);
	for (float ArmY : { -62.0f, 62.0f })
	{
		FGTAMeshHelper::AddBox(this, BodyPivot, FVector(44.0f, 8.0f, 8.0f), FVector(-26.0f, ArmY, 104.0f), FRotator::ZeroRotator, DarkMat);
	}
	FGTAMeshHelper::AddCylinder(this, BodyPivot, 3.5f, 64.0f, FVector(44.0f, -26.0f, 98.0f), FRotator(-28.0f, 0.0f, 0.0f), DarkMat);
	FGTAMeshHelper::AddTorus(this, BodyPivot, 14.0f, 2.6f, 16, 8, FVector(30.0f, -26.0f, 124.0f), FRotator(62.0f, 0.0f, 0.0f), DarkMat);

	// Tinted windshield, sculpted canopy roof & 4 tubular struts
	FGTAMeshHelper::AddBox(this, BodyPivot, FVector(4.0f, 118.0f, 72.0f), FVector(78.0f, 0.0f, 144.0f), FRotator(12.0f, 0.0f, 0.0f), GlassMat);
	const TArray<FVector2D> CanopyProfileXZ = {
		FVector2D(-106.0f, 192.0f),
		FVector2D(-92.0f, 204.0f),
		FVector2D(94.0f, 204.0f),
		FVector2D(108.0f, 192.0f)
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyPivot, CanopyProfileXZ, 70.0f, 6.0f, FVector::ZeroVector, CreamMat);
	for (float StrutY : { -62.0f, 62.0f })
	{
		FGTAMeshHelper::AddCylinder(this, BodyPivot, 2.8f, 122.0f, FVector(80.0f, StrutY, 136.0f), FRotator(-8.0f, 0.0f, 0.0f), DarkMat);
		FGTAMeshHelper::AddCylinder(this, BodyPivot, 2.8f, 122.0f, FVector(-82.0f, StrutY, 136.0f), FRotator::ZeroRotator, DarkMat);
	}

	// Spinning Amber Security Beacon mounted on roof LightbarPivot
	FGTAMeshHelper::AddBox(this, LightbarPivot, FVector(18.0f, 52.0f, 7.0f), FVector(0.0f, 0.0f, 3.0f), FRotator::ZeroRotator, DarkMat);
	FGTAMeshHelper::AddCylinder(this, LightbarPivot, 9.0f, 16.0f, FVector(0.0f, -15.0f, 14.0f), FRotator::ZeroRotator, AmberGlowMat);
	FGTAMeshHelper::AddCylinder(this, LightbarPivot, 9.0f, 16.0f, FVector(0.0f, 15.0f, 14.0f), FRotator::ZeroRotator, AmberGlowMat);
	FGTAMeshHelper::AddTorus(this, LightbarPivot, 11.0f, 3.0f, 14, 8, FVector(0.0f, 0.0f, 16.0f), FRotator::ZeroRotator, AmberGlowMat);

	// Articulated HOA Security Guard (seated at GuardPivot, facing +X)
	const TArray<FVector2D> GuardTorsoRZ = {
		FVector2D(17.0f, 0.0f),
		FVector2D(19.0f, 18.0f),
		FVector2D(18.0f, 42.0f),
		FVector2D(11.0f, 52.0f),
		FVector2D(0.0f, 53.0f)
	};
	FGTAMeshHelper::AddLathe(this, GuardPivot, GuardTorsoRZ, 16, FVector::ZeroVector, FVector(0.92f, 1.08f, 1.0f), GuardShirtMat);
	// Shiny chrome HOA badge on left chest
	FGTAMeshHelper::AddSphere(this, GuardPivot, 4.5f, FVector(16.0f, -9.0f, 34.0f), FVector(0.35f, 1.0f, 1.0f), ChromeMat);

	// Guard Head with aviator sunglasses & navy peaked security cap
	FGTAMeshHelper::AddSphere(this, GuardHead, 14.5f, FVector(0.0f, 0.0f, 8.0f), FVector(1.0f, 0.95f, 1.06f), SkinMat);
	FGTAMeshHelper::AddBox(this, GuardHead, FVector(4.5f, 20.0f, 5.5f), FVector(13.5f, 0.0f, 10.0f), FRotator::ZeroRotator, DarkMat);
	FGTAMeshHelper::AddCylinder(this, GuardHead, 15.5f, 9.0f, FVector(0.0f, 0.0f, 20.0f), FRotator::ZeroRotator, NavyStripeMat);
	FGTAMeshHelper::AddBox(this, GuardHead, FVector(14.0f, 18.0f, 2.5f), FVector(14.0f, 0.0f, 16.5f), FRotator(-10.0f, 0.0f, 0.0f), DarkMat);

	// Guard Left Arm (steering)
	FGTAMeshHelper::AddCylinder(this, GuardLeftArm, 5.8f, 34.0f, FVector(0.0f, 0.0f, -17.0f), FRotator::ZeroRotator, GuardShirtMat);
	FGTAMeshHelper::AddSphere(this, GuardLeftArm, 5.2f, FVector(0.0f, 0.0f, -35.0f), FVector::OneVector, SkinMat);

	// Guard Right Arm holding HOA Citation Clipboard!
	FGTAMeshHelper::AddCylinder(this, GuardRightArm, 5.8f, 34.0f, FVector(0.0f, 0.0f, -17.0f), FRotator::ZeroRotator, GuardShirtMat);
	FGTAMeshHelper::AddSphere(this, GuardRightArm, 5.2f, FVector(0.0f, 0.0f, -35.0f), FVector::OneVector, SkinMat);
	FGTAMeshHelper::AddBox(this, GuardRightArm, FVector(3.0f, 19.0f, 25.0f), FVector(7.0f, 0.0f, -40.0f), FRotator::ZeroRotator, ClipboardMat);
	FGTAMeshHelper::AddBox(this, GuardRightArm, FVector(3.6f, 15.0f, 20.0f), FVector(7.6f, 0.0f, -40.0f), FRotator::ZeroRotator, PaperMat);
	FGTAMeshHelper::AddBox(this, GuardRightArm, FVector(4.4f, 7.0f, 3.0f), FVector(7.6f, 0.0f, -29.0f), FRotator::ZeroRotator, ChromeMat);

	// 4 Steering & Spinning Golf Cart Wheels (front 2 steer, all 4 spin)
	SteerPivots.Empty();
	SpinPivots.Empty();

	const FVector WheelOffsets[4] = {
		FVector(82.0f, -72.0f, 28.0f),  // Front Left
		FVector(82.0f,  72.0f, 28.0f),  // Front Right
		FVector(-82.0f, -72.0f, 28.0f), // Rear Left
		FVector(-82.0f,  72.0f, 28.0f)  // Rear Right
	};

	for (int32 Idx = 0; Idx < 4; ++Idx)
	{
		USceneComponent* WheelParent = SceneRoot;
		if (Idx < 2)
		{
			USceneComponent* SteerPivot = NewObject<USceneComponent>(this, MakeUniqueObjectName(this, USceneComponent::StaticClass(), TEXT("WheelSteer")));
			SteerPivot->SetRelativeLocation(WheelOffsets[Idx]);
			SteerPivot->SetupAttachment(SceneRoot);
			SteerPivot->RegisterComponent();
			SteerPivots.Add(SteerPivot);
			WheelParent = SteerPivot;
		}

		USceneComponent* SpinPivot = NewObject<USceneComponent>(this, MakeUniqueObjectName(this, USceneComponent::StaticClass(), TEXT("WheelSpin")));
		SpinPivot->SetRelativeLocation(Idx < 2 ? FVector::ZeroVector : WheelOffsets[Idx]);
		SpinPivot->SetupAttachment(WheelParent);
		SpinPivot->RegisterComponent();
		SpinPivots.Add(SpinPivot);

		// Tire torus & hubcap aligned with axle along local Y (Roll = 90 deg)
		FGTAMeshHelper::AddTorus(this, SpinPivot, 20.0f, 8.0f, 18, 10, FVector::ZeroVector, FRotator(0.0f, 0.0f, 90.0f), TireMat);
		FGTAMeshHelper::AddCylinder(this, SpinPivot, 14.0f, 14.0f, FVector::ZeroVector, FRotator(0.0f, 0.0f, 90.0f), ChromeMat);
		// Spoke bar so wheel spin is unmistakably visible
		FGTAMeshHelper::AddBox(this, SpinPivot, FVector(22.0f, 16.0f, 3.5f), FVector::ZeroVector, FRotator::ZeroRotator, DarkMat);
	}
}

void AHOAPatrolCart::ApplyDadStoryFreeze(float Duration)
{
	FreezeTimer = FMath::Max(FreezeTimer, Duration);
	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			GS->BroadcastShoutout(TEXT("HOA Guard"),
				TEXT("Wait--a dual-port 1600cc flat-four?! Hold on, tell me how you tuned the carb..."));
		}
	}
}

void AHOAPatrolCart::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;
	ShoutCooldown = FMath::Max(0.0f, ShoutCooldown - DeltaSeconds);

	UWorld* World = GetWorld();
	AGTAGameState* GS = World ? World->GetGameState<AGTAGameState>() : nullptr;
	const bool bCanChase = GS && GS->PoliteHeatStars > 0 && GS->CurrentZone == TEXT("OVERWORLD");
	const bool bIsActivelyChasing = bCanChase && FreezeTimer <= 0.0f;

	// Spin amber security beacon faster & flash light brighter during active Polite Heat pursuit
	if (LightbarPivot)
	{
		const float SpinRateDeg = bIsActivelyChasing ? 660.0f : 130.0f;
		LightbarPivot->AddLocalRotation(FRotator(0.0f, SpinRateDeg * DeltaSeconds, 0.0f));
	}
	if (BeaconLight)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(AnimTime * (bIsActivelyChasing ? 14.0f : 3.2f));
		const float Intensity = bIsActivelyChasing ? (4500.0f + Pulse * 6500.0f) : (1400.0f + Pulse * 1200.0f);
		BeaconLight->SetIntensity(Intensity);
	}

	// Dad-Story Freeze state: brake cleanly and nod intently
	if (FreezeTimer > 0.0f)
	{
		FreezeTimer = FMath::Max(0.0f, FreezeTimer - DeltaSeconds);
		HorizontalVelocity = FMath::VInterpTo(HorizontalVelocity, FVector::ZeroVector, DeltaSeconds, 8.0f);
		AddActorWorldOffset(HorizontalVelocity * DeltaSeconds, true);
		SettleToGround(DeltaSeconds);
		AnimateCartAndGuard(DeltaSeconds, false, true, false);
		return;
	}

	// Check for nearby Glazed Donut Box distraction within 2500cm!
	if (ADonutBoxActor* Donut = FindNearestDonut())
	{
		const FVector DonutLoc = Donut->GetActorLocation();
		const float DistDonut = FVector::Dist2D(GetActorLocation(), DonutLoc);
		if (DistDonut > 240.0f)
		{
			SteerToward(DonutLoc, PatrolSpeedCm * 1.4f, DeltaSeconds);
		}
		else
		{
			HorizontalVelocity = FMath::VInterpTo(HorizontalVelocity, FVector::ZeroVector, DeltaSeconds, 8.0f);
			if (!bDonutShoutDone && GS)
			{
				bDonutShoutDone = true;
				GS->BroadcastShoutout(TEXT("HOA Guard"),
					TEXT("Ooh, fresh glazed donuts! Dispatch, taking a quick 10-second break..."));
			}
		}
		AddActorWorldOffset(HorizontalVelocity * DeltaSeconds, true);
		SettleToGround(DeltaSeconds);
		AnimateCartAndGuard(DeltaSeconds, false, false, true);
		return;
	}
	else
	{
		bDonutShoutDone = false;
	}

	// Active Polite Heat Chase vs Calm Cul-de-Sac Patrol
	if (bCanChase)
	{
		const FVector TargetPos = GetActivePlayerPosition();
		const float Dist = FVector::Dist2D(GetActorLocation(), TargetPos);
		const float StarBoost = 1.0f + static_cast<float>(GS->PoliteHeatStars - 1) * 0.14f;
		SteerToward(TargetPos, ChaseSpeedCm * StarBoost, DeltaSeconds);

		if (Dist <= CitationRangeCm)
		{
			const int32 PrevStars = GS->PoliteHeatStars;
			GS->AddCitationPressure(DeltaSeconds * 0.24f);

			// If the HOA citation just cleared unbanked loot, respawn estate sale antiques so Pappy can try again!
			if (PrevStars > 0 && GS->PoliteHeatStars == 0 && GS->CitationPressure <= 0.0f && World)
			{
				for (TActorIterator<AAntiquePickup> It(World); It; ++It)
				{
					if (AAntiquePickup* Pickup = *It)
					{
						if (Pickup->bCollected)
						{
							Pickup->RespawnAntique();
						}
					}
				}
			}

			if (ShoutCooldown <= 0.0f)
			{
				ShoutCooldown = 5.0f;
				GS->BroadcastShoutout(TEXT("HOA Security Cart"), GHOAChaseShouts[ShoutIndex % GHOAChaseShouts.Num()]);
				ShoutIndex++;
			}
		}
		else if (Dist <= 1800.0f && ShoutCooldown <= 0.0f)
		{
			ShoutCooldown = 7.5f;
			GS->BroadcastShoutout(TEXT("HOA Security Cart"), GHOAChaseShouts[ShoutIndex % GHOAChaseShouts.Num()]);
			ShoutIndex++;
		}
	}
	else
	{
		DoPatrol(DeltaSeconds);
	}

	AddActorWorldOffset(HorizontalVelocity * DeltaSeconds, true);
	SettleToGround(DeltaSeconds);
	AnimateCartAndGuard(DeltaSeconds, bCanChase, false, false);
}

void AHOAPatrolCart::DoPatrol(float DeltaSeconds)
{
	if (PatrolWaypoints.Num() == 0)
	{
		HorizontalVelocity = FMath::VInterpTo(HorizontalVelocity, FVector::ZeroVector, DeltaSeconds, 6.0f);
		return;
	}

	WaypointIndex = WaypointIndex % PatrolWaypoints.Num();
	FVector Waypoint = PatrolWaypoints[WaypointIndex];
	if (FVector::Dist2D(GetActorLocation(), Waypoint) < 240.0f)
	{
		WaypointIndex = (WaypointIndex + 1) % PatrolWaypoints.Num();
		Waypoint = PatrolWaypoints[WaypointIndex];
	}
	SteerToward(Waypoint, PatrolSpeedCm, DeltaSeconds);
}

void AHOAPatrolCart::SteerToward(const FVector& TargetPos, float SpeedCm, float DeltaSeconds)
{
	FVector ToTarget = TargetPos - GetActorLocation();
	ToTarget.Z = 0.0f;
	if (ToTarget.SizeSquared() < 400.0f)
	{
		return;
	}

	const FVector Dir = ToTarget.GetSafeNormal();
	HorizontalVelocity = FMath::VInterpTo(HorizontalVelocity, Dir * SpeedCm, DeltaSeconds, 5.0f);

	const float TargetYawDeg = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	const FRotator CurrentRot = GetActorRotation();
	const FRotator NewRot = FMath::RInterpTo(CurrentRot, FRotator(0.0f, TargetYawDeg, 0.0f), DeltaSeconds, 6.0f);
	SetActorRotation(NewRot);
}

void AHOAPatrolCart::SettleToGround(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Loc = GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(HOACartGround), false, this);
	const FVector Start = Loc + FVector(0.0f, 0.0f, 160.0f);
	const FVector End = Loc - FVector(0.0f, 0.0f, 400.0f);

	float TargetZ = 0.0f;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_WorldStatic, Params))
	{
		TargetZ = Hit.ImpactPoint.Z;
	}

	const float NewZ = FMath::FInterpTo(Loc.Z, TargetZ, DeltaSeconds, 12.0f);
	if (!FMath::IsNearlyEqual(NewZ, Loc.Z, 0.1f))
	{
		SetActorLocation(FVector(Loc.X, Loc.Y, NewZ), false);
	}
}

void AHOAPatrolCart::AnimateCartAndGuard(float DeltaSeconds, bool bChasing, bool bListeningToStory, bool bEatingDonuts)
{
	const float HorizSpeed = HorizontalVelocity.Size2D();
	const float CurrentYawDeg = GetActorRotation().Yaw;
	const float DeltaYawDeg = FMath::FindDeltaAngleDegrees(PrevYawDeg, CurrentYawDeg);
	const float YawRateDegPerSec = DeltaYawDeg / FMath::Max(DeltaSeconds, 0.001f);
	PrevYawDeg = CurrentYawDeg;

	// Spin all 4 wheels & steer front 2 wheels
	if (HorizSpeed > 8.0f)
	{
		// Wheel radius ~28cm; forward (+X) rotation is negative pitch in UE
		const float SpinStepDeg = FMath::RadiansToDegrees((HorizSpeed / 28.0f) * DeltaSeconds);
		for (USceneComponent* SpinPivot : SpinPivots)
		{
			if (SpinPivot)
			{
				SpinPivot->AddLocalRotation(FRotator(-SpinStepDeg, 0.0f, 0.0f));
			}
		}
	}

	const float SteerAngleDeg = FMath::Clamp(YawRateDegPerSec * 0.24f, -26.0f, 26.0f);
	for (USceneComponent* SteerPivot : SteerPivots)
	{
		if (SteerPivot)
		{
			const FRotator Cur = SteerPivot->GetRelativeRotation();
			const float NewYaw = FMath::FInterpTo(Cur.Yaw, SteerAngleDeg, DeltaSeconds, 8.0f);
			SteerPivot->SetRelativeRotation(FRotator(0.0f, NewYaw, 0.0f));
		}
	}

	// Bouncy golf cart chassis & comedic cornering body roll
	if (BodyPivot)
	{
		const float SpeedFactor = FMath::Clamp(HorizSpeed / 800.0f, 0.0f, 1.0f);
		const float BounceZ = FMath::Sin(AnimTime * 13.0f) * SpeedFactor * 3.4f;
		const FVector CurLoc = BodyPivot->GetRelativeLocation();
		BodyPivot->SetRelativeLocation(FVector(CurLoc.X, CurLoc.Y, FMath::FInterpTo(CurLoc.Z, BounceZ, DeltaSeconds, 10.0f)));

		const float TargetRollDeg = FMath::Clamp(-YawRateDegPerSec * 0.08f, -8.5f, 8.5f);
		const FRotator CurRot = BodyPivot->GetRelativeRotation();
		BodyPivot->SetRelativeRotation(FRotator(0.0f, 0.0f, FMath::FInterpTo(CurRot.Roll, TargetRollDeg, DeltaSeconds, 7.0f)));
	}

	// Articulated HOA Security Guard animations
	if (GuardPivot)
	{
		const float SpeedFactor = FMath::Clamp(HorizSpeed / 800.0f, 0.0f, 1.0f);
		const float SeatBounce = FMath::Sin(AnimTime * 13.0f - 0.4f) * SpeedFactor * 4.2f;
		GuardPivot->SetRelativeLocation(FVector(-24.0f, -26.0f, 94.0f + SeatBounce));
	}

	if (GuardHead)
	{
		if (bListeningToStory)
		{
			// Intently nodding along to Pappy's VW flat-four repair story!
			const float NodPitch = FMath::Sin(AnimTime * 5.2f) * 14.0f;
			const float LookYaw = FMath::Sin(AnimTime * 1.4f) * 11.0f;
			GuardHead->SetRelativeRotation(FRotator(NodPitch, LookYaw, 0.0f));
		}
		else if (bEatingDonuts)
		{
			const float MunchPitch = -14.0f + FMath::Sin(AnimTime * 7.5f) * 6.5f;
			const float LookYaw = FMath::Sin(AnimTime * 2.2f) * 9.0f;
			GuardHead->SetRelativeRotation(FRotator(MunchPitch, LookYaw, 0.0f));
		}
		else
		{
			const FRotator Cur = GuardHead->GetRelativeRotation();
			const float TargetYaw = FMath::Clamp(YawRateDegPerSec * 0.22f, -26.0f, 26.0f);
			GuardHead->SetRelativeRotation(FMath::RInterpTo(Cur, FRotator(0.0f, TargetYaw, 0.0f), DeltaSeconds, 6.0f));
		}
	}

	if (GuardRightArm)
	{
		const FRotator Cur = GuardRightArm->GetRelativeRotation();
		if (bChasing)
		{
			// Frantically waving the HOA Citation Clipboard overhead!
			const float WavePitch = 128.0f + FMath::Sin(AnimTime * 12.5f) * 24.0f;
			const float WaveRoll = -20.0f + FMath::Cos(AnimTime * 12.5f) * 14.0f;
			GuardRightArm->SetRelativeRotation(FMath::RInterpTo(Cur, FRotator(WavePitch, 0.0f, WaveRoll), DeltaSeconds, 10.0f));
		}
		else
		{
			GuardRightArm->SetRelativeRotation(FMath::RInterpTo(Cur, FRotator(52.0f, 0.0f, -14.0f), DeltaSeconds, 6.0f));
		}
	}
}

ADonutBoxActor* AHOAPatrolCart::FindNearestDonut() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	ADonutBoxActor* Best = nullptr;
	float BestDist = 2500.0f;
	const FVector MyLoc = GetActorLocation();

	for (TActorIterator<ADonutBoxActor> It(World); It; ++It)
	{
		ADonutBoxActor* Box = *It;
		if (IsValid(Box))
		{
			const float Dist = FVector::Dist2D(MyLoc, Box->GetActorLocation());
			if (Dist < BestDist)
			{
				BestDist = Dist;
				Best = Box;
			}
		}
	}
	return Best;
}

FVector AHOAPatrolCart::GetActivePlayerPosition() const
{
	if (UWorld* World = GetWorld())
	{
		if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
		{
			return PlayerPawn->GetActorLocation();
		}
	}
	return GetActorLocation();
}
