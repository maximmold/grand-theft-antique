#include "Vehicles/VintageVWVehicle.h"

#include "AI/HOAPatrolCart.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Characters/PappyCharacter.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/GTAGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Procedural/GTAMeshHelper.h"
#include "UI/GTAHud.h"
#include "World/GTAInteractables.h"

namespace
{
	void DestroyChildComponentsRecursive(USceneComponent* Parent)
	{
		if (!Parent)
		{
			return;
		}
		TArray<USceneComponent*> Children = Parent->GetAttachChildren();
		for (USceneComponent* Child : Children)
		{
			if (Child)
			{
				DestroyChildComponentsRecursive(Child);
				Child->DestroyComponent();
			}
		}
	}

	struct FVWCameraPreset
	{
		const TCHAR* Name;
		float ArmLength;
		FVector SocketOffset;
		float DefaultPitch;
	};

	const FVWCameraPreset GVWCameraPresets[4] =
	{
		{ TEXT("Chase"),           760.0f,  FVector(0.0f, 0.0f, 55.0f), -16.0f },
		{ TEXT("Close Bumper"),    490.0f,  FVector(0.0f, 0.0f, 40.0f), -12.0f },
		{ TEXT("Wide Scenic"),     1120.0f, FVector(0.0f, 0.0f, 70.0f), -24.0f },
		{ TEXT("Classic Top-Down"),1850.0f, FVector(0.0f, 0.0f,  0.0f), -72.0f }
	};

	struct FVWColorway
	{
		const TCHAR* Label;
		FLinearColor Body;
		FLinearColor Top;
	};

	const FVWColorway GPayNPatinaPalettes[6] =
	{
		{ TEXT("Seafoam Turquoise & Pearl Cream"), FLinearColor(0.15f, 0.56f, 0.56f), FLinearColor(0.96f, 0.94f, 0.86f) },
		{ TEXT("Mango Coral & Ivory White"),       FLinearColor(0.84f, 0.30f, 0.18f), FLinearColor(0.97f, 0.95f, 0.90f) },
		{ TEXT("Dove Blue & Warm Almond"),         FLinearColor(0.20f, 0.39f, 0.64f), FLinearColor(0.94f, 0.91f, 0.83f) },
		{ TEXT("Blue Ridge Sage & Birch Cream"),   FLinearColor(0.28f, 0.49f, 0.33f), FLinearColor(0.95f, 0.93f, 0.85f) },
		{ TEXT("Sunflower Ochre & Vanilla"),       FLinearColor(0.86f, 0.66f, 0.14f), FLinearColor(0.97f, 0.96f, 0.88f) },
		{ TEXT("Bordeaux Velvet & Champagne"),     FLinearColor(0.50f, 0.12f, 0.18f), FLinearColor(0.94f, 0.89f, 0.78f) }
	};
}

AVintageVWVehicle::AVintageVWVehicle()
{
	PrimaryActorTick.bCanEverTick = true;

	// Root collision box with BlockAllDynamic for smooth sweep-based driving
	CollisionBox = CreateDefaultSubobject<UBoxComponent>(TEXT("CollisionBox"));
	CollisionBox->InitBoxExtent(FVector(225.0f, 92.0f, 96.0f));
	CollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionBox->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CollisionBox->SetSimulatePhysics(false);
	RootComponent = CollisionBox;

	// ChassisRoot sits at exact ground contact Z=0
	ChassisRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ChassisRoot"));
	ChassisRoot->SetupAttachment(RootComponent);
	ChassisRoot->SetRelativeLocation(FVector(0.0f, 0.0f, -96.0f));

	BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
	BodyPivot->SetupAttachment(ChassisRoot);

	BodyMeshRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyMeshRoot"));
	BodyMeshRoot->SetupAttachment(BodyPivot);

	CustomMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CustomMeshComp"));
	CustomMeshComp->SetupAttachment(BodyPivot);
	CustomMeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CustomMeshComp->SetVisibility(false);

	DriverVisualPivot = CreateDefaultSubobject<USceneComponent>(TEXT("DriverVisualPivot"));
	DriverVisualPivot->SetupAttachment(BodyPivot);
	DriverVisualPivot->SetVisibility(false, true);

	RoofCargoRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RoofCargoRoot"));
	RoofCargoRoot->SetupAttachment(BodyPivot);
	RoofCargoRoot->SetRelativeLocation(FVector(-10.0f, 0.0f, 198.0f));

	// Independent Front Steer Pivots & 4 Wheel Spin Pivots
	SteerPivotFL = CreateDefaultSubobject<USceneComponent>(TEXT("SteerPivotFL"));
	SteerPivotFL->SetupAttachment(ChassisRoot);
	SpinPivotFL = CreateDefaultSubobject<USceneComponent>(TEXT("SpinPivotFL"));
	SpinPivotFL->SetupAttachment(SteerPivotFL);

	SteerPivotFR = CreateDefaultSubobject<USceneComponent>(TEXT("SteerPivotFR"));
	SteerPivotFR->SetupAttachment(ChassisRoot);
	SpinPivotFR = CreateDefaultSubobject<USceneComponent>(TEXT("SpinPivotFR"));
	SpinPivotFR->SetupAttachment(SteerPivotFR);

	SpinPivotRL = CreateDefaultSubobject<USceneComponent>(TEXT("SpinPivotRL"));
	SpinPivotRL->SetupAttachment(ChassisRoot);

	SpinPivotRR = CreateDefaultSubobject<USceneComponent>(TEXT("SpinPivotRR"));
	SpinPivotRR->SetupAttachment(ChassisRoot);

	// Twin vintage halogen SpotLight headlights
	HeadlightLeft = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightLeft"));
	HeadlightLeft->SetupAttachment(BodyPivot);
	HeadlightLeft->SetLightColor(FLinearColor(1.0f, 0.93f, 0.74f));
	HeadlightLeft->SetIntensity(16000.0f);
	HeadlightLeft->SetAttenuationRadius(3400.0f);
	HeadlightLeft->SetInnerConeAngle(18.0f);
	HeadlightLeft->SetOuterConeAngle(38.0f);
	HeadlightLeft->SetRelativeRotation(FRotator(-6.0f, -2.0f, 0.0f));
	HeadlightLeft->SetVisibility(false);

	HeadlightRight = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightRight"));
	HeadlightRight->SetupAttachment(BodyPivot);
	HeadlightRight->SetLightColor(FLinearColor(1.0f, 0.93f, 0.74f));
	HeadlightRight->SetIntensity(16000.0f);
	HeadlightRight->SetAttenuationRadius(3400.0f);
	HeadlightRight->SetInnerConeAngle(18.0f);
	HeadlightRight->SetOuterConeAngle(38.0f);
	HeadlightRight->SetRelativeRotation(FRotator(-6.0f, 2.0f, 0.0f));
	HeadlightRight->SetVisibility(false);

	// Smooth chase camera with dynamic speed FOV
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 65.0f));
	CameraBoom->TargetArmLength = 760.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 55.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 18.0f;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 8.0f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 6.5f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 62.0f;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
}

void AVintageVWVehicle::BeginPlay()
{
	Super::BeginPlay();

	if (!bVisualsBuilt)
	{
		BuildVisuals();
	}
	SyncRoofRackCargo();
}

void AVintageVWVehicle::InitVehicle(
	const FString& InId,
	const FString& InName,
	bool bInBug,
	bool bInBaja,
	bool bInSamba,
	bool bInWesty,
	const FLinearColor& InBody,
	const FLinearColor& InTop)
{
	VehicleId = InId;
	DisplayName = InName;
	bIsBug = bInBug;
	bIsBaja = bInBaja;
	bIsSamba = bInSamba;
	bIsWesty = bInWesty;
	BodyColor = InBody;
	TopColor = InTop;

	if (HasActorBegunPlay() || GetWorld() != nullptr)
	{
		BuildVisuals();
		SyncRoofRackCargo();
	}
}

void AVintageVWVehicle::BuildVisuals()
{
	bVisualsBuilt = true;

	DestroyChildComponentsRecursive(BodyMeshRoot);
	DestroyChildComponentsRecursive(DriverVisualPivot);
	DestroyChildComponentsRecursive(SpinPivotFL);
	DestroyChildComponentsRecursive(SpinPivotFR);
	DestroyChildComponentsRecursive(SpinPivotRL);
	DestroyChildComponentsRecursive(SpinPivotRR);

	// Configure vehicle geometry dimensions & wheel positions
	float FrontAxleX = 138.0f;
	float RearAxleX = -128.0f;
	float TrackHalfY = 84.0f;

	if (bIsBug)
	{
		CollisionHalfHeight = bIsBaja ? 84.0f : 76.0f;
		WheelRadiusCm = bIsBaja ? 41.0f : 33.0f;
		FrontAxleX = 124.0f;
		RearAxleX = -118.0f;
		TrackHalfY = bIsBaja ? 84.0f : 75.0f;
		CollisionBox->SetBoxExtent(FVector(205.0f, bIsBaja ? 92.0f : 84.0f, CollisionHalfHeight));
		RoofCargoRoot->SetRelativeLocation(FVector(-18.0f, 0.0f, bIsBaja ? 168.0f : 158.0f));
		HeadlightLeft->SetRelativeLocation(FVector(184.0f, -58.0f, bIsBaja ? 82.0f : 72.0f));
		HeadlightRight->SetRelativeLocation(FVector(184.0f, 58.0f, bIsBaja ? 82.0f : 72.0f));
	}
	else
	{
		CollisionHalfHeight = 98.0f;
		WheelRadiusCm = 35.0f;
		FrontAxleX = 136.0f;
		RearAxleX = -128.0f;
		TrackHalfY = 84.0f;
		CollisionBox->SetBoxExtent(FVector(226.0f, 94.0f, CollisionHalfHeight));
		RoofCargoRoot->SetRelativeLocation(FVector(bIsWesty ? -88.0f : -16.0f, 0.0f, bIsWesty ? 202.0f : 198.0f));
		HeadlightLeft->SetRelativeLocation(FVector(222.0f, -58.0f, 68.0f));
		HeadlightRight->SetRelativeLocation(FVector(222.0f, 58.0f, 68.0f));
	}

	ChassisRoot->SetRelativeLocation(FVector(0.0f, 0.0f, -CollisionHalfHeight));

	SteerPivotFL->SetRelativeLocation(FVector(FrontAxleX, -TrackHalfY, WheelRadiusCm));
	SteerPivotFR->SetRelativeLocation(FVector(FrontAxleX,  TrackHalfY, WheelRadiusCm));
	SpinPivotRL->SetRelativeLocation(FVector(RearAxleX,   -TrackHalfY, WheelRadiusCm));
	SpinPivotRR->SetRelativeLocation(FVector(RearAxleX,    TrackHalfY, WheelRadiusCm));

	// Shared dynamic materials
	BodyPaintMat = FGTAMeshHelper::CreateMaterial(this, BodyColor, 0.05f);
	TopPaintMat = FGTAMeshHelper::CreateMaterial(this, TopColor, 0.04f);
	BrakeLightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.65f, 0.04f, 0.03f), 0.25f);
	HeadlightLensMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.94f, 0.72f), 1.8f);

	// Optional Custom StaticMesh override
	if (CustomVehicleMesh)
	{
		CustomMeshComp->SetStaticMesh(CustomVehicleMesh);
		CustomMeshComp->SetVisibility(true);
		BodyMeshRoot->SetVisibility(false, true);
	}
	else
	{
		CustomMeshComp->SetVisibility(false);
		BodyMeshRoot->SetVisibility(true, true);
		if (bIsBug)
		{
			BuildBeetleBody();
		}
		else
		{
			BuildMicrobusBody();
		}
	}

	// Build 4 multi-piece torus whitewall wheels
	BuildWheelMesh(SpinPivotFL, false);
	BuildWheelMesh(SpinPivotFR, true);
	BuildWheelMesh(SpinPivotRL, false);
	BuildWheelMesh(SpinPivotRR, true);

	// Build seated Pappy visible inside the cabin when driving
	const FVector SeatOffset = bIsBug
		? FVector(-14.0f, -26.0f, bIsBaja ? 80.0f : 70.0f)
		: FVector(120.0f, -38.0f, 94.0f);
	BuildSeatedPappyVisual(SeatOffset);
	DriverVisualPivot->SetVisibility(bIsPlayerDriving, true);
}

void AVintageVWVehicle::BuildBeetleBody()
{
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.87f, 0.90f), 0.22f);
	UMaterialInstanceDynamic* TrimDarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.11f, 0.12f, 0.13f));
	UMaterialInstanceDynamic* InteriorMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.31f, 0.21f));
	UMaterialInstanceDynamic* WoodSlatMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.58f, 0.35f, 0.16f));
	UMaterialInstanceDynamic* AmberMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.56f, 0.08f), 0.65f);
	UMaterialInstanceDynamic* EngineSteelMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.45f, 0.47f, 0.50f), 0.10f);

	const float LiftZ = bIsBaja ? 10.0f : 0.0f;

	// 1. Curved lofted Beetle lower hull (rounded hood, beltline, rear engine decklid)
	const TArray<FVector2D> LowerProfile = {
		{ -192.0f, 36.0f + LiftZ },
		{ -174.0f, 24.0f + LiftZ },
		{  176.0f, 24.0f + LiftZ },
		{  198.0f, 36.0f + LiftZ },
		{  186.0f, 62.0f + LiftZ },
		{  142.0f, 80.0f + LiftZ },
		{   76.0f, 88.0f + LiftZ },
		{  -98.0f, 88.0f + LiftZ },
		{ -154.0f, 76.0f + LiftZ },
		{ -188.0f, 54.0f + LiftZ }
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, LowerProfile, 66.0f, 14.0f, FVector::ZeroVector, BodyPaintMat);

	// 2. Iconic arched fastback Beetle roof crown (open window belt so seated Pappy is visible!)
	const TArray<FVector2D> RoofCrownProfile = {
		{ -150.0f,  86.0f + LiftZ },
		{ -116.0f, 118.0f + LiftZ },
		{  -66.0f, 145.0f + LiftZ },
		{  -14.0f, 152.0f + LiftZ },
		{   36.0f, 143.0f + LiftZ },
		{   54.0f, 134.0f + LiftZ },
		{   26.0f, 132.0f + LiftZ },
		{  -62.0f, 133.0f + LiftZ },
		{ -122.0f,  98.0f + LiftZ }
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, RoofCrownProfile, 54.0f, 12.0f, FVector::ZeroVector, TopPaintMat);

	// Windshield A-pillars, B-pillars & rear fastback C-pillars framing the greenhouse
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 52.0f;
		// Raked front A-pillar
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.8f, 60.0f, FVector(58.0f, SY, 113.0f + LiftZ), FRotator(30.0f, 0.0f, Side * -8.0f), TopPaintMat);
		// Mid B-pillar
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.6f, 62.0f, FVector(-22.0f, SY, 118.0f + LiftZ), FRotator(0.0f, 0.0f, Side * -6.0f), TopPaintMat);
		// Rear C-pillar sail
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(34.0f, 6.0f, 44.0f), FVector(-108.0f, SY * 0.94f, 108.0f + LiftZ), FRotator(-38.0f, 0.0f, 0.0f), TopPaintMat);
		// Chrome window sill trim
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(154.0f, 3.0f, 3.0f), FVector(-12.0f, Side * 63.0f, 89.0f + LiftZ), FRotator::ZeroRotator, ChromeMat);
	}
	// Vintage dashboard, tan seats & steering wheel inside the Beetle cabin
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(22.0f, 108.0f, 18.0f), FVector(50.0f, 0.0f, 80.0f + LiftZ), FRotator::ZeroRotator, TopPaintMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(36.0f, 42.0f, 14.0f), FVector(-16.0f, -26.0f, 64.0f + LiftZ), FRotator::ZeroRotator, InteriorMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(12.0f, 42.0f, 46.0f), FVector(-34.0f, -26.0f, 88.0f + LiftZ), FRotator(-12.0f, 0.0f, 0.0f), InteriorMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(36.0f, 42.0f, 14.0f), FVector(-16.0f,  26.0f, 64.0f + LiftZ), FRotator::ZeroRotator, InteriorMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(12.0f, 42.0f, 46.0f), FVector(-34.0f,  26.0f, 88.0f + LiftZ), FRotator(-12.0f, 0.0f, 0.0f), InteriorMat);
	FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 14.5f, 1.8f, 18, 6, FVector(28.0f, -26.0f, 94.0f + LiftZ), FRotator(65.0f, 0.0f, 0.0f), TrimDarkMat);

	// 3. Sweeping teardrop front & rear fenders on left and right sides
	const TArray<FVector2D> FrontFenderProfile = {
		{  56.0f, 24.0f + LiftZ },
		{ 192.0f, 38.0f + LiftZ },
		{ 186.0f, 70.0f + LiftZ },
		{ 142.0f, 82.0f + LiftZ },
		{  92.0f, 76.0f + LiftZ },
		{  58.0f, 48.0f + LiftZ }
	};
	const TArray<FVector2D> RearFenderProfile = {
		{ -188.0f, 36.0f + LiftZ },
		{  -58.0f, 24.0f + LiftZ },
		{  -62.0f, 54.0f + LiftZ },
		{  -98.0f, 80.0f + LiftZ },
		{ -148.0f, 78.0f + LiftZ },
		{ -184.0f, 60.0f + LiftZ }
	};
	const float FenderOffsetY = bIsBaja ? 74.0f : 70.0f;
	for (int32 Side : { -1, 1 })
	{
		FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, FrontFenderProfile, 14.0f, 5.0f, FVector(0.0f, Side * FenderOffsetY, 0.0f), BodyPaintMat);
		FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, RearFenderProfile,  15.0f, 5.0f, FVector(0.0f, Side * FenderOffsetY, 0.0f), BodyPaintMat);
		// Classic running board linking front & rear fenders
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(122.0f, 22.0f, 5.0f), FVector(0.0f, Side * (FenderOffsetY - 2.0f), 25.0f + LiftZ), FRotator::ZeroRotator, TrimDarkMat);
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(122.0f, 2.5f, 2.5f), FVector(0.0f, Side * (FenderOffsetY + 9.0f), 25.0f + LiftZ), FRotator::ZeroRotator, ChromeMat);
	}

	// 4. Bug-eye chrome headlights, front turn signals & rear oval taillights
	for (int32 Side : { -1, 1 })
	{
		const float HY = Side * 58.0f;
		FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 11.5f, 2.4f, 18, 8, FVector(183.0f, HY, 66.0f + LiftZ), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
		FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 10.2f, FVector(181.0f, HY, 66.0f + LiftZ), FVector(0.55f, 1.0f, 1.0f), HeadlightLensMat);
		FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 4.2f, FVector(164.0f, Side * 70.0f, 81.0f + LiftZ), FVector(1.3f, 0.7f, 0.65f), AmberMat);
		// Rear taillights
		FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 7.2f, FVector(-184.0f, Side * 68.0f, 58.0f + LiftZ), FVector(0.55f, 0.80f, 1.35f), BrakeLightMat);
	}

	// Hood chrome trim strip & nose badge
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(110.0f, 3.0f, 2.5f), FVector(134.0f, 0.0f, 82.0f + LiftZ), FRotator(-14.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 7.5f, 1.4f, 16, 6, FVector(191.0f, 0.0f, 56.0f + LiftZ), FRotator(76.0f, 0.0f, 0.0f), ChromeMat);

	// 5. Vintage Beetle chrome & wood-slat roof rack
	const float RackZ = 154.0f + LiftZ;
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 1.8f, 94.0f, FVector(-18.0f, -40.0f, RackZ + 6.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 1.8f, 94.0f, FVector(-18.0f,  40.0f, RackZ + 6.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 1.8f, 80.0f, FVector( 29.0f,   0.0f, RackZ + 6.0f), FRotator(0.0f, 0.0f, 90.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 1.8f, 80.0f, FVector(-65.0f,   0.0f, RackZ + 6.0f), FRotator(0.0f, 0.0f, 90.0f), ChromeMat);
	for (int32 i = 0; i < 5; ++i)
	{
		const float SX = -55.0f + i * 18.5f;
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(8.5f, 76.0f, 2.2f), FVector(SX, 0.0f, RackZ + 1.5f), FRotator::ZeroRotator, WoodSlatMat);
	}

	// 6. Classic chrome bumpers OR Baja Bug tubular pushbar & exposed rear engine cage
	if (bIsBaja)
	{
		// Tubular steel Baja front pushbar + skid plate + rally floodlights
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.6f, 126.0f, FVector(212.0f, 0.0f, 44.0f + LiftZ), FRotator(0.0f, 0.0f, 90.0f), EngineSteelMat);
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.4f, 96.0f,  FVector(216.0f, 0.0f, 64.0f + LiftZ), FRotator(0.0f, 0.0f, 90.0f), EngineSteelMat);
		for (int32 Side : { -1, 1 })
		{
			FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.2f, 34.0f, FVector(204.0f, Side * 44.0f, 54.0f + LiftZ), FRotator(22.0f, 0.0f, 0.0f), EngineSteelMat);
			FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 8.5f, 1.8f, 16, 6, FVector(217.0f, Side * 24.0f, 72.0f + LiftZ), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
			FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 7.6f, FVector(216.0f, Side * 24.0f, 72.0f + LiftZ), FVector(0.55f, 1.0f, 1.0f), HeadlightLensMat);
		}
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(38.0f, 74.0f, 4.0f), FVector(196.0f, 0.0f, 32.0f + LiftZ), FRotator(28.0f, 0.0f, 0.0f), EngineSteelMat);

		// Exposed air-cooled flat-4 Baja rear engine block, fan shroud & tubular rear cage + stinger exhaust
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(42.0f, 64.0f, 36.0f), FVector(-196.0f, 0.0f, 48.0f + LiftZ), FRotator::ZeroRotator, EngineSteelMat);
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 15.0f, 26.0f, FVector(-202.0f, 0.0f, 64.0f + LiftZ), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.5f, 128.0f, FVector(-222.0f, 0.0f, 42.0f + LiftZ), FRotator(0.0f, 0.0f, 90.0f), EngineSteelMat);
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.2f, 108.0f, FVector(-220.0f, 0.0f, 68.0f + LiftZ), FRotator(0.0f, 0.0f, 90.0f), EngineSteelMat);
		FGTAMeshHelper::AddCone(this, BodyMeshRoot, 6.2f, 46.0f, FVector(-226.0f, 0.0f, 66.0f + LiftZ), FRotator(-64.0f, 0.0f, 0.0f), ChromeMat);
	}
	else
	{
		// Classic chrome front & rear bumpers with overrider guards
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(12.0f, 154.0f, 12.0f), FVector(206.0f, 0.0f, 34.0f), FRotator::ZeroRotator, ChromeMat);
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(12.0f, 154.0f, 12.0f), FVector(-202.0f, 0.0f, 34.0f), FRotator::ZeroRotator, ChromeMat);
		for (int32 Side : { -1, 1 })
		{
			FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(8.0f, 7.0f, 24.0f), FVector(210.0f, Side * 42.0f, 38.0f), FRotator::ZeroRotator, ChromeMat);
			FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(8.0f, 7.0f, 24.0f), FVector(-206.0f, Side * 42.0f, 38.0f), FRotator::ZeroRotator, ChromeMat);
			// Twin pea-shooter exhaust pipes
			FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.4f, 24.0f, FVector(-200.0f, Side * 24.0f, 23.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
		}
	}
}

void AVintageVWVehicle::BuildMicrobusBody()
{
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.85f, 0.88f, 0.91f), 0.22f);
	UMaterialInstanceDynamic* TrimDarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.11f, 0.12f, 0.13f));
	UMaterialInstanceDynamic* InteriorMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.45f, 0.34f, 0.23f));
	UMaterialInstanceDynamic* WoodSlatMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.58f, 0.35f, 0.16f));
	UMaterialInstanceDynamic* AmberMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.56f, 0.08f), 0.65f);
	UMaterialInstanceDynamic* SkylightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.66f, 0.78f), 0.30f);
	UMaterialInstanceDynamic* CanvasMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.80f, 0.66f));
	UMaterialInstanceDynamic* RoofWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.97f, 0.96f, 0.93f));

	// 1. Sculpted rounded lower Type 2 Microbus hull
	const TArray<FVector2D> BusLowerProfile = {
		{ -216.0f,  32.0f },
		{  208.0f,  32.0f },
		{  222.0f,  52.0f },
		{  224.0f,  80.0f },
		{  218.0f, 108.0f },
		{ -216.0f, 108.0f },
		{ -222.0f,  72.0f }
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, BusLowerProfile, 86.0f, 14.0f, FVector::ZeroVector, BodyPaintMat);

	// 2. Sculpted rounded Microbus roof cap (above open-framed greenhouse so seated Pappy is clearly visible!)
	const TArray<FVector2D> BusRoofCapProfile = {
		{ -212.0f, 174.0f },
		{  198.0f, 174.0f },
		{  190.0f, 188.0f },
		{  162.0f, 194.0f },
		{ -174.0f, 194.0f },
		{ -204.0f, 186.0f }
	};
	FGTAMeshHelper::AddLoftedProfile(this, BodyMeshRoot, BusRoofCapProfile, 82.0f, 14.0f, FVector::ZeroVector, TopPaintMat);

	// Cabin floor, rear cargo bulkhead, vintage front bench seat, dashboard & steering wheel
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(28.0f, 152.0f, 18.0f), FVector(194.0f, 0.0f, 104.0f), FRotator::ZeroRotator, TopPaintMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(46.0f, 142.0f, 16.0f), FVector(122.0f, 0.0f, 88.0f), FRotator::ZeroRotator, InteriorMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(14.0f, 142.0f, 52.0f), FVector(98.0f, 0.0f, 114.0f), FRotator(-8.0f, 0.0f, 0.0f), InteriorMat);
	FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 16.0f, 2.0f, 18, 6, FVector(168.0f, -38.0f, 118.0f), FRotator(42.0f, 0.0f, 0.0f), TrimDarkMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.4f, 44.0f, FVector(180.0f, -38.0f, 98.0f), FRotator(42.0f, 0.0f, 0.0f), TrimDarkMat);

	// Split-window front windshield center divider & slender corner/side window pillars
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(7.0f, 5.5f, 70.0f), FVector(207.0f, 0.0f, 142.0f), FRotator(14.0f, 0.0f, 0.0f), TopPaintMat);
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 80.0f;
		// Front A-pillar
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(12.0f, 8.0f, 70.0f), FVector(202.0f, SY * 0.96f, 142.0f), FRotator(14.0f, 0.0f, 0.0f), TopPaintMat);
		// Side window pillars
		const float PillarXs[4] = { 92.0f, -4.0f, -106.0f, -206.0f };
		for (float PX : PillarXs)
		{
			FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(11.0f, 7.5f, 68.0f), FVector(PX, SY, 141.0f), FRotator::ZeroRotator, TopPaintMat);
		}
		// Chrome beltline trim & side rear-view mirror
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(430.0f, 3.0f, 3.5f), FVector(0.0f, Side * 87.5f, 108.0f), FRotator::ZeroRotator, ChromeMat);
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 1.3f, 18.0f, FVector(196.0f, Side * 92.0f, 114.0f), FRotator(0.0f, 0.0f, Side * 72.0f), ChromeMat);
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(4.0f, 12.0f, 15.0f), FVector(195.0f, Side * 100.0f, 121.0f), FRotator::ZeroRotator, ChromeMat);
	}
	// Rear pillar frame
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(8.0f, 154.0f, 10.0f), FVector(-212.0f, 0.0f, 172.0f), FRotator::ZeroRotator, TopPaintMat);

	// 3. Classic VW Bus nose V-trim & sculpted Chrome VW Emblem!
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(6.0f, 10.0f, 94.0f), FVector(223.5f, -38.0f, 76.0f), FRotator(0.0f, 0.0f, 38.0f), TopPaintMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(6.0f, 10.0f, 94.0f), FVector(223.5f,  38.0f, 76.0f), FRotator(0.0f, 0.0f, -38.0f), TopPaintMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(6.5f, 3.2f, 96.0f), FVector(225.0f, -38.0f, 76.0f), FRotator(0.0f, 0.0f, 38.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(6.5f, 3.2f, 96.0f), FVector(225.0f,  38.0f, 76.0f), FRotator(0.0f, 0.0f, -38.0f), ChromeMat);
	// Front VW Emblem (chrome ring + V & W bars)
	FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 16.5f, 2.2f, 22, 8, FVector(226.5f, 0.0f, 85.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(3.5f, 3.2f, 16.0f), FVector(227.5f, -4.0f, 89.0f), FRotator(0.0f, 0.0f, 22.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(3.5f, 3.2f, 16.0f), FVector(227.5f,  4.0f, 89.0f), FRotator(0.0f, 0.0f, -22.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(3.5f, 3.2f, 15.0f), FVector(227.5f, -7.0f, 79.0f), FRotator(0.0f, 0.0f, -20.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(3.5f, 3.2f, 15.0f), FVector(227.5f,  7.0f, 79.0f), FRotator(0.0f, 0.0f, 20.0f), ChromeMat);

	// 4. Round headlights, amber turn signals, taillights & chrome bumpers
	for (int32 Side : { -1, 1 })
	{
		FGTAMeshHelper::AddTorus(this, BodyMeshRoot, 13.0f, 2.5f, 20, 8, FVector(223.5f, Side * 58.0f, 66.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
		FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 11.6f, FVector(222.0f, Side * 58.0f, 66.0f), FVector(0.50f, 1.0f, 1.0f), HeadlightLensMat);
		FGTAMeshHelper::AddSphere(this, BodyMeshRoot, 5.2f, FVector(221.0f, Side * 60.0f, 92.0f), FVector(0.65f, 1.0f, 0.85f), AmberMat);
		// Rear vertical taillights
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(6.0f, 10.0f, 24.0f), FVector(-220.0f, Side * 66.0f, 72.0f), FRotator::ZeroRotator, BrakeLightMat);
	}
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(14.0f, 182.0f, 14.0f), FVector(228.0f, 0.0f, 36.0f), FRotator::ZeroRotator, ChromeMat);
	FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(14.0f, 182.0f, 14.0f), FVector(-224.0f, 0.0f, 36.0f), FRotator::ZeroRotator, ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 3.0f, 26.0f, FVector(-220.0f, -34.0f, 24.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);

	// 5. Samba 23-Window panoramic skylights & canvas ragtop sunroof
	if (bIsSamba)
	{
		for (int32 Side : { -1, 1 })
		{
			for (int32 i = 0; i < 4; ++i)
			{
				const float SX = 112.0f - i * 82.0f;
				FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(58.0f, 6.0f, 14.0f), FVector(SX, Side * 74.0f, 184.0f), FRotator(0.0f, 0.0f, Side * 36.0f), SkylightMat);
			}
		}
		// Folded vintage cloth sunroof
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(180.0f, 104.0f, 4.5f), FVector(10.0f, 0.0f, 195.5f), FRotator::ZeroRotator, CanvasMat);
	}

	// 6. Westfalia Camper angled fiberglass pop-top & side patio awning
	if (bIsWesty)
	{
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(216.0f, 136.0f, 34.0f), FVector(48.0f, 0.0f, 212.0f), FRotator(10.0f, 0.0f, 0.0f), CanvasMat);
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(226.0f, 146.0f, 10.0f), FVector(48.0f, 0.0f, 234.0f), FRotator(10.0f, 0.0f, 0.0f), RoofWhiteMat);
		// Rolled camper awning on right (+Y) side
		FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 6.5f, 250.0f, FVector(-10.0f, 84.0f, 182.0f), FRotator(90.0f, 0.0f, 0.0f), CanvasMat);
	}

	// 7. Classic Chrome & Wood-Slat Roof Rack
	const float RackCenterX = bIsWesty ? -118.0f : -16.0f;
	const float RackLenX = bIsWesty ? 128.0f : 230.0f;
	const float RackHalfX = RackLenX * 0.5f;
	const float RackZ = 196.0f;

	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.2f, RackLenX, FVector(RackCenterX, -64.0f, RackZ + 9.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.2f, RackLenX, FVector(RackCenterX,  64.0f, RackZ + 9.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.2f, 128.0f,   FVector(RackCenterX + RackHalfX, 0.0f, RackZ + 9.0f), FRotator(0.0f, 0.0f, 90.0f), ChromeMat);
	FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.2f, 128.0f,   FVector(RackCenterX - RackHalfX, 0.0f, RackZ + 9.0f), FRotator(0.0f, 0.0f, 90.0f), ChromeMat);

	// Stanchion legs clamping rack to drip rail
	for (int32 Side : { -1, 1 })
	{
		for (int32 End : { -1, 1 })
		{
			FGTAMeshHelper::AddCylinder(this, BodyMeshRoot, 2.0f, 14.0f, FVector(RackCenterX + End * (RackHalfX - 14.0f), Side * 68.0f, RackZ + 2.0f), FRotator(0.0f, 0.0f, Side * -12.0f), ChromeMat);
		}
	}

	const int32 NumSlats = bIsWesty ? 4 : 7;
	for (int32 i = 0; i < NumSlats; ++i)
	{
		const float Alpha = (NumSlats > 1) ? static_cast<float>(i) / (NumSlats - 1) : 0.5f;
		const float SX = FMath::Lerp(RackCenterX - RackHalfX + 12.0f, RackCenterX + RackHalfX - 12.0f, Alpha);
		FGTAMeshHelper::AddBox(this, BodyMeshRoot, FVector(11.0f, 122.0f, 2.8f), FVector(SX, 0.0f, RackZ + 2.0f), FRotator::ZeroRotator, WoodSlatMat);
	}
}

void AVintageVWVehicle::BuildWheelMesh(USceneComponent* SpinPivot, bool bIsRightSide)
{
	UMaterialInstanceDynamic* RubberMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.08f, 0.08f, 0.09f));
	UMaterialInstanceDynamic* WhitewallMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.94f, 0.89f));
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.89f, 0.92f), 0.24f);

	const float OutSign = bIsRightSide ? 1.0f : -1.0f;
	const float TireMinor = bIsBaja ? 12.5f : 9.5f;
	const float TireMajor = WheelRadiusCm - TireMinor;

	// Outer rubber tire torus (Roll 90 deg aligns ring into XZ wheel plane around Y axle)
	FGTAMeshHelper::AddTorus(this, SpinPivot, TireMajor, TireMinor, 24, 12, FVector::ZeroVector, FRotator(0.0f, 0.0f, 90.0f), RubberMat);

	// Classic crisp whitewall ring (standard vintage Beetle/Microbus; rugged blackwall on Baja)
	if (!bIsBaja)
	{
		FGTAMeshHelper::AddTorus(this, SpinPivot, TireMajor * 0.78f, 3.6f, 22, 8, FVector(0.0f, OutSign * 7.2f, 0.0f), FRotator(0.0f, 0.0f, 90.0f), WhitewallMat);
	}

	// Painted steel wheel rim
	FGTAMeshHelper::AddCylinder(this, SpinPivot, TireMajor * 0.66f, 16.0f, FVector::ZeroVector, FRotator(0.0f, 0.0f, 90.0f), BodyPaintMat);

	// Iconic domed chrome VW "moon" hubcap
	FGTAMeshHelper::AddSphere(this, SpinPivot, TireMajor * 0.44f, FVector(0.0f, OutSign * 8.5f, 0.0f), FVector(1.0f, 0.45f, 1.0f), ChromeMat);

	// Subtle lug markers so wheel rotation is crisp and unmistakable while rolling
	for (int32 i = 0; i < 5; ++i)
	{
		const float Ang = (static_cast<float>(i) / 5.0f) * TWO_PI;
		const float LugR = TireMajor * 0.52f;
		FGTAMeshHelper::AddSphere(this, SpinPivot, 1.8f, FVector(FMath::Cos(Ang) * LugR, OutSign * 8.6f, FMath::Sin(Ang) * LugR), FVector::OneVector, ChromeMat);
	}
}

void AVintageVWVehicle::BuildSeatedPappyVisual(const FVector& SeatOffset)
{
	UMaterialInstanceDynamic* SkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.80f, 0.60f, 0.48f));
	UMaterialInstanceDynamic* SkinWarmShadowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.72f, 0.51f, 0.40f));
	UMaterialInstanceDynamic* CleanCharcoalMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.21f, 0.23f, 0.26f));
	UMaterialInstanceDynamic* CleanCharcoalRibMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.27f, 0.29f, 0.33f));
	UMaterialInstanceDynamic* UndershirtWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.93f, 0.93f, 0.91f));
	UMaterialInstanceDynamic* HairDarkSaltMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.34f, 0.36f, 0.39f));
	UMaterialInstanceDynamic* HairSilverMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.66f, 0.68f, 0.71f));
	UMaterialInstanceDynamic* WhiteBeardMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.94f, 0.96f));
	UMaterialInstanceDynamic* EyeScleraMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.94f, 0.91f));
	UMaterialInstanceDynamic* EyeIrisMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.43f, 0.52f));
	UMaterialInstanceDynamic* EyePupilMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.04f, 0.05f, 0.07f));
	UMaterialInstanceDynamic* WireFrameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.80f, 0.72f, 0.50f), 0.14f);
	UMaterialInstanceDynamic* SantaRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.74f, 0.08f, 0.10f));
	UMaterialInstanceDynamic* SantaFleeceMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.95f, 0.92f));

	// Clean loose faded charcoal crewneck torso & shoulders
	const TArray<FSculptRing> SeatedTorso = {
		{ SeatOffset + FVector(0.0f, 0.0f,  0.0f), 16.5f, 20.0f, 0.0f, 0.0f, 0.30f, 5.0f, 0.0f },
		{ SeatOffset + FVector(0.5f, 0.0f, 16.0f), 18.2f, 21.8f, 0.0f, 0.0f, 0.40f, 5.0f, 1.0f },
		{ SeatOffset + FVector(0.2f, 0.0f, 32.0f), 16.5f, 22.8f, 0.0f, 0.0f, 0.30f, 4.0f, 2.0f },
		{ SeatOffset + FVector(0.5f, 0.0f, 42.5f),  9.2f, 11.0f, 0.0f, 0.0f, 0.10f, 4.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, DriverVisualPivot, SeatedTorso, 18, FVector::ZeroVector, CleanCharcoalMat, true);
	FGTAMeshHelper::AddTorus(this, DriverVisualPivot, 9.0f, 1.9f, 18, 8, SeatOffset + FVector(0.6f, 0.0f, 42.2f), FRotator(6.0f, 0.0f, 0.0f), CleanCharcoalRibMat);
	FGTAMeshHelper::AddTorus(this, DriverVisualPivot, 7.9f, 1.2f, 16, 6, SeatOffset + FVector(0.8f, 0.0f, 43.2f), FRotator(6.0f, 0.0f, 0.0f), UndershirtWhiteMat);

	// Draped sweatshirt sleeves & hands gripping the vintage steering wheel
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 19.5f;
		const TArray<FSculptRing> ArmRings = {
			{ SeatOffset + FVector( 0.0f, SY,              35.0f), 6.8f, 6.4f,  0.0f, 0.0f, 0.25f, 4.0f, 0.0f },
			{ SeatOffset + FVector(12.0f, Side * 18.0f,    29.5f), 5.8f, 5.5f, 48.0f, 0.0f, 0.30f, 5.0f, 1.0f },
			{ SeatOffset + FVector(25.0f, Side * 14.5f,    26.5f), 4.8f, 4.5f, 72.0f, 0.0f, 0.25f, 5.0f, 2.0f },
			{ SeatOffset + FVector(34.5f, Side * 11.5f,    25.5f), 4.0f, 3.8f, 82.0f, 0.0f, 0.10f, 4.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, DriverVisualPivot, ArmRings, 12, FVector::ZeroVector, CleanCharcoalMat, true);
		FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 3.8f, SeatOffset + FVector(37.5f, Side * 11.0f, 25.5f), FVector(1.1f, 0.9f, 0.85f), SkinMat);
	}

	// Neck & high-res sculpted mid-70s Pappy head (chin at HeadBase.Z + 2.5, eyes at +16.25, crown at +28.0)
	const FVector HeadBase = SeatOffset + FVector(1.0f, 0.0f, 41.0f);
	FGTAMeshHelper::AddCylinder(this, DriverVisualPivot, 5.9f, 9.5f, HeadBase + FVector(0.0f, 0.0f, 3.5f), FRotator::ZeroRotator, SkinWarmShadowMat);
	FGTAMeshHelper::AddSculptedHeadMesh(this, DriverVisualPivot, HeadBase, 1.0f, SkinMat);

	// Recessed living eyes, brows & OPEN brushed-gold wire-frame glasses (no opaque disks!)
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 3.35f;
		FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 1.48f, HeadBase + FVector(9.55f, SY, 16.25f), FVector(0.88f, 1.0f, 0.96f), EyeScleraMat);
		FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 0.82f, HeadBase + FVector(10.42f, SY, 16.25f), FVector(0.60f, 1.0f, 1.0f), EyeIrisMat);
		FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 0.42f, HeadBase + FVector(10.72f, SY, 16.25f), FVector(0.55f, 1.0f, 1.0f), EyePupilMat);

		UProceduralMeshComponent* Rim = FGTAMeshHelper::AddTorus(
			this, DriverVisualPivot, 2.85f, 0.23f, 20, 6,
			HeadBase + FVector(12.65f, Side * 3.65f, 16.20f), FRotator(90.0f, Side * -5.0f, 0.0f), WireFrameMat);
		if (Rim)
		{
			Rim->SetRelativeScale3D(FVector(1.0f, 1.08f, 0.88f));
		}
		FGTAMeshHelper::AddBox(this, DriverVisualPivot, FVector(11.5f, 0.38f, 0.38f), HeadBase + FVector(6.0f, Side * 8.2f, 16.45f), FRotator(0.0f, Side * 12.0f, 0.0f), WireFrameMat);
		FGTAMeshHelper::AddBox(this, DriverVisualPivot, FVector(1.1f, 3.8f, 0.95f), HeadBase + FVector(10.7f, SY, 19.1f), FRotator(0.0f, Side * -6.0f, Side * -6.0f), HairSilverMat);

		// Sweeping white mustache wing
		const TArray<FSculptRing> Wing = {
			{ HeadBase + FVector(11.3f, Side * 0.3f, 9.15f), 1.05f, 1.10f, 0.0f, 0.0f, 0.12f, 4.0f, 0.0f },
			{ HeadBase + FVector(10.7f, Side * 2.6f, 8.45f), 0.98f, 0.92f, 0.0f, 0.0f, 0.12f, 4.0f, 1.2f },
			{ HeadBase + FVector( 9.2f, Side * 4.2f, 7.00f), 0.35f, 0.35f, 0.0f, 0.0f, 0.05f, 4.0f, 2.4f }
		};
		FGTAMeshHelper::AddSculptedTube(this, DriverVisualPivot, Wing, 10, FVector::ZeroVector, WhiteBeardMat, true);
	}
	FGTAMeshHelper::AddBox(this, DriverVisualPivot, FVector(0.45f, 2.0f, 0.38f), HeadBase + FVector(12.8f, 0.0f, 16.8f), FRotator::ZeroRotator, WireFrameMat);

	// Sculpted white goatee & salt-and-pepper side/back hair
	const TArray<FSculptRing> SeatedGoatee = {
		{ HeadBase + FVector(9.65f, 0.0f, 5.4f), 2.0f, 3.1f, 0.0f, 0.0f, 0.18f, 5.0f, 0.0f },
		{ HeadBase + FVector(9.80f, 0.0f, 3.5f), 2.2f, 3.1f, 0.0f, 0.0f, 0.20f, 5.0f, 1.0f },
		{ HeadBase + FVector(8.50f, 0.0f, 1.2f), 1.1f, 1.5f, 0.0f, 0.0f, 0.12f, 4.0f, 2.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, DriverVisualPivot, SeatedGoatee, 12, FVector::ZeroVector, WhiteBeardMat, true);

	for (int32 i = 0; i < 12; ++i)
	{
		const float Ang = FMath::DegreesToRadians(72.0f + (static_cast<float>(i) / 11.0f) * 216.0f);
		UMaterialInstanceDynamic* LockMat = (i % 2 == 0) ? HairDarkSaltMat : HairSilverMat;
		FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 2.4f, HeadBase + FVector(FMath::Cos(Ang) * 10.2f, FMath::Sin(Ang) * 9.5f, 18.2f), FVector(0.95f, 0.95f, 1.45f), LockMat);
	}

	// Draped plush red-and-white Santa hat
	const FVector HatBase = HeadBase + FVector(-1.0f, 0.0f, 22.6f);
	FGTAMeshHelper::AddTorus(this, DriverVisualPivot, 10.2f, 2.45f, 20, 8, HatBase + FVector(0.8f, 0.0f, 0.4f), FRotator(-9.0f, 0.0f, 0.0f), SantaFleeceMat);
	const TArray<FSculptRing> SeatedHatRings = {
		{ HatBase + FVector(  0.6f,  0.0f,  1.2f), 10.1f, 9.5f,  -9.0f,   0.0f, 0.35f, 5.0f, 0.0f },
		{ HatBase + FVector( -1.6f, -0.7f,  8.2f),  8.7f, 8.1f, -20.0f,  -9.0f, 0.60f, 5.0f, 1.5f },
		{ HatBase + FVector( -6.0f, -2.2f, 14.5f),  6.2f, 5.8f, -42.0f, -18.0f, 0.55f, 4.0f, 3.0f },
		{ HatBase + FVector(-12.2f, -4.4f, 17.0f),  3.6f, 3.4f, -72.0f, -21.0f, 0.35f, 4.0f, 4.5f },
		{ HatBase + FVector(-17.8f, -6.5f, 14.5f),  1.2f, 1.1f, -104.0f,-16.0f, 0.10f, 3.0f, 6.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, DriverVisualPivot, SeatedHatRings, 16, FVector::ZeroVector, SantaRedMat, true);
	FGTAMeshHelper::AddSphere(this, DriverVisualPivot, 3.4f, HatBase + FVector(-19.5f, -7.2f, 13.0f), FVector::OneVector, SantaFleeceMat);
}

void AVintageVWVehicle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	EngineTime += DeltaSeconds;
	if (RoofWearCooldown > 0.0f)
	{
		RoofWearCooldown = FMath::Max(0.0f, RoofWearCooldown - DeltaSeconds);
	}
	if (HornCooldown > 0.0f)
	{
		HornCooldown = FMath::Max(0.0f, HornCooldown - DeltaSeconds);
	}

	// Keep driver's cooldowns ticking smoothly while driving
	if (bIsPlayerDriving && DriverPappy)
	{
		if (DriverPappy->DonutCooldown > 0.0f)
		{
			DriverPappy->DonutCooldown = FMath::Max(0.0f, DriverPappy->DonutCooldown - DeltaSeconds);
		}
		if (DriverPappy->FilibusterCooldown > 0.0f)
		{
			DriverPappy->FilibusterCooldown = FMath::Max(0.0f, DriverPappy->FilibusterCooldown - DeltaSeconds);
		}
		DriverPappy->SetActorLocation(GetActorLocation(), false, nullptr, ETeleportType::TeleportPhysics);
	}

	UpdateDrivingAndSuspension(DeltaSeconds);

	if (bIsPlayerDriving)
	{
		SyncRoofRackCargo();
		UpdateCamera(DeltaSeconds, false);
		PollMenuShortcutKeys();
	}
}

void AVintageVWVehicle::UpdateDrivingAndSuspension(float DeltaSeconds)
{
	const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.05f);
	AGTAGameState* GS = GetGTAGameState();

	const int32 WrenchLvl = GS ? GS->StatAirCooledWrenching : 1;
	const float WrenchMult = 1.0f + static_cast<float>(WrenchLvl - 1) * 0.09f;

	const float BaseMaxFwd = bIsBaja ? 2250.0f : (bIsBug ? 2100.0f : 1850.0f);
	const float MaxFwdSpeed = BaseMaxFwd * WrenchMult;
	const float MaxRevSpeed = -680.0f;
	const float AccelRate = (bIsBug ? 1320.0f : 1080.0f) * WrenchMult;
	const float BrakeRate = 2200.0f;
	const float CoastDrag = 520.0f;

	const float EffThrottle = bIsPlayerDriving ? ThrottleInput : 0.0f;
	const float EffSteer = bIsPlayerDriving ? SteerInput : 0.0f;

	bool bIsBraking = false;
	const float PrevSpeed = CurrentSpeedCm;

	if (EffThrottle > 0.05f)
	{
		if (CurrentSpeedCm < -20.0f)
		{
			CurrentSpeedCm = FMath::Min(0.0f, CurrentSpeedCm + BrakeRate * SafeDt);
			bIsBraking = true;
		}
		else
		{
			CurrentSpeedCm = FMath::Min(MaxFwdSpeed, CurrentSpeedCm + EffThrottle * AccelRate * SafeDt);
		}
	}
	else if (EffThrottle < -0.05f)
	{
		if (CurrentSpeedCm > 20.0f)
		{
			CurrentSpeedCm = FMath::Max(0.0f, CurrentSpeedCm - BrakeRate * SafeDt);
			bIsBraking = true;
		}
		else
		{
			CurrentSpeedCm = FMath::Max(MaxRevSpeed, CurrentSpeedCm + EffThrottle * AccelRate * 0.72f * SafeDt);
			bIsBraking = true;
		}
	}
	else
	{
		if (FMath::Abs(CurrentSpeedCm) <= CoastDrag * SafeDt)
		{
			CurrentSpeedCm = 0.0f;
		}
		else
		{
			CurrentSpeedCm -= FMath::Sign(CurrentSpeedCm) * CoastDrag * SafeDt;
		}
	}

	// Update dynamic brake light glow
	if (BrakeLightMat)
	{
		const FLinearColor BrakeCol = bIsBraking
			? FLinearColor(3.6f, 0.14f, 0.08f, 1.0f)
			: FLinearColor(0.80f, 0.05f, 0.04f, 1.0f);
		BrakeLightMat->SetVectorParameterValue(TEXT("Color"), BrakeCol);
	}

	// Smooth front wheel steering & speed-sensitive yaw turning
	const float TargetSteerDeg = EffSteer * 34.0f;
	SteerAngleDeg = FMath::FInterpTo(SteerAngleDeg, TargetSteerDeg, SafeDt, 10.0f);
	SteerPivotFL->SetRelativeRotation(FRotator(0.0f, SteerAngleDeg, 0.0f));
	SteerPivotFR->SetRelativeRotation(FRotator(0.0f, SteerAngleDeg, 0.0f));

	const float AbsSpeed = FMath::Abs(CurrentSpeedCm);
	if (AbsSpeed > 15.0f)
	{
		const float TurnAuthority = FMath::Clamp(AbsSpeed / 420.0f, 0.0f, 1.0f) * FMath::Lerp(1.0f, 0.68f, FMath::Clamp(AbsSpeed / MaxFwdSpeed, 0.0f, 1.0f));
		const float BaseTurnRate = bIsBug ? 105.0f : 92.0f;
		const float DirSign = (CurrentSpeedCm >= 0.0f) ? 1.0f : -1.0f;
		const float DeltaYaw = (SteerAngleDeg / 34.0f) * BaseTurnRate * TurnAuthority * DirSign * SafeDt;
		AddActorWorldRotation(FRotator(0.0f, DeltaYaw, 0.0f), false);
	}

	// Sweep-based forward movement with wall sliding (never clips through buildings!)
	if (AbsSpeed > 1.0f)
	{
		FVector MoveDelta = GetActorForwardVector() * CurrentSpeedCm * SafeDt;
		MoveDelta.Z = 0.0f;

		FHitResult MoveHit;
		AddActorWorldOffset(MoveDelta, true, &MoveHit);

		if (MoveHit.bBlockingHit)
		{
			const float ImpactDot = FMath::Abs(FVector::DotProduct(GetActorForwardVector(), MoveHit.ImpactNormal));
			const float Remaining = 1.0f - MoveHit.Time;
			if (Remaining > 0.01f)
			{
				FVector SlideDelta = FVector::VectorPlaneProject(MoveDelta * Remaining, MoveHit.ImpactNormal);
				SlideDelta.Z = 0.0f;
				AddActorWorldOffset(SlideDelta, true);
			}

			if (AbsSpeed > 420.0f && ImpactDot > 0.35f)
			{
				SuspVelZ += 72.0f * ImpactDot;
				if (GS && GS->UnbankedLoot.Num() > 0 && RoofWearCooldown <= 0.0f)
				{
					const float StrapMitigation = 1.0f / (1.0f + static_cast<float>(GS->StatLiftAndStrap - 1) * 0.35f);
					GS->ApplyRoofRackWear(0.055f * ImpactDot * StrapMitigation);
					RoofWearCooldown = 1.4f;
				}
			}
			CurrentSpeedCm *= FMath::Clamp(1.0f - ImpactDot * 0.62f, 0.20f, 0.92f);
		}
	}

	// Ground snap line trace & gentle hill slope alignment
	if (UWorld* World = GetWorld())
	{
		const FVector CurLoc = GetActorLocation();
		const FVector TraceStart = CurLoc + FVector(0.0f, 0.0f, 150.0f);
		const FVector TraceEnd = CurLoc - FVector(0.0f, 0.0f, 260.0f);
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		if (DriverPappy)
		{
			Params.AddIgnoredActor(DriverPappy);
		}

		FHitResult GroundHit;
		if (World->LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECC_Visibility, Params))
		{
			const float TargetZ = GroundHit.ImpactPoint.Z + CollisionHalfHeight;
			const float NewZ = FMath::FInterpTo(CurLoc.Z, TargetZ, SafeDt, 18.0f);
			if (FMath::Abs(NewZ - CurLoc.Z) > 0.05f)
			{
				SetActorLocation(FVector(CurLoc.X, CurLoc.Y, NewZ), false);
			}

			// Conform gently to hill slope normals
			const FVector Fwd = GetActorForwardVector();
			const FVector Right = GetActorRightVector();
			const float SlopePitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(-FVector::DotProduct(Fwd, GroundHit.ImpactNormal), -0.4f, 0.4f))), -18.0f, 18.0f);
			const float SlopeRoll = FMath::Clamp(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(Right, GroundHit.ImpactNormal), -0.4f, 0.4f))), -16.0f, 16.0f);

			FRotator CurRot = GetActorRotation();
			CurRot.Pitch = FMath::FInterpTo(CurRot.Pitch, SlopePitch, SafeDt, 8.0f);
			CurRot.Roll = FMath::FInterpTo(CurRot.Roll, SlopeRoll, SafeDt, 8.0f);
			SetActorRotation(CurRot);
		}
	}

	// Spin all 4 wheels smoothly matching travel distance
	if (WheelRadiusCm > 1.0f)
	{
		const float DeltaSpinDeg = FMath::RadiansToDegrees((CurrentSpeedCm * SafeDt) / WheelRadiusCm);
		WheelSpinDeg = FMath::Fmod(WheelSpinDeg + DeltaSpinDeg, 360.0f);
		const FRotator SpinRot(-WheelSpinDeg, 0.0f, 0.0f);
		SpinPivotFL->SetRelativeRotation(SpinRot);
		SpinPivotFR->SetRelativeRotation(SpinRot);
		SpinPivotRL->SetRelativeRotation(SpinRot);
		SpinPivotRR->SetRelativeRotation(SpinRot);
	}

	// Torsion-bar spring-damper suspension bounce + cornering roll + acceleration squat/dive + air-cooled engine thrum
	const float LongAccel = (CurrentSpeedCm - PrevSpeed) / SafeDt;
	const float SpeedNorm = FMath::Clamp(AbsSpeed / MaxFwdSpeed, 0.0f, 1.0f);
	const float RoadRipple = (AbsSpeed > 40.0f) ? FMath::Sin(EngineTime * (12.0f + SpeedNorm * 16.0f)) * 18.0f * SpeedNorm : 0.0f;

	const float SpringK = bIsBaja ? 58.0f : 72.0f;
	const float DampC = 8.5f;
	SuspVelZ += ((-SuspOffsetZ * SpringK - SuspVelZ * DampC) + RoadRipple) * SafeDt;
	SuspOffsetZ = FMath::Clamp(SuspOffsetZ + SuspVelZ * SafeDt, -14.0f, 16.0f);

	const float RollScale = bIsBug ? 5.8f : 8.2f;
	const float TargetBodyRoll = -(SteerAngleDeg / 34.0f) * SpeedNorm * RollScale * (CurrentSpeedCm >= 0.0f ? 1.0f : -1.0f);
	const float TargetBodyPitch = FMath::Clamp(LongAccel * 0.0026f, -5.5f, 5.5f);

	BodyRollDeg = FMath::FInterpTo(BodyRollDeg, TargetBodyRoll, SafeDt, 7.5f);
	BodyPitchDeg = FMath::FInterpTo(BodyPitchDeg, TargetBodyPitch, SafeDt, 8.0f);

	const float IdleThrumZ = bIsPlayerDriving ? FMath::Sin(EngineTime * 42.0f) * 0.45f : 0.0f;
	const float IdleThrumRoll = bIsPlayerDriving ? FMath::Cos(EngineTime * 21.0f) * 0.18f : 0.0f;

	BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, SuspOffsetZ + IdleThrumZ));
	BodyPivot->SetRelativeRotation(FRotator(BodyPitchDeg, 0.0f, BodyRollDeg + IdleThrumRoll));

	// Roof-rack cargo wobble & hard-cornering wear
	const float LatG = FMath::Abs(SteerAngleDeg / 34.0f) * SpeedNorm;
	CargoWobbleRoll = FMath::FInterpTo(CargoWobbleRoll, BodyRollDeg * 1.9f + FMath::Sin(EngineTime * 9.0f) * LatG * 3.5f, SafeDt, 6.0f);
	CargoWobblePitch = FMath::FInterpTo(CargoWobblePitch, BodyPitchDeg * 1.4f, SafeDt, 6.0f);
	RoofCargoRoot->SetRelativeRotation(FRotator(CargoWobblePitch, 0.0f, CargoWobbleRoll));

	if (bIsPlayerDriving && GS && GS->UnbankedLoot.Num() > 0 && LatG > 0.72f && RoofWearCooldown <= 0.0f)
	{
		const float StrapMitigation = 1.0f / (1.0f + static_cast<float>(GS->StatLiftAndStrap - 1) * 0.35f);
		GS->ApplyRoofRackWear(0.018f * SafeDt * StrapMitigation);
	}
}

void AVintageVWVehicle::UpdateCamera(float DeltaSeconds, bool bSnapPitch)
{
	const FVWCameraPreset& Preset = GVWCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)];
	const float TargetArm = FMath::Clamp(Preset.ArmLength + CameraZoomOffset, 300.0f, 2400.0f);

	CameraBoom->TargetArmLength = bSnapPitch
		? TargetArm
		: FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, DeltaSeconds, 7.0f);
	CameraBoom->SocketOffset = bSnapPitch
		? Preset.SocketOffset
		: FMath::VInterpTo(CameraBoom->SocketOffset, Preset.SocketOffset, DeltaSeconds, 7.0f);

	// Dynamic speed FOV: 62 deg stopped -> 74 deg at highway cruise
	const float SpeedRatio = FMath::Clamp(FMath::Abs(CurrentSpeedCm) / 2100.0f, 0.0f, 1.0f);
	const float TargetFOV = FMath::Lerp(62.0f, 74.0f, SpeedRatio);
	FollowCamera->FieldOfView = FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, 5.5f);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (bSnapPitch)
		{
			FRotator CtrlRot = PC->GetControlRotation();
			CtrlRot.Pitch = Preset.DefaultPitch;
			PC->SetControlRotation(CtrlRot);
		}
		else
		{
			TimeSinceMouseLook += DeltaSeconds;
			// Gentle GTA auto-follow behind the VW while driving forward when mouse is idle
			if (TimeSinceMouseLook > 2.2f && CurrentSpeedCm > 180.0f && CameraModeIndex != 3)
			{
				const FRotator CurCtrl = PC->GetControlRotation();
				const FRotator DesiredCtrl(Preset.DefaultPitch, GetActorRotation().Yaw, 0.0f);
				PC->SetControlRotation(FMath::RInterpTo(CurCtrl, DesiredCtrl, DeltaSeconds, 2.2f));
			}
		}
	}
}

void AVintageVWVehicle::SyncRoofRackCargo()
{
	const AGTAGameState* GS = GetGTAGameState();
	const int32 Count = GS ? GS->UnbankedLoot.Num() : 0;

	FString Sig;
	if (GS)
	{
		for (const FAntiqueItemData& Item : GS->UnbankedLoot)
		{
			Sig += Item.AntiqueId + TEXT(";");
		}
	}

	if (Count == CachedLootCount && Sig == CachedLootSig)
	{
		return;
	}

	CachedLootCount = Count;
	CachedLootSig = Sig;

	DestroyChildComponentsRecursive(RoofCargoRoot);

	if (!GS || Count == 0)
	{
		return;
	}

	UMaterialInstanceDynamic* StrapMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.42f, 0.08f));
	const int32 MaxDisplay = FMath::Min(Count, 3);
	const float SpacingX = bIsBug ? 34.0f : 56.0f;

	for (int32 i = 0; i < MaxDisplay; ++i)
	{
		const float OffsetX = (MaxDisplay == 1) ? 0.0f : ((static_cast<float>(i) - (MaxDisplay - 1) * 0.5f) * SpacingX);
		USceneComponent* SlotRoot = NewObject<USceneComponent>(this, MakeUniqueObjectName(this, USceneComponent::StaticClass(), TEXT("RoofLootSlot")));
		SlotRoot->SetRelativeLocation(FVector(OffsetX, 0.0f, 0.0f));
		SlotRoot->SetupAttachment(RoofCargoRoot);
		SlotRoot->RegisterComponent();

		const float PropScale = bIsBug ? 0.44f : 0.55f;
		FGTAMeshHelper::BuildAntiqueVisual(this, SlotRoot, GS->UnbankedLoot[i].AntiqueId, PropScale);

		// Orange cargo bungee strap visual holding antique onto the roof rack
		FGTAMeshHelper::AddBox(this, SlotRoot, FVector(4.0f, bIsBug ? 72.0f : 112.0f, 2.6f), FVector(0.0f, 0.0f, 18.0f), FRotator::ZeroRotator, StrapMat);
	}
}

void AVintageVWVehicle::EnterDriverSeat(APappyCharacter* Pappy)
{
	DriverPappy = Pappy;
	bIsPlayerDriving = true;
	ThrottleInput = 0.0f;
	SteerInput = 0.0f;
	TimeSinceMouseLook = 0.0f;

	DriverVisualPivot->SetVisibility(true, true);
	HeadlightLeft->SetVisibility(true);
	HeadlightRight->SetVisibility(true);
	SyncRoofRackCargo();

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->Possess(this);
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->ViewPitchMin = -78.0f;
				PC->PlayerCameraManager->ViewPitchMax = 20.0f;
			}
			const FVWCameraPreset& Preset = GVWCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)];
			PC->SetControlRotation(FRotator(Preset.DefaultPitch, GetActorRotation().Yaw, 0.0f));
		}
	}

	UpdateCamera(1.0f, true);

	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->ShowToast(DisplayName,
			TEXT("[W/S] Drive  [A/D] Steer  [H/Space] Horn  [Tab] Radio  [Q] Donuts  [E] Exit"), 4.2f);
		GS->BroadcastShoutout(TEXT("VW Dash Radio"), GS->GetCurrentRadioLabel());
	}
}

void AVintageVWVehicle::ExitDriverSeat()
{
	if (!bIsPlayerDriving)
	{
		return;
	}

	bIsPlayerDriving = false;
	ThrottleInput = 0.0f;
	SteerInput = 0.0f;

	DriverVisualPivot->SetVisibility(false, true);
	HeadlightLeft->SetVisibility(false);
	HeadlightRight->SetVisibility(false);

	const float SideDist = (bIsBug ? 165.0f : 180.0f);
	FVector ExitLoc = GetActorLocation() - GetActorRightVector() * SideDist + FVector(0.0f, 0.0f, 20.0f);

	if (UWorld* World = GetWorld())
	{
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(this);
		if (DriverPappy)
		{
			Params.AddIgnoredActor(DriverPappy);
		}

		// If driver's left side is blocked by a wall, exit on the passenger right side
		FHitResult SideHit;
		if (World->LineTraceSingleByChannel(SideHit, GetActorLocation(), ExitLoc, ECC_Visibility, Params))
		{
			ExitLoc = GetActorLocation() + GetActorRightVector() * SideDist + FVector(0.0f, 0.0f, 20.0f);
		}

		// Snap exit spot cleanly onto ground
		FHitResult GroundHit;
		if (World->LineTraceSingleByChannel(GroundHit, ExitLoc + FVector(0.0f, 0.0f, 140.0f), ExitLoc - FVector(0.0f, 0.0f, 260.0f), ECC_Visibility, Params))
		{
			ExitLoc = GroundHit.ImpactPoint + FVector(0.0f, 0.0f, 92.0f);
		}
	}

	APappyCharacter* ExitingPappy = DriverPappy;
	DriverPappy = nullptr;
	if (ExitingPappy)
	{
		ExitingPappy->ReturnToOnFoot(ExitLoc);
	}
}

void AVintageVWVehicle::ApplyPayNPatinaRespray()
{
	ResprayPaletteIndex = (ResprayPaletteIndex + 1) % 6;
	const FVWColorway& Palette = GPayNPatinaPalettes[ResprayPaletteIndex];

	BodyColor = Palette.Body;
	TopColor = Palette.Top;

	if (BodyPaintMat)
	{
		const FLinearColor HDRBody(BodyColor.R * 1.05f, BodyColor.G * 1.05f, BodyColor.B * 1.05f, 1.0f);
		BodyPaintMat->SetVectorParameterValue(TEXT("Color"), HDRBody);
	}
	if (TopPaintMat)
	{
		const FLinearColor HDRTop(TopColor.R * 1.04f, TopColor.G * 1.04f, TopColor.B * 1.04f, 1.0f);
		TopPaintMat->SetVectorParameterValue(TEXT("Color"), HDRTop);
	}

	SuspVelZ += 45.0f;

	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->ShowToast(TEXT("PAY 'N' PATINA RESPRAY!"),
			FString::Printf(TEXT("%s freshly sprayed in %s!"), *DisplayName, Palette.Label));
	}
}

int32 AVintageVWVehicle::GetSpeedMPH() const
{
	// 1 cm/s = 0.0223694 mph
	return FMath::RoundToInt(FMath::Abs(CurrentSpeedCm) * 0.0223694f);
}

void AVintageVWVehicle::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent)
	{
		return;
	}

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AVintageVWVehicle::InputThrottle);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AVintageVWVehicle::InputSteer);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AVintageVWVehicle::InputTurnCamera);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AVintageVWVehicle::InputLookUpCamera);
	PlayerInputComponent->BindAxis(TEXT("Zoom"), this, &AVintageVWVehicle::InputZoomCamera);

	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &AVintageVWVehicle::HandleExitVehicle);
	PlayerInputComponent->BindAction(TEXT("Horn"), IE_Pressed, this, &AVintageVWVehicle::HandleHorn);
	PlayerInputComponent->BindAction(TEXT("RadioNext"), IE_Pressed, this, &AVintageVWVehicle::HandleRadioNext);
	PlayerInputComponent->BindAction(TEXT("DeployDonuts"), IE_Pressed, this, &AVintageVWVehicle::HandleDeployDonuts);
	PlayerInputComponent->BindAction(TEXT("ChillTea"), IE_Pressed, this, &AVintageVWVehicle::HandleChillTea);
	PlayerInputComponent->BindAction(TEXT("ToggleMenu"), IE_Pressed, this, &AVintageVWVehicle::HandleToggleMenu);
	PlayerInputComponent->BindAction(TEXT("CycleCamera"), IE_Pressed, this, &AVintageVWVehicle::HandleCycleCamera);
	PlayerInputComponent->BindAction(TEXT("AcceptTitle"), IE_Pressed, this, &AVintageVWVehicle::HandleAcceptTitle);
}

void AVintageVWVehicle::InputThrottle(float Value)
{
	if (const AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			ThrottleInput = 0.0f;
			return;
		}
	}
	ThrottleInput = FMath::Clamp(Value, -1.0f, 1.0f);
}

void AVintageVWVehicle::InputSteer(float Value)
{
	if (const AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			SteerInput = 0.0f;
			return;
		}
	}
	SteerInput = FMath::Clamp(Value, -1.0f, 1.0f);
}

void AVintageVWVehicle::InputTurnCamera(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		TimeSinceMouseLook = 0.0f;
		AddControllerYawInput(Value * 0.85f);
	}
}

void AVintageVWVehicle::InputLookUpCamera(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		TimeSinceMouseLook = 0.0f;
		AddControllerPitchInput(Value * 0.75f);
	}
}

void AVintageVWVehicle::InputZoomCamera(float Value)
{
	if (!FMath::IsNearlyZero(Value))
	{
		CameraZoomOffset = FMath::Clamp(CameraZoomOffset - Value * 65.0f, -260.0f, 650.0f);
	}
}

void AVintageVWVehicle::HandleExitVehicle()
{
	if (AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			HUD->DismissTitleScreen();
			return;
		}
	}
	ExitDriverSeat();
}

void AVintageVWVehicle::HandleHorn()
{
	if (HornCooldown > 0.0f)
	{
		return;
	}
	HornCooldown = 0.9f;
	SuspVelZ += 36.0f;

	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->BroadcastShoutout(TEXT("VW Horn"), TEXT("MEEP-MEEP! Comin' through, neighbors—classic air-cooled courtesy!"));
	}
}

void AVintageVWVehicle::HandleRadioNext()
{
	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->CycleRadioStation();
	}
}

void AVintageVWVehicle::HandleDeployDonuts()
{
	AGTAGameState* GS = GetGTAGameState();
	if (DriverPappy && DriverPappy->DonutCooldown > 0.0f)
	{
		if (GS)
		{
			GS->ShowToast(TEXT("Donut Box Recharging"),
				FString::Printf(TEXT("Fresh glazed batch ready in %.0fs!"), FMath::CeilToFloat(DriverPappy->DonutCooldown)), 2.0f);
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (DriverPappy)
	{
		const float CharmCut = GS ? static_cast<float>(GS->StatDadCharm - 1) * 1.2f : 0.0f;
		DriverPappy->DonutCooldown = FMath::Max(7.0f, 14.0f - CharmCut);
	}

	FVector SpawnLoc = GetActorLocation() - GetActorForwardVector() * 270.0f;
	FHitResult GroundHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (World->LineTraceSingleByChannel(GroundHit, SpawnLoc + FVector(0.0f, 0.0f, 120.0f), SpawnLoc - FVector(0.0f, 0.0f, 240.0f), ECC_Visibility, Params))
	{
		SpawnLoc = GroundHit.ImpactPoint + FVector(0.0f, 0.0f, 8.0f);
	}
	else
	{
		SpawnLoc.Z -= CollisionHalfHeight;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ADonutBoxActor>(ADonutBoxActor::StaticClass(), SpawnLoc, GetActorRotation(), SpawnParams);

	if (GS)
	{
		GS->BroadcastShoutout(TEXT("Pappy"), TEXT("Tossing a courtesy dozen out the wing window—enjoy, HOA!"));
		GS->ShowToast(TEXT("ROADWAY DONUT BOX DEPLOYED!"), TEXT("Trailing HOA Patrol Carts will pull over for a snack!"));
	}
}

void AVintageVWVehicle::HandleChillTea()
{
	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->DrinkChillTea();
	}
}

void AVintageVWVehicle::HandleToggleMenu()
{
	if (AGTAHud* HUD = GetGTAHud())
	{
		HUD->ToggleShopMenu();
	}
}

void AVintageVWVehicle::HandleCycleCamera()
{
	CameraModeIndex = (CameraModeIndex + 1) % 4;
	CameraZoomOffset = 0.0f;
	UpdateCamera(1.0f, true);

	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->ShowToast(TEXT("VEHICLE CAMERA"),
			FString::Printf(TEXT("Switched to %s View"), GVWCameraPresets[CameraModeIndex].Name), 2.0f);
	}
}

void AVintageVWVehicle::HandleAcceptTitle()
{
	if (AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			HUD->DismissTitleScreen();
		}
	}
}

void AVintageVWVehicle::PollMenuShortcutKeys()
{
	AGTAHud* HUD = GetGTAHud();
	if (!HUD || !HUD->bShopMenuOpen)
	{
		return;
	}
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		return;
	}

	static const FKey DigitKeys[9] = {
		EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five,
		EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine
	};
	static const FKey NumPadKeys[9] = {
		EKeys::NumPadOne, EKeys::NumPadTwo, EKeys::NumPadThree, EKeys::NumPadFour, EKeys::NumPadFive,
		EKeys::NumPadSix, EKeys::NumPadSeven, EKeys::NumPadEight, EKeys::NumPadNine
	};

	for (int32 i = 0; i < 9; ++i)
	{
		if (PC->WasInputKeyJustPressed(DigitKeys[i]) || PC->WasInputKeyJustPressed(NumPadKeys[i]))
		{
			HUD->HandleMenuShortcut(i + 1);
			break;
		}
	}
}

AGTAGameState* AVintageVWVehicle::GetGTAGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<AGTAGameState>() : nullptr;
}

AGTAHud* AVintageVWVehicle::GetGTAHud() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		const UWorld* World = GetWorld();
		PC = World ? World->GetFirstPlayerController() : nullptr;
	}
	return PC ? Cast<AGTAHud>(PC->GetHUD()) : nullptr;
}
