#include "Characters/PappyCharacter.h"

#include "AI/HOAPatrolCart.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/GTAGameState.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Procedural/GTAMeshHelper.h"
#include "UI/GTAHud.h"
#include "Vehicles/VintageVWVehicle.h"
#include "World/GTAInteractables.h"

namespace
{
	void DestroyAttachedChildrenRecursive(USceneComponent* Parent)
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
				DestroyAttachedChildrenRecursive(Child);
				Child->DestroyComponent();
			}
		}
	}

	struct FCameraPreset
	{
		const TCHAR* Name;
		float ArmLength;
		FVector SocketOffset;
		float DefaultPitch;
	};

	const FCameraPreset GPappyCameraPresets[4] =
	{
		{ TEXT("Standard"),        640.0f,  FVector(0.0f,  0.0f, 20.0f), -22.0f },
		{ TEXT("Over-Shoulder"),   320.0f,  FVector(0.0f, 65.0f, 35.0f), -14.0f },
		{ TEXT("Wide Scenic"),     980.0f,  FVector(0.0f,  0.0f, 35.0f), -28.0f },
		{ TEXT("Classic Top-Down"),1650.0f, FVector(0.0f,  0.0f,  0.0f), -72.0f }
	};
}

APappyCharacter::APappyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);

	// GTA-style third-person rotation decoupled from camera yaw
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = true;
		MoveComp->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		MoveComp->MaxWalkSpeed = 420.0f;
		MoveComp->BrakingDecelerationWalking = 1800.0f;
		MoveComp->GroundFriction = 8.0f;
		MoveComp->MaxStepHeight = 45.0f;
		MoveComp->SetWalkableFloorAngle(52.0f);
	}

	// Smooth third-person spring arm + follow camera
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->SetRelativeLocation(FVector(0.0f, 0.0f, 56.0f));
	CameraBoom->TargetArmLength = 640.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 20.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 14.0f;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 9.0f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 12.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->FieldOfView = 64.0f;

	// Articulated Procedural Pappy Rig Pivots (Z=0 in ProceduralRigRoot is ground level)
	ProceduralRigRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ProceduralRigRoot"));
	ProceduralRigRoot->SetupAttachment(RootComponent);
	ProceduralRigRoot->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));

	HipsPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HipsPivot"));
	HipsPivot->SetupAttachment(ProceduralRigRoot);
	HipsPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 88.0f));

	SpinePivot = CreateDefaultSubobject<USceneComponent>(TEXT("SpinePivot"));
	SpinePivot->SetupAttachment(HipsPivot);
	SpinePivot->SetRelativeLocation(FVector(0.0f, 0.0f, 6.0f));

	HeadPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HeadPivot"));
	HeadPivot->SetupAttachment(SpinePivot);
	HeadPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 52.0f));

	SantaHatPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SantaHatPivot"));
	SantaHatPivot->SetupAttachment(HeadPivot);
	SantaHatPivot->SetRelativeLocation(FVector(-2.0f, 0.0f, 22.0f));

	PomPomPivot = CreateDefaultSubobject<USceneComponent>(TEXT("PomPomPivot"));
	PomPomPivot->SetupAttachment(SantaHatPivot);
	PomPomPivot->SetRelativeLocation(FVector(-16.0f, -6.0f, 16.0f));

	CarryAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CarryAnchor"));
	CarryAnchor->SetupAttachment(SpinePivot);
	CarryAnchor->SetRelativeLocation(FVector(34.0f, 0.0f, 20.0f));

	LeftShoulderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftShoulderPivot"));
	LeftShoulderPivot->SetupAttachment(SpinePivot);
	LeftShoulderPivot->SetRelativeLocation(FVector(0.0f, -22.5f, 42.0f));

	LeftElbowPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftElbowPivot"));
	LeftElbowPivot->SetupAttachment(LeftShoulderPivot);
	LeftElbowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -27.0f));

	RightShoulderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightShoulderPivot"));
	RightShoulderPivot->SetupAttachment(SpinePivot);
	RightShoulderPivot->SetRelativeLocation(FVector(0.0f, 22.5f, 42.0f));

	RightElbowPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightElbowPivot"));
	RightElbowPivot->SetupAttachment(RightShoulderPivot);
	RightElbowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -27.0f));

	CaveLanternProp = CreateDefaultSubobject<USceneComponent>(TEXT("CaveLanternProp"));
	CaveLanternProp->SetupAttachment(RightElbowPivot);
	CaveLanternProp->SetRelativeLocation(FVector(7.0f, 0.0f, -27.0f));

	CaveLanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CaveLanternLight"));
	CaveLanternLight->SetupAttachment(CaveLanternProp);
	CaveLanternLight->SetRelativeLocation(FVector(0.0f, 0.0f, -14.0f));
	CaveLanternLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.42f));
	CaveLanternLight->SetIntensity(7500.0f);
	CaveLanternLight->SetAttenuationRadius(1600.0f);
	CaveLanternLight->SetCastShadows(true);
	CaveLanternLight->SetVisibility(false);

	LeftHipPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHipPivot"));
	LeftHipPivot->SetupAttachment(HipsPivot);
	LeftHipPivot->SetRelativeLocation(FVector(0.0f, -10.5f, -2.0f));

	LeftKneePivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftKneePivot"));
	LeftKneePivot->SetupAttachment(LeftHipPivot);
	LeftKneePivot->SetRelativeLocation(FVector(0.0f, 0.0f, -41.0f));

	RightHipPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightHipPivot"));
	RightHipPivot->SetupAttachment(HipsPivot);
	RightHipPivot->SetRelativeLocation(FVector(0.0f, 10.5f, -2.0f));

	RightKneePivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightKneePivot"));
	RightKneePivot->SetupAttachment(RightHipPivot);
	RightKneePivot->SetRelativeLocation(FVector(0.0f, 0.0f, -41.0f));
}

void APappyCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (CustomPappyMesh)
	{
		if (USkeletalMeshComponent* SkelMesh = GetMesh())
		{
			SkelMesh->SetSkeletalMeshAsset(CustomPappyMesh);
			SkelMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
			SkelMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
			SkelMesh->SetVisibility(true);
		}
		ProceduralRigRoot->SetVisibility(false, true);
	}
	else
	{
		if (USkeletalMeshComponent* SkelMesh = GetMesh())
		{
			SkelMesh->SetVisibility(false);
		}
		BuildProceduralPappyRig();
		ProceduralRigRoot->SetVisibility(true, true);
	}

	SetCavernLanternEnabled(false);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->ViewPitchMin = -78.0f;
			PC->PlayerCameraManager->ViewPitchMax = 24.0f;
		}
	}

	UpdateCameraSettings(1.0f, true);
}

void APappyCharacter::BuildProceduralPappyRig()
{
	// Palette: warm mid-70s weathered skin, CLEAN loose faded charcoal crewneck sweatshirt (NEVER dirty!),
	// relaxed classic blue jeans, crisp white/navy sneakers, salt-and-pepper curls, white mustache & goatee,
	// wire-frame glasses, festive floppy red-and-white Santa hat, and brass cavern lantern.
	UMaterialInstanceDynamic* SkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.82f, 0.63f, 0.51f));
	UMaterialInstanceDynamic* CheekSkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.58f, 0.49f));
	UMaterialInstanceDynamic* CleanCharcoalMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.22f, 0.24f, 0.27f));
	UMaterialInstanceDynamic* CleanCharcoalRibMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.27f, 0.29f, 0.32f));
	UMaterialInstanceDynamic* JeansMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.17f, 0.30f, 0.49f));
	UMaterialInstanceDynamic* JeansCuffMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.23f, 0.37f, 0.56f));
	UMaterialInstanceDynamic* BeltLeatherMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.30f, 0.17f, 0.09f));
	UMaterialInstanceDynamic* BrassMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.90f, 0.72f, 0.24f), 0.35f);
	UMaterialInstanceDynamic* SneakerWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.94f, 0.96f));
	UMaterialInstanceDynamic* SneakerNavyMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.09f, 0.16f, 0.36f));
	UMaterialInstanceDynamic* SneakerSoleMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.84f, 0.82f));
	UMaterialInstanceDynamic* SaltPepperMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.60f, 0.62f, 0.65f));
	UMaterialInstanceDynamic* WhiteBeardMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.95f, 0.97f));
	UMaterialInstanceDynamic* EyeScleraMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.96f, 0.94f));
	UMaterialInstanceDynamic* EyePupilMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.10f, 0.16f, 0.22f));
	UMaterialInstanceDynamic* WireFrameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.76f, 0.72f, 0.58f), 0.15f);
	UMaterialInstanceDynamic* GlassLensMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.72f, 0.86f, 0.94f), 0.25f);
	UMaterialInstanceDynamic* SantaRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.76f, 0.09f, 0.11f));
	UMaterialInstanceDynamic* SantaFleeceMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.97f, 0.96f, 0.94f));
	UMaterialInstanceDynamic* LanternFlameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.80f, 0.26f), 3.4f);

	// --- HIPS & BELT ---
	FGTAMeshHelper::AddSphere(this, HipsPivot, 17.5f, FVector(0.0f, 0.0f, 0.0f), FVector(0.86f, 1.12f, 0.72f), JeansMat);
	FGTAMeshHelper::AddCylinder(this, HipsPivot, 17.8f, 4.5f, FVector(0.0f, 0.0f, 6.0f), FRotator::ZeroRotator, BeltLeatherMat);
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(3.5f, 7.0f, 5.2f), FVector(16.8f, 0.0f, 6.0f), FRotator::ZeroRotator, BrassMat);

	// --- CLEAN LOOSE FADED CHARCOAL CREWNECK SWEATSHIRT (TORSO) ---
	const TArray<FVector2D> TorsoProfile = {
		{ 18.0f,  0.0f },
		{ 20.5f,  7.0f },
		{ 21.8f, 20.0f },
		{ 22.5f, 34.0f },
		{ 21.5f, 44.0f },
		{ 14.5f, 49.0f },
		{  8.5f, 51.0f }
	};
	FGTAMeshHelper::AddLathe(this, SpinePivot, TorsoProfile, 18, FVector::ZeroVector, FVector(0.88f, 1.08f, 1.0f), CleanCharcoalMat);
	// Clean rib-knit waist band & crewneck collar
	FGTAMeshHelper::AddTorus(this, SpinePivot, 17.2f, 2.6f, 18, 8, FVector(0.0f, 0.0f, 1.5f), FRotator::ZeroRotator, CleanCharcoalRibMat);
	FGTAMeshHelper::AddTorus(this, SpinePivot, 9.6f, 2.3f, 18, 8, FVector(0.5f, 0.0f, 49.5f), FRotator::ZeroRotator, CleanCharcoalRibMat);
	// Broad relaxed shoulder caps
	FGTAMeshHelper::AddSphere(this, SpinePivot, 10.5f, FVector(0.0f, -20.5f, 42.0f), FVector(0.95f, 1.05f, 0.90f), CleanCharcoalMat);
	FGTAMeshHelper::AddSphere(this, SpinePivot, 10.5f, FVector(0.0f,  20.5f, 42.0f), FVector(0.95f, 1.05f, 0.90f), CleanCharcoalMat);

	// --- NECK & SCULPTED MID-70S HEAD ---
	FGTAMeshHelper::AddCylinder(this, HeadPivot, 6.2f, 10.0f, FVector(0.0f, 0.0f, 2.0f), FRotator::ZeroRotator, SkinMat);
	const TArray<FVector2D> HeadProfile = {
		{  0.0f,  2.5f },
		{  7.2f,  4.0f },
		{ 10.5f,  9.5f },
		{ 11.4f, 15.5f },
		{ 11.2f, 21.0f },
		{  9.4f, 25.5f },
		{  5.4f, 28.0f },
		{  0.0f, 28.8f }
	};
	FGTAMeshHelper::AddLathe(this, HeadPivot, HeadProfile, 18, FVector::ZeroVector, FVector(1.06f, 0.95f, 1.0f), SkinMat);

	// Friendly weathered cheeks, nose & ears
	FGTAMeshHelper::AddSphere(this, HeadPivot, 3.2f, FVector(10.0f, -5.2f, 13.0f), FVector(0.75f, 0.95f, 0.80f), CheekSkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 3.2f, FVector(10.0f,  5.2f, 13.0f), FVector(0.75f, 0.95f, 0.80f), CheekSkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.6f, FVector(12.2f, 0.0f, 14.5f), FVector(1.15f, 0.82f, 0.88f), SkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.8f, FVector(-0.5f, -10.8f, 15.2f), FVector(0.60f, 0.45f, 1.15f), SkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.8f, FVector(-0.5f,  10.8f, 15.2f), FVector(0.60f, 0.45f, 1.15f), SkinMat);

	// Friendly eyes & expressive salt-and-pepper brows
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 4.2f;
		FGTAMeshHelper::AddSphere(this, HeadPivot, 1.65f, FVector(10.6f, SY, 17.2f), FVector(0.65f, 1.0f, 0.92f), EyeScleraMat);
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.85f, FVector(11.6f, SY, 17.2f), FVector(0.60f, 0.95f, 0.95f), EyePupilMat);
		FGTAMeshHelper::AddBox(this, HeadPivot, FVector(1.8f, 4.4f, 1.5f), FVector(11.0f, SY, 20.1f), FRotator(0.0f, Side * -8.0f, Side * -8.0f), SaltPepperMat);
	}

	// Wire-frame glasses (rims, bridge, temples, subtle lenses)
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 4.3f;
		FGTAMeshHelper::AddTorus(this, HeadPivot, 3.1f, 0.34f, 18, 6, FVector(12.3f, SY, 17.2f), FRotator(90.0f, 0.0f, 0.0f), WireFrameMat);
		FGTAMeshHelper::AddCylinder(this, HeadPivot, 2.8f, 0.25f, FVector(12.2f, SY, 17.2f), FRotator(90.0f, 0.0f, 0.0f), GlassLensMat);
		// Temple arm reaching back to ear
		FGTAMeshHelper::AddBox(this, HeadPivot, FVector(11.8f, 0.45f, 0.50f), FVector(6.2f, Side * 7.5f, 17.4f), FRotator(0.0f, Side * 12.0f, 0.0f), WireFrameMat);
	}
	FGTAMeshHelper::AddBox(this, HeadPivot, FVector(0.6f, 2.8f, 0.45f), FVector(12.4f, 0.0f, 17.6f), FRotator::ZeroRotator, WireFrameMat);

	// Layered white mustache & sculpted goatee
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.4f, FVector(11.7f,  0.0f, 11.4f), FVector(0.85f, 1.55f, 0.72f), WhiteBeardMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.2f, FVector(10.8f, -3.4f, 10.6f), FVector(0.90f, 1.25f, 0.70f), WhiteBeardMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 2.2f, FVector(10.8f,  3.4f, 10.6f), FVector(0.90f, 1.25f, 0.70f), WhiteBeardMat);
	// Layered chin goatee
	FGTAMeshHelper::AddSphere(this, HeadPivot, 3.1f, FVector(10.2f,  0.0f,  6.8f), FVector(0.95f, 1.15f, 1.10f), WhiteBeardMat);
	FGTAMeshHelper::AddCone(this, HeadPivot, 3.0f, 5.2f, FVector(9.8f, 0.0f, 3.6f), FRotator(180.0f, 0.0f, 0.0f), WhiteBeardMat);

	// Salt-and-pepper side & back curls peeking below the Santa hat
	for (int32 i = 0; i < 9; ++i)
	{
		const float Ang = FMath::DegreesToRadians(78.0f + i * 25.5f);
		const FVector CurlPos(FMath::Cos(Ang) * 10.2f, FMath::Sin(Ang) * 10.0f, 17.2f - FMath::Abs(FMath::Cos(Ang)) * 1.6f);
		FGTAMeshHelper::AddSphere(this, HeadPivot, 2.8f, CurlPos, FVector(0.95f, 0.95f, 1.15f), SaltPepperMat);
	}

	// --- FLOPPY RED-AND-WHITE SANTA HAT + SWINGING POM-POM ---
	FGTAMeshHelper::AddTorus(this, SantaHatPivot, 10.4f, 2.8f, 20, 10, FVector(1.0f, 0.0f, 0.5f), FRotator(-8.0f, 0.0f, 0.0f), SantaFleeceMat);
	// Layered curved floppy hat crown bending playfully back-left
	FGTAMeshHelper::AddCone(this, SantaHatPivot, 10.2f, 16.0f, FVector(-2.0f, -1.0f, 8.5f), FRotator(-24.0f, 0.0f, -12.0f), SantaRedMat);
	FGTAMeshHelper::AddSphere(this, SantaHatPivot, 6.4f, FVector(-6.5f, -2.5f, 14.5f), FVector(1.1f, 0.95f, 0.85f), SantaRedMat);
	FGTAMeshHelper::AddCone(this, SantaHatPivot, 5.6f, 14.0f, FVector(-11.5f, -4.5f, 16.0f), FRotator(-68.0f, 0.0f, -24.0f), SantaRedMat);
	// Swinging fluffy white pom-pom
	FGTAMeshHelper::AddSphere(this, PomPomPivot, 3.9f, FVector(-3.0f, -1.5f, -2.0f), FVector::OneVector, SantaFleeceMat);

	// --- ARMS (CLEAN CHARCOAL SLEEVES, CUFFS & HANDS) ---
	auto BuildArm = [&](USceneComponent* Shoulder, USceneComponent* Elbow)
	{
		FGTAMeshHelper::AddCylinder(this, Shoulder, 6.2f, 27.0f, FVector(0.0f, 0.0f, -13.5f), FRotator::ZeroRotator, CleanCharcoalMat);
		FGTAMeshHelper::AddSphere(this, Elbow, 5.6f, FVector::ZeroVector, FVector::OneVector, CleanCharcoalMat);
		FGTAMeshHelper::AddCylinder(this, Elbow, 5.2f, 22.0f, FVector(0.0f, 0.0f, -11.5f), FRotator::ZeroRotator, CleanCharcoalMat);
		FGTAMeshHelper::AddTorus(this, Elbow, 4.7f, 1.3f, 14, 6, FVector(0.0f, 0.0f, -22.2f), FRotator::ZeroRotator, CleanCharcoalRibMat);
		FGTAMeshHelper::AddSphere(this, Elbow, 4.6f, FVector(1.2f, 0.0f, -26.5f), FVector(1.05f, 0.82f, 1.12f), SkinMat);
	};
	BuildArm(LeftShoulderPivot, LeftElbowPivot);
	BuildArm(RightShoulderPivot, RightElbowPivot);

	// --- GLOWING BRASS CAVE LANTERN IN RIGHT HAND ---
	FGTAMeshHelper::AddTorus(this, CaveLanternProp, 5.5f, 0.8f, 16, 6, FVector(0.0f, 0.0f, -2.0f), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
	FGTAMeshHelper::AddCone(this, CaveLanternProp, 7.8f, 6.5f, FVector(0.0f, 0.0f, -7.0f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 5.6f, 12.5f, FVector(0.0f, 0.0f, -15.0f), FRotator::ZeroRotator, LanternFlameMat);
	// Vertical brass guard struts around glass core
	for (int32 i = 0; i < 4; ++i)
	{
		const float Ang = i * HALF_PI;
		FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 0.65f, 13.0f, FVector(FMath::Cos(Ang) * 6.4f, FMath::Sin(Ang) * 6.4f, -15.0f), FRotator::ZeroRotator, BrassMat);
	}
	FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 7.8f, 5.5f, FVector(0.0f, 0.0f, -23.5f), FRotator::ZeroRotator, BrassMat);

	// --- LEGS (RELAXED BLUE JEANS & CLASSIC WHITE/NAVY SNEAKERS) ---
	auto BuildLeg = [&](USceneComponent* Hip, USceneComponent* Knee)
	{
		FGTAMeshHelper::AddCylinder(this, Hip, 8.6f, 41.0f, FVector(0.0f, 0.0f, -20.5f), FRotator::ZeroRotator, JeansMat);
		FGTAMeshHelper::AddSphere(this, Knee, 7.5f, FVector::ZeroVector, FVector::OneVector, JeansMat);
		FGTAMeshHelper::AddCylinder(this, Knee, 7.2f, 36.0f, FVector(0.0f, 0.0f, -18.5f), FRotator::ZeroRotator, JeansMat);
		FGTAMeshHelper::AddTorus(this, Knee, 7.0f, 1.5f, 16, 6, FVector(0.0f, 0.0f, -35.8f), FRotator::ZeroRotator, JeansCuffMat);

		// Classic white/navy sneaker
		FGTAMeshHelper::AddBox(this, Knee, FVector(25.0f, 11.8f, 3.2f), FVector(4.5f, 0.0f, -43.4f), FRotator::ZeroRotator, SneakerSoleMat);
		FGTAMeshHelper::AddBox(this, Knee, FVector(22.5f, 11.2f, 6.8f), FVector(3.8f, 0.0f, -39.2f), FRotator::ZeroRotator, SneakerWhiteMat);
		FGTAMeshHelper::AddSphere(this, Knee, 5.6f, FVector(13.5f, 0.0f, -39.8f), FVector(1.05f, 0.98f, 0.62f), SneakerWhiteMat);
		// Navy heel tab & classic side stripes
		FGTAMeshHelper::AddBox(this, Knee, FVector(6.5f, 11.6f, 6.2f), FVector(-5.2f, 0.0f, -38.8f), FRotator::ZeroRotator, SneakerNavyMat);
		FGTAMeshHelper::AddBox(this, Knee, FVector(11.0f, 11.9f, 2.2f), FVector(2.8f, 0.0f, -39.6f), FRotator(-14.0f, 0.0f, 0.0f), SneakerNavyMat);
	};
	BuildLeg(LeftHipPivot, LeftKneePivot);
	BuildLeg(RightHipPivot, RightKneePivot);
}

void APappyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (DonutCooldown > 0.0f)
	{
		DonutCooldown = FMath::Max(0.0f, DonutCooldown - DeltaSeconds);
	}
	if (FilibusterCooldown > 0.0f)
	{
		FilibusterCooldown = FMath::Max(0.0f, FilibusterCooldown - DeltaSeconds);
	}
	if (InteractGestureTimer > 0.0f)
	{
		InteractGestureTimer = FMath::Max(0.0f, InteractGestureTimer - DeltaSeconds);
	}
	if (DadStoryAnimTimer > 0.0f)
	{
		DadStoryAnimTimer = FMath::Max(0.0f, DadStoryAnimTimer - DeltaSeconds);
	}

	// Update movement speed from sneak/sprint state & RPG stats
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const AGTAGameState* GS = GetGTAGameState();
		const float StatBonus = GS ? static_cast<float>(GS->StatLiftAndStrap - 1) * 18.0f : 0.0f;
		if (bIsSneaking)
		{
			MoveComp->MaxWalkSpeed = 225.0f;
		}
		else if (bIsSprinting)
		{
			MoveComp->MaxWalkSpeed = 680.0f + StatBonus;
		}
		else
		{
			MoveComp->MaxWalkSpeed = 420.0f;
		}
	}

	if (!ActiveVehicle)
	{
		UpdateCameraSettings(DeltaSeconds, false);
		PollMenuShortcutKeys();
		if (!CustomPappyMesh)
		{
			SyncCarriedAntiqueVisual();
			UpdateProceduralAnimations(DeltaSeconds);
		}
	}
}

void APappyCharacter::UpdateCameraSettings(float DeltaSeconds, bool bSnapPitch)
{
	const FCameraPreset& Preset = GPappyCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)];
	const float TargetArm = FMath::Clamp(Preset.ArmLength + CameraZoomOffset, 180.0f, 2200.0f);

	CameraBoom->TargetArmLength = bSnapPitch
		? TargetArm
		: FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, DeltaSeconds, 8.0f);
	CameraBoom->SocketOffset = bSnapPitch
		? Preset.SocketOffset
		: FMath::VInterpTo(CameraBoom->SocketOffset, Preset.SocketOffset, DeltaSeconds, 8.0f);

	if (bSnapPitch)
	{
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			FRotator CtrlRot = PC->GetControlRotation();
			CtrlRot.Pitch = Preset.DefaultPitch;
			PC->SetControlRotation(CtrlRot);
		}
	}
}

void APappyCharacter::SyncCarriedAntiqueVisual()
{
	const AGTAGameState* GS = GetGTAGameState();
	const int32 Count = GS ? GS->UnbankedLoot.Num() : 0;
	const FString TopId = (Count > 0) ? GS->UnbankedLoot.Last().AntiqueId : FString();

	if (Count == CachedUnbankedCount && TopId == CachedTopAntiqueId)
	{
		return;
	}

	CachedUnbankedCount = Count;
	CachedTopAntiqueId = TopId;

	DestroyAttachedChildrenRecursive(CarryAnchor);
	if (Count > 0)
	{
		FGTAMeshHelper::BuildAntiqueVisual(this, CarryAnchor, TopId, 0.42f);
	}
}

void APappyCharacter::UpdateProceduralAnimations(float DeltaSeconds)
{
	IdleTime += DeltaSeconds;

	const FVector Vel = GetVelocity();
	const float Speed2D = Vel.Size2D();
	const float MoveAlpha = FMath::Clamp(Speed2D / 360.0f, 0.0f, 1.0f);
	const float SprintAlpha = FMath::Clamp((Speed2D - 450.0f) / 230.0f, 0.0f, 1.0f);

	SneakBlend = FMath::FInterpTo(SneakBlend, bIsSneaking ? 1.0f : 0.0f, DeltaSeconds, 10.0f);

	if (Speed2D > 12.0f)
	{
		const float Cadence = FMath::Lerp(7.2f, 11.8f, SprintAlpha) * FMath::Lerp(1.0f, 0.72f, SneakBlend);
		WalkCyclePhase += DeltaSeconds * Cadence * FMath::Clamp(Speed2D / 340.0f, 0.35f, 1.45f);
	}
	else
	{
		WalkCyclePhase = FMath::FInterpTo(WalkCyclePhase, 0.0f, DeltaSeconds, 5.0f);
	}

	const float SinW = FMath::Sin(WalkCyclePhase);
	const float CosW = FMath::Cos(WalkCyclePhase);
	const float Breath = FMath::Sin(IdleTime * 2.1f);

	// --- HIPS & TRUE KNEE-BENT SNEAK CROUCH ---
	const float StrideBob = FMath::Abs(SinW) * FMath::Lerp(3.2f, 6.0f, SprintAlpha) * MoveAlpha;
	const float HipsZ = 88.0f - SneakBlend * 22.0f + StrideBob + Breath * 0.6f * (1.0f - MoveAlpha);
	HipsPivot->SetRelativeLocation(FVector(0.0f, 0.0f, HipsZ));
	HipsPivot->SetRelativeRotation(FRotator(0.0f, SinW * 4.5f * MoveAlpha, CosW * 2.2f * MoveAlpha));

	// --- LEGS (Positive Pitch = forward swing, Negative Knee Pitch = backward knee bend) ---
	const float StrideAmp = FMath::Lerp(28.0f, 44.0f, SprintAlpha) * FMath::Lerp(1.0f, 0.78f, SneakBlend) * MoveAlpha;
	const float LeftHipPitch = SinW * StrideAmp + SneakBlend * 34.0f;
	const float RightHipPitch = -SinW * StrideAmp + SneakBlend * 34.0f;

	const float LeftStepLift = FMath::Max(0.0f, -CosW) * FMath::Lerp(34.0f, 52.0f, SprintAlpha) * MoveAlpha;
	const float RightStepLift = FMath::Max(0.0f, CosW) * FMath::Lerp(34.0f, 52.0f, SprintAlpha) * MoveAlpha;

	const float LeftKneePitch = -(LeftStepLift + SneakBlend * 62.0f);
	const float RightKneePitch = -(RightStepLift + SneakBlend * 62.0f);

	LeftHipPivot->SetRelativeRotation(FRotator(LeftHipPitch, 0.0f, 0.0f));
	RightHipPivot->SetRelativeRotation(FRotator(RightHipPitch, 0.0f, 0.0f));
	LeftKneePivot->SetRelativeRotation(FRotator(LeftKneePitch, 0.0f, 0.0f));
	RightKneePivot->SetRelativeRotation(FRotator(RightKneePitch, 0.0f, 0.0f));

	// --- SPINE & IDLE BREATHING ---
	const float InteractAlpha = (InteractGestureTimer > 0.0f) ? FMath::Sin((InteractGestureTimer / 0.45f) * PI) : 0.0f;
	const float SpineForwardLean = -(SneakBlend * 17.0f + SprintAlpha * 11.0f * MoveAlpha + InteractAlpha * 9.0f);
	const float SpineTwist = -SinW * 7.0f * MoveAlpha;
	SpinePivot->SetRelativeRotation(FRotator(SpineForwardLean, SpineTwist, 0.0f));
	SpinePivot->SetRelativeScale3D(FVector(1.0f + Breath * 0.012f, 1.0f + Breath * 0.014f, 1.0f));

	// --- HEAD ---
	float HeadPitch = -SpineForwardLean * 0.72f + Breath * 1.4f;
	float HeadYaw = FMath::Sin(IdleTime * 0.7f) * 3.5f * (1.0f - MoveAlpha);
	if (DadStoryAnimTimer > 0.0f)
	{
		HeadPitch += FMath::Sin(IdleTime * 8.5f) * 6.5f;
		HeadYaw += FMath::Sin(IdleTime * 4.2f) * 14.0f;
	}
	HeadPivot->SetRelativeRotation(FRotator(HeadPitch, HeadYaw, 0.0f));

	// --- ARMS: Counter-swing, Cradle Loot, Lantern Hold, Interact Reach, Dad-Story Waving ---
	const float ArmSwingAmp = FMath::Lerp(26.0f, 46.0f, SprintAlpha) * MoveAlpha;
	float LeftShPitch = -SinW * ArmSwingAmp;
	float LeftShRoll = -5.0f;
	float LeftElPitch = 14.0f + FMath::Max(0.0f, -SinW) * FMath::Lerp(14.0f, 34.0f, SprintAlpha) * MoveAlpha;

	float RightShPitch = SinW * ArmSwingAmp;
	float RightShRoll = 5.0f;
	float RightElPitch = 14.0f + FMath::Max(0.0f, SinW) * FMath::Lerp(14.0f, 34.0f, SprintAlpha) * MoveAlpha;

	const AGTAGameState* GS = GetGTAGameState();
	const bool bCarryingAntique = (GS && GS->UnbankedLoot.Num() > 0);

	if (bCarryingAntique)
	{
		const float CradleBob = FMath::Sin(WalkCyclePhase * 2.0f) * 2.5f * MoveAlpha;
		LeftShPitch = 46.0f + CradleBob;
		LeftShRoll = 16.0f;
		LeftElPitch = 56.0f;

		if (!bCavernLanternEnabled)
		{
			RightShPitch = 46.0f + CradleBob;
			RightShRoll = -16.0f;
			RightElPitch = 56.0f;
		}
		CarryAnchor->SetRelativeLocation(FVector(34.0f, 0.0f, 18.0f + CradleBob * 0.5f));
	}

	if (bCavernLanternEnabled)
	{
		RightShPitch = 52.0f + FMath::Sin(WalkCyclePhase) * 4.0f * MoveAlpha;
		RightShRoll = 8.0f;
		RightElPitch = 34.0f;
	}

	if (DadStoryAnimTimer > 0.0f)
	{
		const float StoryFade = FMath::Clamp(DadStoryAnimTimer / 0.5f, 0.0f, 1.0f);
		const float WaveL = FMath::Sin(IdleTime * 9.5f);
		const float WaveR = FMath::Cos(IdleTime * 8.8f);
		LeftShPitch = FMath::Lerp(LeftShPitch, 52.0f + WaveL * 24.0f, StoryFade);
		LeftShRoll = FMath::Lerp(LeftShRoll, -26.0f + WaveL * 14.0f, StoryFade);
		LeftElPitch = FMath::Lerp(LeftElPitch, 62.0f + WaveR * 22.0f, StoryFade);

		if (!bCavernLanternEnabled)
		{
			RightShPitch = FMath::Lerp(RightShPitch, 54.0f + WaveR * 24.0f, StoryFade);
			RightShRoll = FMath::Lerp(RightShRoll, 26.0f - WaveR * 14.0f, StoryFade);
			RightElPitch = FMath::Lerp(RightElPitch, 62.0f + WaveL * 22.0f, StoryFade);
		}
	}

	if (InteractAlpha > 0.001f)
	{
		if (bCavernLanternEnabled)
		{
			LeftShPitch = FMath::Lerp(LeftShPitch, 74.0f, InteractAlpha);
			LeftElPitch = FMath::Lerp(LeftElPitch, 22.0f, InteractAlpha);
		}
		else
		{
			RightShPitch = FMath::Lerp(RightShPitch, 74.0f, InteractAlpha);
			RightElPitch = FMath::Lerp(RightElPitch, 22.0f, InteractAlpha);
		}
	}

	LeftShoulderPivot->SetRelativeRotation(FRotator(LeftShPitch, 0.0f, LeftShRoll));
	LeftElbowPivot->SetRelativeRotation(FRotator(LeftElPitch, 0.0f, 0.0f));
	RightShoulderPivot->SetRelativeRotation(FRotator(RightShPitch, 0.0f, RightShRoll));
	RightElbowPivot->SetRelativeRotation(FRotator(RightElPitch, 0.0f, 0.0f));

	// --- SANTA HAT & POM-POM SPRING-DAMPER INERTIA ---
	const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.05f);
	const FVector Accel = (Vel - PrevVelocity) / SafeDt;
	PrevVelocity = Vel;

	const FVector LocalVel = GetActorTransform().InverseTransformVectorNoScale(Vel);
	const FVector LocalAccel = GetActorTransform().InverseTransformVectorNoScale(Accel);

	const float TargetHatPitch = FMath::Clamp(LocalVel.X * 0.025f + LocalAccel.X * 0.006f + StrideBob * 1.4f, -26.0f, 26.0f);
	const float TargetHatRoll = FMath::Clamp(-LocalVel.Y * 0.03f - LocalAccel.Y * 0.007f + SinW * 4.0f * MoveAlpha, -24.0f, 24.0f);

	const float SpringK = 52.0f;
	const float Damping = 7.5f;
	HatSwayPitchVel += ((TargetHatPitch - HatSwayPitch) * SpringK - HatSwayPitchVel * Damping) * SafeDt;
	HatSwayPitch += HatSwayPitchVel * SafeDt;

	HatSwayRollVel += ((TargetHatRoll - HatSwayRoll) * SpringK - HatSwayRollVel * Damping) * SafeDt;
	HatSwayRoll += HatSwayRollVel * SafeDt;

	SantaHatPivot->SetRelativeRotation(FRotator(HatSwayPitch * 0.55f, 0.0f, HatSwayRoll * 0.55f));
	PomPomPivot->SetRelativeRotation(FRotator(HatSwayPitch * 1.45f, 0.0f, HatSwayRoll * 1.65f));
}

void APappyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (!PlayerInputComponent)
	{
		return;
	}

	PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &APappyCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &APappyCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("Turn"), this, &APappyCharacter::TurnCamera);
	PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &APappyCharacter::LookUpCamera);
	PlayerInputComponent->BindAxis(TEXT("Zoom"), this, &APappyCharacter::ZoomCamera);

	PlayerInputComponent->BindAction(TEXT("Interact"), IE_Pressed, this, &APappyCharacter::HandleInteract);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &APappyCharacter::StartSprint);
	PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &APappyCharacter::StopSprint);
	PlayerInputComponent->BindAction(TEXT("Sneak"), IE_Pressed, this, &APappyCharacter::ToggleSneak);
	PlayerInputComponent->BindAction(TEXT("DeployDonuts"), IE_Pressed, this, &APappyCharacter::HandleDeployDonuts);
	PlayerInputComponent->BindAction(TEXT("DadStory"), IE_Pressed, this, &APappyCharacter::HandleDadStory);
	PlayerInputComponent->BindAction(TEXT("ChillTea"), IE_Pressed, this, &APappyCharacter::HandleChillTea);
	PlayerInputComponent->BindAction(TEXT("ToggleMenu"), IE_Pressed, this, &APappyCharacter::HandleToggleMenu);
	PlayerInputComponent->BindAction(TEXT("CycleCamera"), IE_Pressed, this, &APappyCharacter::HandleCycleCamera);
	PlayerInputComponent->BindAction(TEXT("AcceptTitle"), IE_Pressed, this, &APappyCharacter::HandleAcceptTitle);
}

void APappyCharacter::MoveForward(float Value)
{
	if (ActiveVehicle || FMath::IsNearlyZero(Value))
	{
		return;
	}
	if (const AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			return;
		}
	}
	if (Controller)
	{
		const FRotator YawRot(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
		const FVector ForwardDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
		AddMovementInput(ForwardDir, Value);
	}
}

void APappyCharacter::MoveRight(float Value)
{
	if (ActiveVehicle || FMath::IsNearlyZero(Value))
	{
		return;
	}
	if (const AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			return;
		}
	}
	if (Controller)
	{
		const FRotator YawRot(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
		const FVector RightDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
		AddMovementInput(RightDir, Value);
	}
}

void APappyCharacter::TurnCamera(float Value)
{
	if (ActiveVehicle || FMath::IsNearlyZero(Value))
	{
		return;
	}
	AddControllerYawInput(Value * 0.85f);
}

void APappyCharacter::LookUpCamera(float Value)
{
	if (ActiveVehicle || FMath::IsNearlyZero(Value))
	{
		return;
	}
	AddControllerPitchInput(Value * 0.75f);
}

void APappyCharacter::ZoomCamera(float Value)
{
	if (ActiveVehicle || FMath::IsNearlyZero(Value))
	{
		return;
	}
	CameraZoomOffset = FMath::Clamp(CameraZoomOffset - Value * 55.0f, -240.0f, 520.0f);
}

void APappyCharacter::StartSprint()
{
	bIsSprinting = true;
	if (bIsSneaking)
	{
		bIsSneaking = false;
	}
}

void APappyCharacter::StopSprint()
{
	bIsSprinting = false;
}

void APappyCharacter::ToggleSneak()
{
	bIsSneaking = !bIsSneaking;
	if (bIsSneaking)
	{
		bIsSprinting = false;
	}
}

void APappyCharacter::HandleInteract()
{
	if (ActiveVehicle)
	{
		return;
	}
	if (AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			HUD->DismissTitleScreen();
			return;
		}
	}

	UWorld* World = GetWorld();
	AGTAGameState* GS = GetGTAGameState();
	if (!World)
	{
		return;
	}

	const FVector MyLoc = GetActorLocation();

	// 1. Nearest AGTAInteractableBase within its InteractRadiusCm
	AGTAInteractableBase* BestInteractable = nullptr;
	float BestInteractDistSq = MAX_flt;
	for (TActorIterator<AGTAInteractableBase> It(World); It; ++It)
	{
		AGTAInteractableBase* Candidate = *It;
		if (!Candidate || Candidate->IsHidden() || Candidate->GetInteractPrompt(GS).IsEmpty())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		const float MaxRadSq = FMath::Square(Candidate->InteractRadiusCm);
		if (DistSq <= MaxRadSq && DistSq < BestInteractDistSq)
		{
			BestInteractDistSq = DistSq;
			BestInteractable = Candidate;
		}
	}
	if (BestInteractable)
	{
		TriggerInteractGesture();
		BestInteractable->Interact(this, GS);
		return;
	}

	// 2. Nearest AVintageVWVehicle within 450cm
	AVintageVWVehicle* BestVehicle = nullptr;
	float BestVehDistSq = FMath::Square(450.0f);
	for (TActorIterator<AVintageVWVehicle> It(World); It; ++It)
	{
		AVintageVWVehicle* Veh = *It;
		if (!Veh)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(MyLoc, Veh->GetActorLocation());
		if (DistSq <= BestVehDistSq)
		{
			BestVehDistSq = DistSq;
			BestVehicle = Veh;
		}
	}
	if (BestVehicle)
	{
		EnterVehicle(BestVehicle);
		return;
	}

	// 3. Dad Charm Talkdown if PoliteHeatStars > 0 and an HOA Patrol Cart is within 700cm
	if (GS && GS->PoliteHeatStars > 0)
	{
		const float MaxTalkDistSq = FMath::Square(700.0f);
		for (TActorIterator<AHOAPatrolCart> It(World); It; ++It)
		{
			AHOAPatrolCart* Cart = *It;
			if (Cart && FVector::DistSquared(MyLoc, Cart->GetActorLocation()) <= MaxTalkDistSq)
			{
				TriggerInteractGesture();
				GS->AttemptDadCharmTalkdown();
				return;
			}
		}
	}
}

void APappyCharacter::HandleDeployDonuts()
{
	if (ActiveVehicle)
	{
		return;
	}
	AGTAGameState* GS = GetGTAGameState();
	if (DonutCooldown > 0.0f)
	{
		if (GS)
		{
			GS->ShowToast(TEXT("Donut Box Recharging"),
				FString::Printf(TEXT("Fresh glazed batch ready in %.0fs!"), FMath::CeilToFloat(DonutCooldown)), 2.0f);
		}
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float CharmCut = GS ? static_cast<float>(GS->StatDadCharm - 1) * 1.2f : 0.0f;
	DonutCooldown = FMath::Max(7.0f, 14.0f - CharmCut);
	TriggerInteractGesture();

	FVector SpawnLoc = GetActorLocation() + GetActorForwardVector() * 145.0f;
	FHitResult GroundHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	if (World->LineTraceSingleByChannel(GroundHit, SpawnLoc + FVector(0.0f, 0.0f, 80.0f), SpawnLoc - FVector(0.0f, 0.0f, 220.0f), ECC_Visibility, Params))
	{
		SpawnLoc = GroundHit.ImpactPoint + FVector(0.0f, 0.0f, 8.0f);
	}
	else
	{
		SpawnLoc.Z -= 80.0f;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ADonutBoxActor>(ADonutBoxActor::StaticClass(), SpawnLoc, GetActorRotation(), SpawnParams);

	if (GS)
	{
		GS->BroadcastShoutout(TEXT("Pappy"), TEXT("Hot glazed donuts on the curb, neighbors—help yourselves!"));
		GS->ShowToast(TEXT("DECOY DONUT BOX DEPLOYED!"), TEXT("Nearby HOA Patrol Carts can't resist a fresh maple cruller!"));
	}
}

void APappyCharacter::HandleDadStory()
{
	if (ActiveVehicle)
	{
		return;
	}
	AGTAGameState* GS = GetGTAGameState();
	if (FilibusterCooldown > 0.0f)
	{
		if (GS)
		{
			GS->ShowToast(TEXT("Catching Breath"),
				FString::Printf(TEXT("Next Dad-Story Filibuster ready in %.0fs!"), FMath::CeilToFloat(FilibusterCooldown)), 2.0f);
		}
		return;
	}

	const float CharmCut = GS ? static_cast<float>(GS->StatDadCharm - 1) * 1.5f : 0.0f;
	FilibusterCooldown = FMath::Max(10.0f, 18.0f - CharmCut);
	DadStoryAnimTimer = 3.0f;

	int32 FrozenCount = 0;
	if (UWorld* World = GetWorld())
	{
		const FVector MyLoc = GetActorLocation();
		const float MaxDistSq = FMath::Square(2200.0f);
		for (TActorIterator<AHOAPatrolCart> It(World); It; ++It)
		{
			AHOAPatrolCart* Cart = *It;
			if (Cart && FVector::DistSquared(MyLoc, Cart->GetActorLocation()) <= MaxDistSq)
			{
				Cart->ApplyDadStoryFreeze(8.0f);
				FrozenCount++;
			}
		}
	}

	if (GS)
	{
		GS->BroadcastShoutout(TEXT("Pappy"),
			TEXT("Say, did I ever tell ya about adjusting the valves on my '67 Beetle in an Asheville hailstorm? Now listen closely..."));
		if (FrozenCount > 0)
		{
			GS->ShowToast(TEXT("DAD-STORY FILIBUSTER!"),
				FString::Printf(TEXT("Captivated %d HOA Patrol Cart(s) for 8 seconds with nostalgic mechanical wisdom!"), FrozenCount));
		}
		else
		{
			GS->ShowToast(TEXT("DAD-STORY FILIBUSTER!"),
				TEXT("Pappy delivered a heartwarming 1974 carb-tuning tale! Use near HOA carts to freeze them for 8s."));
		}
	}
}

void APappyCharacter::HandleChillTea()
{
	if (AGTAGameState* GS = GetGTAGameState())
	{
		if (GS->DrinkChillTea())
		{
			TriggerInteractGesture();
		}
	}
}

void APappyCharacter::HandleToggleMenu()
{
	if (AGTAHud* HUD = GetGTAHud())
	{
		HUD->ToggleShopMenu();
	}
}

void APappyCharacter::HandleCycleCamera()
{
	CycleCameraMode();
}

void APappyCharacter::HandleAcceptTitle()
{
	if (AGTAHud* HUD = GetGTAHud())
	{
		if (HUD->bTitleScreenVisible)
		{
			HUD->DismissTitleScreen();
		}
	}
}

void APappyCharacter::PollMenuShortcutKeys()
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

void APappyCharacter::SetCavernLanternEnabled(bool bEnabled)
{
	bCavernLanternEnabled = bEnabled;
	if (CaveLanternProp)
	{
		CaveLanternProp->SetVisibility(bEnabled, true);
	}
	if (CaveLanternLight)
	{
		CaveLanternLight->SetVisibility(bEnabled);
	}
}

void APappyCharacter::TriggerInteractGesture()
{
	InteractGestureTimer = 0.45f;
}

void APappyCharacter::EnterVehicle(AVintageVWVehicle* Vehicle)
{
	if (!Vehicle)
	{
		return;
	}

	ActiveVehicle = Vehicle;
	bIsSprinting = false;
	bIsSneaking = false;

	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	Vehicle->EnterDriverSeat(this);
}

void APappyCharacter::ReturnToOnFoot(const FVector& SpawnLoc)
{
	ActiveVehicle = nullptr;

	SetActorLocation(SpawnLoc, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->SetMovementMode(MOVE_Walking);
	}

	if (UWorld* World = GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			if (PC->GetPawn() != this)
			{
				PC->Possess(this);
			}
			FRotator CtrlRot = PC->GetControlRotation();
			CtrlRot.Pitch = GPappyCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)].DefaultPitch;
			PC->SetControlRotation(CtrlRot);
		}
	}
}

FString APappyCharacter::GetNearbyInteractPrompt() const
{
	if (ActiveVehicle)
	{
		return FString();
	}

	UWorld* World = GetWorld();
	AGTAGameState* GS = GetGTAGameState();
	if (!World)
	{
		return FString();
	}

	const FVector MyLoc = GetActorLocation();

	// 1. Nearest AGTAInteractableBase within InteractRadiusCm
	AGTAInteractableBase* BestInteractable = nullptr;
	float BestInteractDistSq = MAX_flt;
	for (TActorIterator<AGTAInteractableBase> It(World); It; ++It)
	{
		AGTAInteractableBase* Candidate = *It;
		if (!Candidate || Candidate->IsHidden() || Candidate->GetInteractPrompt(GS).IsEmpty())
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(MyLoc, Candidate->GetActorLocation());
		const float MaxRadSq = FMath::Square(Candidate->InteractRadiusCm);
		if (DistSq <= MaxRadSq && DistSq < BestInteractDistSq)
		{
			BestInteractDistSq = DistSq;
			BestInteractable = Candidate;
		}
	}
	if (BestInteractable)
	{
		return BestInteractable->GetInteractPrompt(GS);
	}

	// 2. Nearest AVintageVWVehicle within 450cm
	AVintageVWVehicle* BestVehicle = nullptr;
	float BestVehDistSq = FMath::Square(450.0f);
	for (TActorIterator<AVintageVWVehicle> It(World); It; ++It)
	{
		AVintageVWVehicle* Veh = *It;
		if (!Veh)
		{
			continue;
		}
		const float DistSq = FVector::DistSquared(MyLoc, Veh->GetActorLocation());
		if (DistSq <= BestVehDistSq)
		{
			BestVehDistSq = DistSq;
			BestVehicle = Veh;
		}
	}
	if (BestVehicle)
	{
		return FString::Printf(TEXT("[E] Drive %s"), *BestVehicle->DisplayName);
	}

	// 3. Dad Charm Talkdown if PoliteHeatStars > 0 & HOA Patrol Cart within 700cm
	if (GS && GS->PoliteHeatStars > 0)
	{
		const float MaxTalkDistSq = FMath::Square(700.0f);
		for (TActorIterator<AHOAPatrolCart> It(World); It; ++It)
		{
			AHOAPatrolCart* Cart = *It;
			if (Cart && FVector::DistSquared(MyLoc, Cart->GetActorLocation()) <= MaxTalkDistSq)
			{
				return TEXT("[E] Use Dad Charm to Talk Down HOA Patrol");
			}
		}
	}

	return FString();
}

FString APappyCharacter::GetCameraModeName() const
{
	return FString(GPappyCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)].Name);
}

void APappyCharacter::CycleCameraMode()
{
	CameraModeIndex = (CameraModeIndex + 1) % 4;
	CameraZoomOffset = 0.0f;
	UpdateCameraSettings(1.0f, true);

	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->ShowToast(TEXT("CAMERA ANGLE"), FString::Printf(TEXT("Switched to %s Camera"), *GetCameraModeName()), 2.0f);
	}
}

AGTAGameState* APappyCharacter::GetGTAGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<AGTAGameState>() : nullptr;
}

AGTAHud* APappyCharacter::GetGTAHud() const
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC)
	{
		const UWorld* World = GetWorld();
		PC = World ? World->GetFirstPlayerController() : nullptr;
	}
	return PC ? Cast<AGTAHud>(PC->GetHUD()) : nullptr;
}
