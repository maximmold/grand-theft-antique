#include "Characters/PappyCharacter.h"

#include "AI/HOAPatrolCart.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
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
#include "Procedural/GTACustomAssetResolver.h"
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
	HeadPivot->SetRelativeLocation(FVector(0.5f, 0.0f, 52.0f));

	LeftUpperEyelidPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftUpperEyelidPivot"));
	LeftUpperEyelidPivot->SetupAttachment(HeadPivot);
	LeftUpperEyelidPivot->SetRelativeLocation(FVector(9.55f, -3.35f, 16.25f));

	RightUpperEyelidPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightUpperEyelidPivot"));
	RightUpperEyelidPivot->SetupAttachment(HeadPivot);
	RightUpperEyelidPivot->SetRelativeLocation(FVector(9.55f, 3.35f, 16.25f));

	SantaHatPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SantaHatPivot"));
	SantaHatPivot->SetupAttachment(HeadPivot);
	SantaHatPivot->SetRelativeLocation(FVector(-1.0f, 0.0f, 22.8f));

	PomPomPivot = CreateDefaultSubobject<USceneComponent>(TEXT("PomPomPivot"));
	PomPomPivot->SetupAttachment(SantaHatPivot);
	PomPomPivot->SetRelativeLocation(FVector(-18.5f, -7.0f, 14.5f));

	CarryAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CarryAnchor"));
	CarryAnchor->SetupAttachment(SpinePivot);
	CarryAnchor->SetRelativeLocation(FVector(34.0f, 0.0f, 20.0f));

	LeftShoulderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftShoulderPivot"));
	LeftShoulderPivot->SetupAttachment(SpinePivot);
	LeftShoulderPivot->SetRelativeLocation(FVector(0.0f, -21.5f, 42.5f));

	LeftElbowPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftElbowPivot"));
	LeftElbowPivot->SetupAttachment(LeftShoulderPivot);
	LeftElbowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -26.5f));

	LeftHandPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHandPivot"));
	LeftHandPivot->SetupAttachment(LeftElbowPivot);
	LeftHandPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -24.5f));

	RightShoulderPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightShoulderPivot"));
	RightShoulderPivot->SetupAttachment(SpinePivot);
	RightShoulderPivot->SetRelativeLocation(FVector(0.0f, 21.5f, 42.5f));

	RightElbowPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightElbowPivot"));
	RightElbowPivot->SetupAttachment(RightShoulderPivot);
	RightElbowPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -26.5f));

	RightHandPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightHandPivot"));
	RightHandPivot->SetupAttachment(RightElbowPivot);
	RightHandPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -24.5f));

	CaveLanternProp = CreateDefaultSubobject<USceneComponent>(TEXT("CaveLanternProp"));
	CaveLanternProp->SetupAttachment(RightHandPivot);
	CaveLanternProp->SetRelativeLocation(FVector(5.5f, 0.0f, -4.0f));

	CaveLanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CaveLanternLight"));
	CaveLanternLight->SetupAttachment(CaveLanternProp);
	CaveLanternLight->SetRelativeLocation(FVector(0.0f, 0.0f, -14.0f));
	CaveLanternLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.42f));
	CaveLanternLight->SetIntensity(7500.0f);
	CaveLanternLight->SetAttenuationRadius(1600.0f);
	CaveLanternLight->SetCastShadows(false);
	CaveLanternLight->SetVisibility(false);

	LeftHipPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftHipPivot"));
	LeftHipPivot->SetupAttachment(HipsPivot);
	LeftHipPivot->SetRelativeLocation(FVector(0.0f, -10.5f, -2.0f));

	LeftKneePivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftKneePivot"));
	LeftKneePivot->SetupAttachment(LeftHipPivot);
	LeftKneePivot->SetRelativeLocation(FVector(0.0f, 0.0f, -40.5f));

	LeftFootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftFootPivot"));
	LeftFootPivot->SetupAttachment(LeftKneePivot);
	LeftFootPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -38.5f));

	RightHipPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightHipPivot"));
	RightHipPivot->SetupAttachment(HipsPivot);
	RightHipPivot->SetRelativeLocation(FVector(0.0f, 10.5f, -2.0f));

	RightKneePivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightKneePivot"));
	RightKneePivot->SetupAttachment(RightHipPivot);
	RightKneePivot->SetRelativeLocation(FVector(0.0f, 0.0f, -40.5f));

	RightFootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightFootPivot"));
	RightFootPivot->SetupAttachment(RightKneePivot);
	RightFootPivot->SetRelativeLocation(FVector(0.0f, 0.0f, -38.5f));
}

void APappyCharacter::BeginPlay()
{
	Super::BeginPlay();

	// Auto-discover MetaHuman Creator Blueprint OR Meshy+Mixamo SkeletalMesh & animations from Content/CustomAssets/Pappy/
	const FPappyCustomAssets Resolved = FGTACustomAssetResolver::ResolvePappyAssets();
	if (!CustomMetaHumanActorClass && Resolved.MetaHumanActorClass)
	{
		CustomMetaHumanActorClass = Resolved.MetaHumanActorClass;
	}
	if (!CustomPappyMesh && Resolved.SkeletalMesh)
	{
		CustomPappyMesh = Resolved.SkeletalMesh;
	}
	if (!CustomAnimBlueprintClass && Resolved.AnimBlueprintClass)
	{
		CustomAnimBlueprintClass = Resolved.AnimBlueprintClass;
	}
	if (!CustomIdleAnim && Resolved.IdleAnim) { CustomIdleAnim = Resolved.IdleAnim; }
	if (!CustomWalkAnim && Resolved.WalkAnim) { CustomWalkAnim = Resolved.WalkAnim; }
	if (!CustomRunAnim && Resolved.RunAnim) { CustomRunAnim = Resolved.RunAnim; }
	if (!CustomCrouchAnim && Resolved.CrouchAnim) { CustomCrouchAnim = Resolved.CrouchAnim; }

	bool bUsedCustomVisual = false;

	// Priority 1: Native UE 5.9 MetaHuman Blueprint Actor (e.g. BP_PappyMetaHuman)
	if (CustomMetaHumanActorClass)
	{
		if (UWorld* World = GetWorld())
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			SpawnedMetaHumanActor = World->SpawnActor<AActor>(CustomMetaHumanActorClass, GetActorLocation(), GetActorRotation(), SpawnParams);
			if (SpawnedMetaHumanActor)
			{
				SpawnedMetaHumanActor->SetActorEnableCollision(false);
				SpawnedMetaHumanActor->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
				SpawnedMetaHumanActor->SetActorRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
				SpawnedMetaHumanActor->SetActorRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
				if (USkeletalMeshComponent* SkelMesh = GetMesh())
				{
					SkelMesh->SetVisibility(false);
				}
				ProceduralRigRoot->SetVisibility(false, true);
				bUsedCustomVisual = true;
				UE_LOG(LogTemp, Display, TEXT("[GTA Custom Assets] Pappy upgraded to MetaHuman Blueprint '%s'!"), *CustomMetaHumanActorClass->GetName());
			}
		}
	}

	// Priority 2: Meshy + Mixamo Rigged SkeletalMesh (+ AnimBP or zero-AnimBP Idle/Walk/Run sequences!)
	if (!bUsedCustomVisual && CustomPappyMesh)
	{
		if (USkeletalMeshComponent* SkelMesh = GetMesh())
		{
			SkelMesh->SetSkeletalMeshAsset(CustomPappyMesh);

			// Auto-scale to Pappy's exact 178cm standing height and align feet cleanly to capsule floor (-88cm)
			const FBox MeshBox = CustomPappyMesh->GetImportedBounds().GetBox();
			const float RawHeight = FMath::Max(1.0f, static_cast<float>(MeshBox.GetSize().Z));
			const float UniformScale = FMath::Clamp(178.0f / RawHeight, 0.02f, 200.0f);
			const float GroundZ = -88.0f - static_cast<float>(MeshBox.Min.Z) * UniformScale;

			SkelMesh->SetRelativeScale3D(FVector(UniformScale));
			SkelMesh->SetRelativeLocation(FVector(0.0f, 0.0f, GroundZ));
			SkelMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
			SkelMesh->SetVisibility(true);

			if (CustomAnimBlueprintClass)
			{
				SkelMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				SkelMesh->SetAnimInstanceClass(CustomAnimBlueprintClass);
			}
			else if (CustomIdleAnim || CustomWalkAnim || CustomRunAnim || CustomCrouchAnim)
			{
				SkelMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				UpdateCustomPappyAnimation();
			}

			ProceduralRigRoot->SetVisibility(false, true);
			bUsedCustomVisual = true;
			UE_LOG(LogTemp, Display, TEXT("[GTA Custom Assets] Pappy upgraded to SkeletalMesh '%s' (Scale=%.3f, AnimBP=%s, Idle=%s, Walk=%s, Run=%s)"),
				*CustomPappyMesh->GetName(), UniformScale,
				CustomAnimBlueprintClass ? TEXT("YES") : TEXT("No"),
				CustomIdleAnim ? TEXT("YES") : TEXT("No"),
				CustomWalkAnim ? TEXT("YES") : TEXT("No"),
				CustomRunAnim ? TEXT("YES") : TEXT("No"));
		}
	}

	// Priority 3: Built-in high-detail sculpted procedural Pappy rig
	if (!bUsedCustomVisual)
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
	// Rich multi-tone palette: warm mid-70s weathered skin, CLEAN loose faded charcoal crewneck sweatshirt (NEVER dirty!),
	// crisp white undershirt peek, relaxed classic faded blue jeans with copper stitching & brown leather belt,
	// sculpted retro white/navy sneakers, salt-and-pepper layered hair locks, white mustache & goatee,
	// true OPEN wire-frame glasses (never blocking his eyes!), and a draped plush red-and-white Santa hat.
	UMaterialInstanceDynamic* SkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.80f, 0.60f, 0.48f));
	UMaterialInstanceDynamic* SkinWarmShadowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.72f, 0.51f, 0.40f));
	UMaterialInstanceDynamic* LipMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.67f, 0.43f, 0.39f));

	UMaterialInstanceDynamic* CleanCharcoalMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.21f, 0.23f, 0.26f));
	UMaterialInstanceDynamic* CleanCharcoalRibMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.27f, 0.29f, 0.33f));
	UMaterialInstanceDynamic* CleanCharcoalShadeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.18f, 0.21f));
	UMaterialInstanceDynamic* UndershirtWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.93f, 0.93f, 0.91f));

	UMaterialInstanceDynamic* JeansMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.31f, 0.50f));
	UMaterialInstanceDynamic* JeansLightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.39f, 0.58f));
	UMaterialInstanceDynamic* JeansStitchMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.64f, 0.46f, 0.24f));
	UMaterialInstanceDynamic* BeltLeatherMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.28f, 0.15f, 0.08f));
	UMaterialInstanceDynamic* BrassMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.70f, 0.24f), 0.28f);
	UMaterialInstanceDynamic* WatchDialMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.92f, 0.85f), 0.10f);

	UMaterialInstanceDynamic* SneakerWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.94f, 0.96f));
	UMaterialInstanceDynamic* SneakerMeshMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.86f, 0.89f));
	UMaterialInstanceDynamic* SneakerNavyMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.09f, 0.16f, 0.36f));
	UMaterialInstanceDynamic* SneakerMidsoleMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.90f, 0.90f, 0.88f));
	UMaterialInstanceDynamic* SneakerOutsoleMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.20f, 0.21f, 0.24f));

	UMaterialInstanceDynamic* HairDarkSaltMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.34f, 0.36f, 0.39f));
	UMaterialInstanceDynamic* HairSilverMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.66f, 0.68f, 0.71f));
	UMaterialInstanceDynamic* WhiteBeardMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.94f, 0.96f));
	UMaterialInstanceDynamic* BeardSoftShadowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.82f, 0.83f, 0.85f));

	UMaterialInstanceDynamic* EyeScleraMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.94f, 0.91f));
	UMaterialInstanceDynamic* EyeIrisMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.43f, 0.52f));
	UMaterialInstanceDynamic* EyePupilMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.04f, 0.05f, 0.07f));
	UMaterialInstanceDynamic* EyeCatchlightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.99f, 0.96f), 1.6f);
	UMaterialInstanceDynamic* WireFrameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.80f, 0.72f, 0.50f), 0.14f);
	UMaterialInstanceDynamic* NosePadMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.87f, 0.84f));

	UMaterialInstanceDynamic* SantaRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.74f, 0.08f, 0.10f));
	UMaterialInstanceDynamic* SantaFleeceMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.95f, 0.92f));
	UMaterialInstanceDynamic* LanternFlameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.80f, 0.26f), 3.4f);

	// =========================================================================
	// 1. SCULPTED DENIM PELVIS, LEATHER BELT & POCKET DETAILS (HipsPivot)
	// =========================================================================
	const TArray<FSculptRing> PelvisRings = {
		{ FVector(-0.4f, 0.0f, -8.5f), 11.5f, 16.5f, 0.0f, 0.0f, 0.20f, 4.0f, 0.4f },
		{ FVector(-0.6f, 0.0f, -4.5f), 14.0f, 19.2f, 0.0f, 0.0f, 0.30f, 5.0f, 1.1f },
		{ FVector(-0.3f, 0.0f,  0.0f), 15.2f, 19.8f, 0.0f, 0.0f, 0.25f, 4.0f, 0.7f },
		{ FVector( 0.2f, 0.0f,  4.5f), 15.0f, 18.8f, 0.0f, 0.0f, 0.20f, 5.0f, 0.2f },
		{ FVector( 0.4f, 0.0f,  8.5f), 14.6f, 18.0f, 0.0f, 0.0f, 0.10f, 4.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HipsPivot, PelvisRings, 22, FVector::ZeroVector, JeansMat, true);

	// Contoured saddle-brown leather belt
	const TArray<FSculptRing> BeltRings = {
		{ FVector(0.3f, 0.0f, 4.2f), 15.6f, 19.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(0.3f, 0.0f, 6.0f), 15.9f, 19.4f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(0.3f, 0.0f, 7.8f), 15.6f, 19.2f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HipsPivot, BeltRings, 22, FVector::ZeroVector, BeltLeatherMat, true);

	// 5 denim belt loops & antique brass belt buckle (open frame + tongue)
	for (int32 i = 0; i < 5; ++i)
	{
		const float Ang = FMath::DegreesToRadians(-140.0f + i * 70.0f);
		const FVector LoopPos(0.3f + FMath::Cos(Ang) * 15.8f, FMath::Sin(Ang) * 19.3f, 6.0f);
		FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.2f, 1.5f, 4.4f), LoopPos, FRotator(0.0f, FMath::RadiansToDegrees(Ang), 0.0f), JeansLightMat);
	}
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.4f, 6.2f, 1.0f), FVector(16.4f, 0.0f, 8.1f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.4f, 6.2f, 1.0f), FVector(16.4f, 0.0f, 3.9f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.4f, 1.0f, 5.2f), FVector(16.4f, -2.7f, 6.0f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.4f, 1.0f, 5.2f), FVector(16.4f,  2.7f, 6.0f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.6f, 3.2f, 0.65f), FVector(16.6f, 0.6f, 6.0f), FRotator::ZeroRotator, BrassMat);

	// Back jeans pockets & subtle copper rivet stitching
	for (int32 Side : { -1, 1 })
	{
		FGTAMeshHelper::AddBox(this, HipsPivot, FVector(1.2f, 9.5f, 9.2f), FVector(-14.2f, Side * 8.4f, -1.5f), FRotator(6.0f, Side * -16.0f, 0.0f), JeansLightMat);
		FGTAMeshHelper::AddBox(this, HipsPivot, FVector(0.6f, 8.6f, 0.6f), FVector(-14.7f, Side * 8.4f,  2.2f), FRotator(6.0f, Side * -16.0f, 0.0f), JeansStitchMat);
	}

	// =========================================================================
	// 2. CLEAN, LOOSE FADED CHARCOAL CREWNECK SWEATSHIRT TORSO (SpinePivot)
	// =========================================================================
	// Contoured elder silhouette: ribbed waistband, gentle relaxed fabric drape above waist,
	// comfortable chest & back fullness, broad relaxed shoulders, smooth trapezius neck slope.
	const TArray<FSculptRing> TorsoRings = {
		{ FVector( 0.4f, 0.0f,  0.0f), 16.0f, 19.6f,  0.0f, 0.0f, 0.15f, 8.0f, 0.0f }, // Waistband bottom
		{ FVector( 0.8f, 0.0f,  4.2f), 17.8f, 21.0f,  0.0f, 0.0f, 0.55f, 6.0f, 0.8f }, // Relaxed blouse gather
		{ FVector( 1.2f, 0.0f, 10.5f), 19.2f, 22.0f,  0.0f, 0.0f, 0.65f, 5.0f, 1.9f }, // Loose lower torso folds
		{ FVector( 1.1f, 0.0f, 18.0f), 19.4f, 22.4f,  0.0f, 0.0f, 0.50f, 4.0f, 0.5f }, // Comfortable midsection
		{ FVector( 0.8f, 0.0f, 26.5f), 18.8f, 23.2f,  0.0f, 0.0f, 0.40f, 5.0f, 2.4f }, // Mid-chest / ribcage
		{ FVector( 0.5f, 0.0f, 35.0f), 18.0f, 24.4f, -2.0f, 0.0f, 0.35f, 4.0f, 1.2f }, // Upper chest & lats
		{ FVector( 0.2f, 0.0f, 42.5f), 15.8f, 23.6f, -3.0f, 0.0f, 0.25f, 4.0f, 0.3f }, // Broad shoulder yoke
		{ FVector( 0.3f, 0.0f, 47.5f), 12.2f, 16.8f, -2.0f, 0.0f, 0.15f, 5.0f, 0.9f }, // Trapezius slope
		{ FVector( 0.5f, 0.0f, 50.8f),  9.2f, 10.6f,  0.0f, 0.0f, 0.05f, 4.0f, 0.0f }  // Crewneck collar base
	};
	FGTAMeshHelper::AddSculptedTube(this, SpinePivot, TorsoRings, 24, FVector::ZeroVector, CleanCharcoalMat, true);

	// Rib-knit waistband hem (clean faded heather)
	const TArray<FSculptRing> WaistRibRings = {
		{ FVector(0.4f, 0.0f, -0.5f), 16.2f, 19.8f, 0.0f, 0.0f, 0.18f, 18.0f, 0.0f },
		{ FVector(0.5f, 0.0f,  1.8f), 16.7f, 20.3f, 0.0f, 0.0f, 0.18f, 18.0f, 0.0f },
		{ FVector(0.6f, 0.0f,  4.0f), 16.5f, 20.1f, 0.0f, 0.0f, 0.15f, 18.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, SpinePivot, WaistRibRings, 26, FVector::ZeroVector, CleanCharcoalRibMat, false);

	// Clean crewneck ribbed collar + subtle crisp white undershirt collar peeking inside + classic V-stitch gusset
	FGTAMeshHelper::AddTorus(this, SpinePivot, 9.4f, 2.0f, 22, 10, FVector(0.6f, 0.0f, 50.2f), FRotator(6.0f, 0.0f, 0.0f), CleanCharcoalRibMat);
	FGTAMeshHelper::AddTorus(this, SpinePivot, 8.2f, 1.35f, 20, 8, FVector(0.8f, 0.0f, 51.3f), FRotator(7.0f, 0.0f, 0.0f), UndershirtWhiteMat);
	// Classic athletic sweatshirt triangular V-gusset stitch on front chest
	FGTAMeshHelper::AddBox(this, SpinePivot, FVector(0.9f, 5.2f, 0.7f), FVector(12.2f, 0.0f, 46.8f), FRotator(-32.0f, 0.0f, 0.0f), CleanCharcoalShadeMat);
	FGTAMeshHelper::AddBox(this, SpinePivot, FVector(0.9f, 0.7f, 4.8f), FVector(13.6f, -1.6f, 44.8f), FRotator(-24.0f, 0.0f, -24.0f), CleanCharcoalShadeMat);
	FGTAMeshHelper::AddBox(this, SpinePivot, FVector(0.9f, 0.7f, 4.8f), FVector(13.6f,  1.6f, 44.8f), FRotator(-24.0f, 0.0f,  24.0f), CleanCharcoalShadeMat);

	// Relaxed draped shoulder caps blending torso smoothly into upper sleeves
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 21.0f;
		const TArray<FSculptRing> ShoulderDrape = {
			{ FVector(0.0f, SY - Side * 3.0f, 46.5f), 9.4f, 8.8f, 0.0f, Side * 22.0f, 0.25f, 4.0f, 0.3f },
			{ FVector(0.0f, SY,               42.5f), 9.6f, 9.0f, 0.0f, Side * 10.0f, 0.35f, 5.0f, 1.2f },
			{ FVector(0.0f, SY + Side * 0.8f, 38.0f), 8.2f, 7.8f, 0.0f, 0.0f,         0.30f, 5.0f, 2.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, SpinePivot, ShoulderDrape, 18, FVector::ZeroVector, CleanCharcoalMat, true);
	}

	// =========================================================================
	// 3. ANATOMICAL NECK & HIGH-RES SCULPTED MID-70S HEAD (HeadPivot)
	// =========================================================================
	// Contoured neck with gentle forward inclination & subtle sternocleidomastoid taper
	const TArray<FSculptRing> NeckRings = {
		{ FVector(-0.6f, 0.0f, -2.5f), 7.6f, 7.4f, 0.0f, 0.0f, 0.10f, 3.0f, 0.0f },
		{ FVector( 0.0f, 0.0f,  1.2f), 6.5f, 6.2f, 2.0f, 0.0f, 0.15f, 3.0f, 0.5f },
		{ FVector( 0.4f, 0.0f,  4.8f), 6.2f, 5.9f, 3.0f, 0.0f, 0.12f, 3.0f, 0.2f },
		{ FVector( 0.2f, 0.0f,  8.6f), 6.6f, 6.3f, 2.0f, 0.0f, 0.08f, 3.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HeadPivot, NeckRings, 18, FVector::ZeroVector, SkinWarmShadowMat, true);

	// High-resolution (~2,000-triangle) anatomically sculpted mid-70s head:
	// brow ridge, deep orbital eye sockets, cheekbones, sculpted nose + nostrils,
	// warm smile lips, jaw, forward chin, nasolabial laugh lines & forehead wisdom lines.
	FGTAMeshHelper::AddSculptedHeadMesh(this, HeadPivot, FVector::ZeroVector, 1.0f, SkinMat);

	// Subtle warm lip accent nestled on the sculpted smile line (Z~7.2, X~10.3)
	const TArray<FSculptRing> LowerLipTint = {
		{ FVector(9.8f, -2.5f, 7.25f), 0.55f, 0.45f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(10.55f, -1.1f, 6.95f), 0.72f, 0.52f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(10.75f,  0.0f, 6.85f), 0.76f, 0.55f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(10.55f,  1.1f, 6.95f), 0.72f, 0.52f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(9.8f,  2.5f, 7.25f), 0.55f, 0.45f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HeadPivot, LowerLipTint, 10, FVector::ZeroVector, LipMat, true);

	// --- LIVING MULTI-PART EYES & ANIMATED BLINKING UPPER EYELIDS ---
	for (int32 Side : { -1, 1 })
	{
		const float SY = Side * 3.35f;
		// Eyeball sclera nestled inside deep sculpted orbital socket (socket floor X~8.78)
		FGTAMeshHelper::AddSphere(this, HeadPivot, 1.50f, FVector(9.55f, SY, 16.25f), FVector(0.88f, 1.0f, 0.96f), EyeScleraMat);
		// Warm hazel-blue iris
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.84f, FVector(10.42f, SY, 16.25f), FVector(0.60f, 1.0f, 1.0f), EyeIrisMat);
		// Deep pupil
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.44f, FVector(10.72f, SY, 16.25f), FVector(0.55f, 1.0f, 1.0f), EyePupilMat);
		// Bright specular catchlight sparkle (gives instant human warmth & life!)
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.21f, FVector(10.88f, SY + 0.28f, 16.54f), FVector(0.75f, 0.95f, 0.95f), EyeCatchlightMat);
		// Subtle warm lower eyelid rim
		FGTAMeshHelper::AddTorus(this, HeadPivot, 1.56f, 0.26f, 16, 6, FVector(9.62f, SY, 15.80f), FRotator(12.0f, Side * -8.0f, 0.0f), SkinWarmShadowMat);

		// Animated blinking upper eyelid shell attached to UpperEyelidPivot (origin = eyeball center)
		USceneComponent* LidPivot = (Side < 0) ? LeftUpperEyelidPivot.Get() : RightUpperEyelidPivot.Get();
		FGTAMeshHelper::AddSphere(this, LidPivot, 1.66f, FVector(0.18f, 0.0f, 0.34f), FVector(0.92f, 1.04f, 0.72f), SkinWarmShadowMat);
		FGTAMeshHelper::AddTorus(this, LidPivot, 1.62f, 0.22f, 14, 6, FVector(0.24f, 0.0f, -0.02f), FRotator(8.0f, 0.0f, 0.0f), HairDarkSaltMat);

		// Arched, multi-tuft salt-and-pepper eyebrows (curved sculpted tubes, NOT boxes!)
		const TArray<FSculptRing> BrowRings = {
			{ FVector(10.6f, SY - Side * 1.9f, 18.65f), 0.55f, 0.52f, 0.0f, 0.0f, 0.08f, 4.0f, 0.0f },
			{ FVector(11.0f, SY - Side * 0.7f, 19.15f), 0.72f, 0.68f, 0.0f, 0.0f, 0.12f, 5.0f, 0.7f },
			{ FVector(10.7f, SY + Side * 0.7f, 19.30f), 0.70f, 0.64f, 0.0f, 0.0f, 0.12f, 5.0f, 1.5f },
			{ FVector( 9.9f, SY + Side * 2.1f, 18.75f), 0.48f, 0.44f, 0.0f, 0.0f, 0.08f, 4.0f, 2.2f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, BrowRings, 10, FVector::ZeroVector, HairSilverMat, true);
		// Darker salt-and-pepper accent streak tucked into brow ridge
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.58f, FVector(10.9f, SY - Side * 0.3f, 19.0f), FVector(0.75f, 2.2f, 0.65f), HairDarkSaltMat);
	}

	// --- SCULPTED OUTER EARS (Helix rim, inner bowl, warm earlobe) ---
	for (int32 Side : { -1, 1 })
	{
		const float EY = Side * 9.55f;
		// Angled outer ear helix rim
		FGTAMeshHelper::AddTorus(this, HeadPivot, 2.35f, 0.56f, 16, 8, FVector(-0.8f, EY, 14.3f), FRotator(14.0f, Side * -12.0f, Side * 78.0f), SkinMat);
		// Recessed inner concha bowl
		FGTAMeshHelper::AddSphere(this, HeadPivot, 1.65f, FVector(-0.7f, Side * 9.15f, 14.1f), FVector(0.72f, 0.42f, 1.15f), SkinWarmShadowMat);
		// Rounded earlobe
		FGTAMeshHelper::AddSphere(this, HeadPivot, 1.18f, FVector(-0.5f, Side * 9.35f, 11.7f), FVector(0.80f, 0.58f, 0.95f), SkinMat);
	}

	// --- TRUE OPEN WIRE-FRAME GLASSES (NO OPAQUE DISKS BLOCKING HIS EYES!) ---
	for (int32 Side : { -1, 1 })
	{
		const float GY = Side * 3.65f;
		// Delicate open brushed-gold wire rim framing the eye cleanly
		UProceduralMeshComponent* Rim = FGTAMeshHelper::AddTorus(
			this, HeadPivot, 2.85f, 0.23f, 24, 8,
			FVector(12.65f, GY, 16.20f), FRotator(90.0f, Side * -5.0f, 0.0f), WireFrameMat);
		if (Rim)
		{
			Rim->SetRelativeScale3D(FVector(1.0f, 1.08f, 0.88f));
		}

		// Tiny nose pad resting gently against the sculpted nasal bridge
		FGTAMeshHelper::AddSphere(this, HeadPivot, 0.38f, FVector(12.05f, Side * 1.15f, 15.85f), FVector(0.65f, 0.45f, 1.25f), NosePadMat);

		// Sweeping wire temple arm from outer rim back over and hooking behind the sculpted ear
		const TArray<FSculptRing> TempleArm = {
			{ FVector(12.45f, Side * 6.55f, 16.55f), 0.24f, 0.24f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector( 7.60f, Side * 8.40f, 16.70f), 0.22f, 0.22f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector( 2.20f, Side * 9.55f, 16.65f), 0.22f, 0.22f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector(-1.30f, Side * 9.85f, 16.10f), 0.24f, 0.24f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector(-2.55f, Side * 9.65f, 13.85f), 0.26f, 0.26f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, TempleArm, 8, FVector::ZeroVector, WireFrameMat, true);
	}
	// Arched gold nose bridge connecting left & right rims across nasal bridge
	const TArray<FSculptRing> BridgeRings = {
		{ FVector(12.65f, -0.88f, 16.65f), 0.22f, 0.22f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(12.92f,  0.00f, 17.02f), 0.24f, 0.24f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
		{ FVector(12.65f,  0.88f, 16.65f), 0.22f, 0.22f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HeadPivot, BridgeRings, 8, FVector::ZeroVector, WireFrameMat, true);

	// --- LAYERED SCULPTED WHITE MUSTACHE & FEATHERED GOATEE ---
	for (int32 Side : { -1, 1 })
	{
		// Sweeping upper mustache wing curving gently around Pappy's warm smile
		const TArray<FSculptRing> MustacheWing = {
			{ FVector(11.35f, Side * 0.25f, 9.15f), 1.05f, 1.15f, 0.0f, 0.0f, 0.14f, 5.0f, 0.0f },
			{ FVector(11.20f, Side * 1.45f, 8.95f), 1.18f, 1.15f, 0.0f, 0.0f, 0.18f, 5.0f, 0.8f },
			{ FVector(10.65f, Side * 2.85f, 8.40f), 1.02f, 0.96f, 0.0f, 0.0f, 0.16f, 5.0f, 1.6f },
			{ FVector( 9.65f, Side * 3.95f, 7.45f), 0.65f, 0.62f, 0.0f, 0.0f, 0.10f, 4.0f, 2.4f },
			{ FVector( 8.95f, Side * 4.35f, 6.75f), 0.28f, 0.28f, 0.0f, 0.0f, 0.05f, 4.0f, 3.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, MustacheWing, 12, FVector::ZeroVector, WhiteBeardMat, true);

		// Deeper warm-ivory shadow under-tuft for realistic layered mustache volume
		const TArray<FSculptRing> MustacheUnder = {
			{ FVector(10.85f, Side * 0.55f, 8.55f), 0.85f, 0.82f, 0.0f, 0.0f, 0.12f, 5.0f, 0.4f },
			{ FVector(10.25f, Side * 2.40f, 7.95f), 0.78f, 0.72f, 0.0f, 0.0f, 0.12f, 5.0f, 1.4f },
			{ FVector( 9.25f, Side * 3.65f, 7.00f), 0.42f, 0.38f, 0.0f, 0.0f, 0.08f, 4.0f, 2.2f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, MustacheUnder, 10, FVector::ZeroVector, BeardSoftShadowMat, true);
	}
	// Soul patch tucked beneath lower lip
	FGTAMeshHelper::AddSphere(this, HeadPivot, 1.10f, FVector(10.45f, 0.0f, 5.75f), FVector(0.75f, 1.15f, 0.88f), WhiteBeardMat);

	// Sculpted multi-tuft white chin goatee wrapping Pappy's forward masculine chin
	const TArray<FSculptRing> GoateeCenter = {
		{ FVector(9.65f, 0.0f, 5.45f), 2.05f, 3.15f, 0.0f, 0.0f, 0.22f, 6.0f, 0.3f },
		{ FVector(9.85f, 0.0f, 3.70f), 2.35f, 3.30f, 0.0f, 0.0f, 0.28f, 6.0f, 1.2f },
		{ FVector(9.20f, 0.0f, 2.05f), 1.90f, 2.55f, 0.0f, 0.0f, 0.24f, 5.0f, 2.1f },
		{ FVector(8.20f, 0.0f, 0.85f), 1.05f, 1.45f, 0.0f, 0.0f, 0.16f, 5.0f, 2.9f },
		{ FVector(7.45f, 0.0f, 0.25f), 0.35f, 0.50f, 0.0f, 0.0f, 0.05f, 4.0f, 3.5f }
	};
	FGTAMeshHelper::AddSculptedTube(this, HeadPivot, GoateeCenter, 14, FVector::ZeroVector, WhiteBeardMat, true);

	// Flanking goatee tufts connecting chin beard softly up toward the smile corners
	for (int32 Side : { -1, 1 })
	{
		const TArray<FSculptRing> JawTuft = {
			{ FVector(8.90f, Side * 3.70f, 6.40f), 0.72f, 0.82f, 0.0f, 0.0f, 0.14f, 5.0f, 0.5f },
			{ FVector(8.85f, Side * 3.10f, 4.40f), 1.15f, 1.25f, 0.0f, 0.0f, 0.18f, 5.0f, 1.3f },
			{ FVector(8.55f, Side * 2.05f, 2.45f), 1.10f, 1.15f, 0.0f, 0.0f, 0.16f, 5.0f, 2.1f },
			{ FVector(7.90f, Side * 0.95f, 1.20f), 0.55f, 0.60f, 0.0f, 0.0f, 0.10f, 4.0f, 2.8f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, JawTuft, 10, FVector::ZeroVector, BeardSoftShadowMat, true);
	}

	// --- LAYERED MULTI-LOCK SALT-AND-PEPPER HAIR (22 sculpted locks!) ---
	// Swept silver-gray sideburns framing temples & ears
	for (int32 Side : { -1, 1 })
	{
		const TArray<FSculptRing> Sideburn = {
			{ FVector(3.8f, Side * 9.0f, 19.6f), 1.20f, 0.95f, 0.0f, 0.0f, 0.15f, 4.0f, 0.2f },
			{ FVector(2.8f, Side * 9.4f, 17.0f), 1.25f, 0.90f, 0.0f, 0.0f, 0.16f, 4.0f, 1.1f },
			{ FVector(2.3f, Side * 9.2f, 14.2f), 1.05f, 0.75f, 0.0f, 0.0f, 0.12f, 4.0f, 2.0f },
			{ FVector(2.2f, Side * 8.7f, 11.8f), 0.65f, 0.45f, 0.0f, 0.0f, 0.08f, 4.0f, 2.8f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, Sideburn, 10, FVector::ZeroVector, HairSilverMat, true);
	}
	// 20 natural salt-and-pepper wavy hair locks peeking out around temples, behind ears, and nape
	for (int32 i = 0; i < 20; ++i)
	{
		const float Frac = static_cast<float>(i) / 19.0f;
		// Sweep from left temple (+64 deg) around back (180 deg) to right temple (+296 deg)
		const float Ang = FMath::DegreesToRadians(64.0f + Frac * 232.0f);
		const float CosA = FMath::Cos(Ang);
		const float SinA = FMath::Sin(Ang);
		const float Wave = FMath::Sin(i * 2.1f);
		const float DropLen = (CosA < -0.25f) ? 6.8f : 4.6f; // Slightly longer wavy locks down the nape

		UMaterialInstanceDynamic* LockMat = (i % 3 == 0) ? HairDarkSaltMat : ((i % 3 == 1) ? HairSilverMat : WhiteBeardMat);
		const float BaseR_X = (CosA < 0.0f) ? 10.9f : 9.8f;
		const float BaseR_Y = 9.5f;
		const float TopZ = 21.8f - FMath::Max(0.0f, CosA) * 1.4f + Wave * 0.45f;

		const TArray<FSculptRing> HairLock = {
			{ FVector(CosA * (BaseR_X - 0.5f), SinA * (BaseR_Y - 0.3f), TopZ),                    1.55f, 1.40f, 0.0f, 0.0f, 0.18f, 4.0f, i * 0.7f },
			{ FVector(CosA * (BaseR_X + 0.5f), SinA * (BaseR_Y + 0.6f), TopZ - DropLen * 0.36f),  1.75f, 1.55f, 0.0f, 0.0f, 0.22f, 4.0f, i * 0.7f + 0.9f },
			{ FVector(CosA * (BaseR_X + 0.2f), SinA * (BaseR_Y + 0.4f), TopZ - DropLen * 0.72f),  1.35f, 1.20f, 0.0f, 0.0f, 0.18f, 4.0f, i * 0.7f + 1.8f },
			{ FVector(CosA * (BaseR_X - 0.7f), SinA * (BaseR_Y - 0.2f), TopZ - DropLen),          0.55f, 0.50f, 0.0f, 0.0f, 0.08f, 4.0f, i * 0.7f + 2.6f }
		};
		FGTAMeshHelper::AddSculptedTube(this, HeadPivot, HairLock, 10, FVector::ZeroVector, LockMat, true);
	}

	// =========================================================================
	// 4. DRAPED PLUSH VELVET SANTA HAT & FLUFFY POM-POM (SantaHatPivot)
	// =========================================================================
	// Base sherpa headband ring + 16 fluffy overlapping fleece puffs around the brim
	FGTAMeshHelper::AddTorus(this, SantaHatPivot, 10.3f, 2.35f, 24, 10, FVector(0.8f, 0.0f, 0.4f), FRotator(-9.0f, 0.0f, 0.0f), SantaFleeceMat);
	for (int32 i = 0; i < 16; ++i)
	{
		const float Ang = (static_cast<float>(i) / 16.0f) * TWO_PI;
		const float Jitter = FMath::Sin(i * 3.7f) * 0.35f;
		const FVector PuffPos(0.8f + FMath::Cos(Ang) * 10.4f, FMath::Sin(Ang) * 9.9f, 0.4f - FMath::Cos(Ang) * 1.55f + Jitter);
		FGTAMeshHelper::AddSphere(this, SantaHatPivot, 2.55f + FMath::Abs(Jitter) * 0.5f, PuffPos, FVector(1.05f, 1.05f, 0.92f), SantaFleeceMat);
	}

	// Continuous 13-ring draped crimson velvet hat crown curving organically back-left to PomPomPivot (-18.5, -7.0, 14.5)
	const TArray<FSculptRing> HatCrownRings = {
		{ FVector(  0.6f,  0.0f,  1.2f), 10.2f, 9.6f,  -9.0f,   0.0f, 0.35f, 6.0f, 0.0f },
		{ FVector( -0.3f, -0.3f,  4.8f),  9.8f, 9.1f, -13.0f,  -4.0f, 0.55f, 5.0f, 0.9f },
		{ FVector( -1.6f, -0.7f,  8.5f),  8.9f, 8.3f, -19.0f,  -9.0f, 0.70f, 5.0f, 1.8f },
		{ FVector( -3.4f, -1.3f, 12.0f),  7.8f, 7.2f, -28.0f, -14.0f, 0.72f, 4.0f, 2.7f },
		{ FVector( -5.8f, -2.1f, 15.0f),  6.6f, 6.2f, -40.0f, -18.0f, 0.62f, 4.0f, 3.6f },
		{ FVector( -8.5f, -3.1f, 17.0f),  5.4f, 5.0f, -54.0f, -21.0f, 0.50f, 4.0f, 4.5f },
		{ FVector(-11.4f, -4.2f, 17.8f),  4.2f, 3.9f, -68.0f, -22.0f, 0.38f, 4.0f, 5.3f },
		{ FVector(-14.2f, -5.3f, 17.4f),  3.1f, 2.9f, -82.0f, -21.0f, 0.28f, 4.0f, 6.1f },
		{ FVector(-16.6f, -6.2f, 16.2f),  2.0f, 1.9f, -96.0f, -19.0f, 0.18f, 4.0f, 6.8f },
		{ FVector(-18.5f, -7.0f, 14.5f),  1.1f, 1.0f, -108.0f,-16.0f, 0.08f, 3.0f, 7.4f }
	};
	FGTAMeshHelper::AddSculptedTube(this, SantaHatPivot, HatCrownRings, 20, FVector::ZeroVector, SantaRedMat, true);

	// Multi-tuft fluffy sherpa pom-pom on PomPomPivot
	FGTAMeshHelper::AddSphere(this, PomPomPivot, 3.3f, FVector(-1.4f, -0.8f, -1.6f), FVector::OneVector, SantaFleeceMat);
	for (int32 i = 0; i < 8; ++i)
	{
		const float A = (static_cast<float>(i) / 8.0f) * TWO_PI;
		const float ZOff = (i % 2 == 0) ? 1.25f : -1.25f;
		const FVector TuftPos(-1.4f + FMath::Cos(A) * 1.9f, -0.8f + FMath::Sin(A) * 1.9f, -1.6f + ZOff);
		FGTAMeshHelper::AddSphere(this, PomPomPivot, 1.85f, TuftPos, FVector::OneVector, SantaFleeceMat);
	}

	// =========================================================================
	// 5. DRAPED SLEEVES, WRISTWATCH & ARTICULATED 5-FINGER HANDS
	// =========================================================================
	auto BuildArm = [&](USceneComponent* Shoulder, USceneComponent* Elbow, USceneComponent* Hand, float SideSign, bool bAddWristWatch)
	{
		// Relaxed loose upper fleece sleeve with subtle cloth folds (Z = +2 down to -27.5)
		const TArray<FSculptRing> UpperSleeve = {
			{ FVector(0.0f, 0.0f,   2.2f), 7.6f, 7.4f, 0.0f, 0.0f, 0.25f, 4.0f, 0.0f },
			{ FVector(0.2f, 0.0f,  -4.5f), 7.4f, 7.1f, 0.0f, 0.0f, 0.35f, 5.0f, 0.9f },
			{ FVector(0.3f, 0.0f, -12.5f), 6.9f, 6.6f, 0.0f, 0.0f, 0.42f, 5.0f, 1.8f },
			{ FVector(0.1f, 0.0f, -20.5f), 6.5f, 6.2f, 0.0f, 0.0f, 0.48f, 6.0f, 2.7f },
			{ FVector(0.0f, 0.0f, -27.2f), 6.0f, 5.8f, 0.0f, 0.0f, 0.32f, 5.0f, 3.4f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Shoulder, UpperSleeve, 16, FVector::ZeroVector, CleanCharcoalMat, true);

		// Draped forearm sleeve tapering cleanly into ribbed wrist cuff (Z = +2.5 down to -21.5)
		const TArray<FSculptRing> ForearmSleeve = {
			{ FVector(0.0f, 0.0f,   2.5f), 6.2f, 6.0f, 0.0f, 0.0f, 0.25f, 5.0f, 0.4f },
			{ FVector(0.3f, 0.0f,  -4.0f), 6.1f, 5.8f, 0.0f, 0.0f, 0.40f, 5.0f, 1.3f },
			{ FVector(0.4f, 0.0f, -11.5f), 5.6f, 5.3f, 0.0f, 0.0f, 0.42f, 6.0f, 2.3f },
			{ FVector(0.3f, 0.0f, -18.0f), 5.3f, 5.0f, 0.0f, 0.0f, 0.48f, 6.0f, 3.1f }, // Soft bunch above cuff
			{ FVector(0.2f, 0.0f, -21.2f), 4.6f, 4.3f, 0.0f, 0.0f, 0.15f, 6.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Elbow, ForearmSleeve, 16, FVector::ZeroVector, CleanCharcoalMat, true);

		// Rib-knit sweatshirt wrist cuff
		const TArray<FSculptRing> CuffRings = {
			{ FVector(0.2f, 0.0f, -20.8f), 4.7f, 4.4f, 0.0f, 0.0f, 0.12f, 14.0f, 0.0f },
			{ FVector(0.2f, 0.0f, -22.5f), 4.5f, 4.2f, 0.0f, 0.0f, 0.12f, 14.0f, 0.0f },
			{ FVector(0.2f, 0.0f, -24.2f), 4.2f, 3.9f, 0.0f, 0.0f, 0.10f, 14.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Elbow, CuffRings, 18, FVector::ZeroVector, CleanCharcoalRibMat, true);

		// Vintage gold & brown-leather wristwatch peeking cleanly at Pappy's left wrist
		if (bAddWristWatch)
		{
			FGTAMeshHelper::AddTorus(this, Elbow, 3.85f, 0.65f, 16, 6, FVector(0.2f, 0.0f, -24.5f), FRotator::ZeroRotator, BeltLeatherMat);
			FGTAMeshHelper::AddCylinder(this, Elbow, 1.85f, 0.85f, FVector(0.4f, SideSign * 3.95f, -24.5f), FRotator(0.0f, 0.0f, 90.0f), BrassMat);
			FGTAMeshHelper::AddCylinder(this, Elbow, 1.48f, 0.92f, FVector(0.4f, SideSign * 4.02f, -24.5f), FRotator(0.0f, 0.0f, 90.0f), WatchDialMat);
		}

		// Sculpted wrist & contoured anatomical palm (attached to HandPivot)
		const TArray<FSculptRing> PalmRings = {
			{ FVector(0.2f, 0.0f,  0.5f), 3.3f, 2.7f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }, // Wrist
			{ FVector(0.6f, 0.0f, -2.5f), 4.0f, 2.6f, 0.0f, 0.0f, 0.10f, 4.0f, 0.3f }, // Heel of palm
			{ FVector(1.0f, 0.0f, -5.8f), 4.5f, 2.3f, 0.0f, 0.0f, 0.12f, 4.0f, 1.1f }, // Mid palm
			{ FVector(1.2f, 0.0f, -8.4f), 4.3f, 1.9f, 0.0f, 0.0f, 0.14f, 6.0f, 0.0f }  // Knuckle ridge
		};
		FGTAMeshHelper::AddSculptedTube(this, Hand, PalmRings, 14, FVector::ZeroVector, SkinMat, true);

		// Opposable sculpted thumb angled forward & inward
		const float InY = -SideSign; // Points inward toward body centerline
		const TArray<FSculptRing> ThumbRings = {
			{ FVector(3.2f, InY * 1.4f, -3.2f), 1.35f, 1.25f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector(5.1f, InY * 2.1f, -5.6f), 1.15f, 1.05f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector(6.0f, InY * 2.5f, -8.0f), 0.95f, 0.88f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
			{ FVector(5.9f, InY * 2.4f, -9.8f), 0.65f, 0.60f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Hand, ThumbRings, 8, FVector::ZeroVector, SkinMat, true);

		// 4 individually curved, gently relaxed fingers (index, middle, ring, pinky)
		const float FingerX[4]   = { 4.0f, 2.1f, 0.2f, -1.6f };
		const float FingerLen[4] = { 6.2f, 6.8f, 6.2f,  4.8f };
		const float FingerRad[4] = { 0.88f, 0.92f, 0.86f, 0.74f };
		for (int32 f = 0; f < 4; ++f)
		{
			const float FX = FingerX[f];
			const float FL = FingerLen[f];
			const float FR = FingerRad[f];
			const TArray<FSculptRing> FingerRings = {
				{ FVector(FX,          0.0f,       -8.0f),              FR,          FR * 0.92f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
				{ FVector(FX + 0.15f,  InY * 0.6f, -8.0f - FL * 0.42f), FR * 0.92f,  FR * 0.86f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
				{ FVector(FX + 0.10f,  InY * 1.5f, -8.0f - FL * 0.78f), FR * 0.80f,  FR * 0.74f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f },
				{ FVector(FX - 0.10f,  InY * 2.2f, -8.0f - FL),         FR * 0.56f,  FR * 0.52f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f }
			};
			FGTAMeshHelper::AddSculptedTube(this, Hand, FingerRings, 8, FVector::ZeroVector, (f % 2 == 0) ? SkinMat : SkinWarmShadowMat, true);
		}
	};
	BuildArm(LeftShoulderPivot, LeftElbowPivot, LeftHandPivot, -1.0f, true);
	BuildArm(RightShoulderPivot, RightElbowPivot, RightHandPivot, 1.0f, false);

	// =========================================================================
	// 6. GLOWING BRASS CAVE LANTERN (CaveLanternProp on RightHandPivot)
	// =========================================================================
	FGTAMeshHelper::AddTorus(this, CaveLanternProp, 5.5f, 0.75f, 16, 6, FVector(0.0f, 0.0f, -2.0f), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
	FGTAMeshHelper::AddCone(this, CaveLanternProp, 7.6f, 6.2f, FVector(0.0f, 0.0f, -7.0f), FRotator::ZeroRotator, BrassMat);
	FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 5.4f, 12.2f, FVector(0.0f, 0.0f, -15.0f), FRotator::ZeroRotator, LanternFlameMat);
	for (int32 i = 0; i < 4; ++i)
	{
		const float Ang = i * HALF_PI;
		FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 0.62f, 12.8f, FVector(FMath::Cos(Ang) * 6.2f, FMath::Sin(Ang) * 6.2f, -15.0f), FRotator::ZeroRotator, BrassMat);
	}
	FGTAMeshHelper::AddCylinder(this, CaveLanternProp, 7.6f, 5.2f, FVector(0.0f, 0.0f, -23.2f), FRotator::ZeroRotator, BrassMat);

	// =========================================================================
	// 7. RELAXED BLUE JEANS & SCULPTED RETRO DAD SNEAKERS
	// =========================================================================
	auto BuildLeg = [&](USceneComponent* Hip, USceneComponent* Knee, USceneComponent* Foot)
	{
		// Relaxed-fit denim thigh with organic knee drape (Z = +3 down to -41.5)
		const TArray<FSculptRing> ThighRings = {
			{ FVector( 0.0f, 0.0f,   3.0f), 10.2f, 9.8f, 0.0f, 0.0f, 0.25f, 5.0f, 0.0f },
			{ FVector( 0.3f, 0.0f,  -6.5f),  9.8f, 9.4f, 0.0f, 0.0f, 0.35f, 5.0f, 1.0f },
			{ FVector( 0.5f, 0.0f, -17.5f),  9.1f, 8.7f, 0.0f, 0.0f, 0.42f, 5.0f, 2.0f },
			{ FVector( 0.4f, 0.0f, -29.0f),  8.5f, 8.1f, 0.0f, 0.0f, 0.48f, 6.0f, 3.1f },
			{ FVector( 0.2f, 0.0f, -40.8f),  8.0f, 7.6f, 0.0f, 0.0f, 0.38f, 6.0f, 0.6f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Hip, ThighRings, 18, FVector::ZeroVector, JeansMat, true);

		// Relaxed straight-leg denim calf with soft stacked hem resting over sneaker collar (Z = +3 down to -36.0)
		const TArray<FSculptRing> CalfRings = {
			{ FVector( 0.2f, 0.0f,   3.2f), 8.2f, 7.8f, 0.0f, 0.0f, 0.35f, 5.0f, 0.5f },
			{ FVector(-0.2f, 0.0f,  -7.5f), 8.0f, 7.5f, 0.0f, 0.0f, 0.40f, 5.0f, 1.5f },
			{ FVector(-0.3f, 0.0f, -19.0f), 7.6f, 7.2f, 0.0f, 0.0f, 0.44f, 6.0f, 2.6f },
			{ FVector( 0.0f, 0.0f, -29.0f), 7.7f, 7.3f, 0.0f, 0.0f, 0.56f, 6.0f, 3.5f }, // Subtle denim break fold
			{ FVector( 0.4f, 0.0f, -34.2f), 7.8f, 7.4f, 0.0f, 0.0f, 0.42f, 7.0f, 1.2f },
			{ FVector( 0.5f, 0.0f, -36.2f), 7.4f, 7.0f, 0.0f, 0.0f, 0.18f, 6.0f, 0.0f }
		};
		FGTAMeshHelper::AddSculptedTube(this, Knee, CalfRings, 18, FVector::ZeroVector, JeansMat, true);

		// Clean stone-washed stitched jeans hem cuff
		FGTAMeshHelper::AddTorus(this, Knee, 7.2f, 1.15f, 18, 8, FVector(0.5f, 0.0f, -35.8f), FRotator::ZeroRotator, JeansLightMat);

		// --- SCULPTED RETRO DAD SNEAKER (FootPivot Z=0 is ankle; Z=-7.0 is exact ground!) ---
		// 1. Contoured rubber outsole with slight athletic rocker toe
		const TArray<FVector2D> OutsoleProfile = {
			{ -8.6f, -7.0f },
			{ 13.8f, -7.0f },
			{ 18.2f, -5.8f },
			{ 17.8f, -4.5f },
			{ -8.8f, -4.6f }
		};
		FGTAMeshHelper::AddLoftedProfile(this, Foot, OutsoleProfile, 5.9f, 1.2f, FVector::ZeroVector, SneakerOutsoleMat);

		// 2. Cushioned sculpted EVA white midsole (slight heel wedge)
		const TArray<FVector2D> MidsoleProfile = {
			{ -8.5f, -5.2f },
			{ 17.6f, -5.0f },
			{ 18.0f, -3.0f },
			{  9.0f, -2.6f },
			{ -8.4f, -1.8f }
		};
		FGTAMeshHelper::AddLoftedProfile(this, Foot, MidsoleProfile, 5.7f, 1.4f, FVector::ZeroVector, SneakerMidsoleMat);

		// 3. Sculpted athletic upper (classic curved vamp + breathable gray mesh forefoot)
		const TArray<FVector2D> UpperProfile = {
			{ -7.8f, -2.4f },
			{ 17.0f, -3.2f },
			{ 16.5f, -0.4f },
			{ 11.2f,  1.2f },
			{  5.5f,  2.8f },
			{  1.2f,  3.6f },
			{ -5.8f,  3.2f },
			{ -8.2f,  0.6f }
		};
		FGTAMeshHelper::AddLoftedProfile(this, Foot, UpperProfile, 5.3f, 2.0f, FVector::ZeroVector, SneakerWhiteMat);

		// Breathable cool-gray mesh vamp overlay on top of forefoot
		FGTAMeshHelper::AddSphere(this, Foot, 4.6f, FVector(10.5f, 0.0f, -0.4f), FVector(1.35f, 0.92f, 0.56f), SneakerMeshMat);

		// Padded navy ankle collar + raised sneaker tongue
		FGTAMeshHelper::AddTorus(this, Foot, 5.2f, 1.35f, 18, 8, FVector(-1.2f, 0.0f, 3.0f), FRotator(10.0f, 0.0f, 0.0f), SneakerNavyMat);
		FGTAMeshHelper::AddBox(this, Foot, FVector(5.2f, 6.2f, 1.8f), FVector(5.2f, 0.0f, 2.8f), FRotator(34.0f, 0.0f, 0.0f), SneakerWhiteMat);

		// 4 crisscrossed white shoelaces running up the instep
		for (int32 l = 0; l < 4; ++l)
		{
			const float T = static_cast<float>(l) / 3.0f;
			const float LX = FMath::Lerp(11.0f, 5.2f, T);
			const float LZ = FMath::Lerp(0.8f, 2.9f, T);
			FGTAMeshHelper::AddBox(this, Foot, FVector(0.85f, 5.6f, 0.65f), FVector(LX, 0.0f, LZ), FRotator(22.0f, 14.0f, 0.0f), SneakerWhiteMat);
			FGTAMeshHelper::AddBox(this, Foot, FVector(0.85f, 5.6f, 0.65f), FVector(LX, 0.0f, LZ), FRotator(22.0f, -14.0f, 0.0f), SneakerWhiteMat);
		}

		// Classic navy heel counter & retro diagonal side V-stripes
		FGTAMeshHelper::AddBox(this, Foot, FVector(5.4f, 10.9f, 5.2f), FVector(-5.8f, 0.0f, 0.4f), FRotator(-6.0f, 0.0f, 0.0f), SneakerNavyMat);
		for (int32 Side : { -1, 1 })
		{
			FGTAMeshHelper::AddBox(this, Foot, FVector(9.2f, 0.7f, 1.7f), FVector(3.0f, Side * 5.35f, -0.3f), FRotator(-18.0f, 0.0f, 0.0f), SneakerNavyMat);
			FGTAMeshHelper::AddBox(this, Foot, FVector(6.8f, 0.7f, 1.3f), FVector(4.6f, Side * 5.38f,  0.9f), FRotator(-34.0f, 0.0f, 0.0f), SneakerNavyMat);
		}
	};
	BuildLeg(LeftHipPivot, LeftKneePivot, LeftFootPivot);
	BuildLeg(RightHipPivot, RightKneePivot, RightFootPivot);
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
		if (SpawnedMetaHumanActor)
		{
			// MetaHuman Blueprint drives its own animation blueprint cleanly while attached to Pappy
		}
		else if (CustomPappyMesh)
		{
			if (!CustomAnimBlueprintClass)
			{
				UpdateCustomPappyAnimation();
			}
		}
		else
		{
			SyncCarriedAntiqueVisual();
			UpdateProceduralAnimations(DeltaSeconds);
		}
	}
}

void APappyCharacter::UpdateCustomPappyAnimation()
{
	USkeletalMeshComponent* SkelMesh = GetMesh();
	if (!SkelMesh || !CustomPappyMesh || CustomAnimBlueprintClass)
	{
		return;
	}

	const float Speed2D = static_cast<float>(GetVelocity().Size2D());
	UAnimSequence* DesiredAnim = CustomIdleAnim;
	if (bIsSneaking && CustomCrouchAnim)
	{
		DesiredAnim = CustomCrouchAnim;
	}
	else if (Speed2D > 460.0f && CustomRunAnim)
	{
		DesiredAnim = CustomRunAnim;
	}
	else if (Speed2D > 25.0f && CustomWalkAnim)
	{
		DesiredAnim = CustomWalkAnim;
	}
	else if (!DesiredAnim)
	{
		DesiredAnim = CustomWalkAnim ? CustomWalkAnim : CustomRunAnim;
	}

	if (DesiredAnim && DesiredAnim != LastPlayedCustomAnim)
	{
		LastPlayedCustomAnim = DesiredAnim;
		SkelMesh->PlayAnimation(DesiredAnim, true);
	}
}

void APappyCharacter::UpdateCameraSettings(float DeltaSeconds, bool bSnapPitch)
{
	const FCameraPreset& Preset = GPappyCameraPresets[FMath::Clamp(CameraModeIndex, 0, 3)];
	const float TargetArm = FMath::Clamp(Preset.ArmLength + CameraZoomOffset, 115.0f, 2200.0f);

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

	// --- LEGS & ARTICULATED ANKLE ROLL (Heel-Strike -> Flat -> Toe-Off) ---
	const float StrideAmp = FMath::Lerp(28.0f, 44.0f, SprintAlpha) * FMath::Lerp(1.0f, 0.78f, SneakBlend) * MoveAlpha;
	const float LeftHipPitch = SinW * StrideAmp + SneakBlend * 34.0f;
	const float RightHipPitch = -SinW * StrideAmp + SneakBlend * 34.0f;

	const float LeftStepLift = FMath::Max(0.0f, -CosW) * FMath::Lerp(34.0f, 52.0f, SprintAlpha) * MoveAlpha;
	const float RightStepLift = FMath::Max(0.0f, CosW) * FMath::Lerp(34.0f, 52.0f, SprintAlpha) * MoveAlpha;

	const float LeftKneePitch = -(LeftStepLift + SneakBlend * 62.0f);
	const float RightKneePitch = -(RightStepLift + SneakBlend * 62.0f);

	// Keep sneakers planted smoothly through stance & sneak, rolling toe-up on heel strike and pushing off at back of stride
	const float LeftFootPitch = -(LeftHipPitch + LeftKneePitch) * 0.55f + SinW * 14.0f * MoveAlpha;
	const float RightFootPitch = -(RightHipPitch + RightKneePitch) * 0.55f - SinW * 14.0f * MoveAlpha;

	LeftHipPivot->SetRelativeRotation(FRotator(LeftHipPitch, 0.0f, 0.0f));
	RightHipPivot->SetRelativeRotation(FRotator(RightHipPitch, 0.0f, 0.0f));
	LeftKneePivot->SetRelativeRotation(FRotator(LeftKneePitch, 0.0f, 0.0f));
	RightKneePivot->SetRelativeRotation(FRotator(RightKneePitch, 0.0f, 0.0f));
	LeftFootPivot->SetRelativeRotation(FRotator(LeftFootPitch, 0.0f, 0.0f));
	RightFootPivot->SetRelativeRotation(FRotator(RightFootPitch, 0.0f, 0.0f));

	// --- SPINE & IDLE BREATHING ---
	const float InteractAlpha = (InteractGestureTimer > 0.0f) ? FMath::Sin((InteractGestureTimer / 0.45f) * PI) : 0.0f;
	const float SpineForwardLean = -(SneakBlend * 17.0f + SprintAlpha * 11.0f * MoveAlpha + InteractAlpha * 9.0f);
	const float SpineTwist = -SinW * 7.0f * MoveAlpha;
	SpinePivot->SetRelativeRotation(FRotator(SpineForwardLean, SpineTwist, 0.0f));
	SpinePivot->SetRelativeScale3D(FVector(1.0f + Breath * 0.012f, 1.0f + Breath * 0.014f, 1.0f));

	// --- CURIOUS HEAD LOOK-AT NEARBY ANTIQUES / VWs / CHARACTERS ---
	LookAtScanTimer -= DeltaSeconds;
	if (LookAtScanTimer <= 0.0f)
	{
		LookAtScanTimer = 0.16f;
		bHasLookTarget = false;
		if (UWorld* World = GetWorld())
		{
			const FVector EyeWorldPos = GetActorLocation() + FVector(0.0f, 0.0f, 64.0f);
			const FVector Fwd = GetActorForwardVector();
			float BestDistSq = FMath::Square(620.0f);

			for (TActorIterator<AGTAInteractableBase> It(World); It; ++It)
			{
				AGTAInteractableBase* Cand = *It;
				if (!Cand || Cand->IsHidden())
				{
					continue;
				}
				const FVector TargetPt = Cand->GetActorLocation() + FVector(0.0f, 0.0f, 45.0f);
				const FVector ToTarget = TargetPt - EyeWorldPos;
				const float DistSq = ToTarget.SizeSquared();
				if (DistSq > 400.0f && DistSq < BestDistSq && FVector::DotProduct(Fwd, ToTarget.GetSafeNormal()) > 0.12f)
				{
					BestDistSq = DistSq;
					CachedLookTarget = TargetPt;
					bHasLookTarget = true;
				}
			}

			if (!bHasLookTarget)
			{
				for (TActorIterator<AVintageVWVehicle> It(World); It; ++It)
				{
					AVintageVWVehicle* Veh = *It;
					if (!Veh)
					{
						continue;
					}
					const FVector TargetPt = Veh->GetActorLocation() + FVector(0.0f, 0.0f, 70.0f);
					const FVector ToTarget = TargetPt - EyeWorldPos;
					const float DistSq = ToTarget.SizeSquared();
					if (DistSq > 1600.0f && DistSq < BestDistSq && FVector::DotProduct(Fwd, ToTarget.GetSafeNormal()) > 0.12f)
					{
						BestDistSq = DistSq;
						CachedLookTarget = TargetPt;
						bHasLookTarget = true;
					}
				}
			}
		}
	}

	float TargetLookYaw = 0.0f;
	float TargetLookPitch = 0.0f;
	if (bHasLookTarget && DadStoryAnimTimer <= 0.0f)
	{
		const FVector EyeWorldPos = GetActorLocation() + FVector(0.0f, 0.0f, 64.0f);
		const FVector LocalDir = GetActorTransform().InverseTransformVectorNoScale((CachedLookTarget - EyeWorldPos).GetSafeNormal());
		const FRotator LookRot = LocalDir.Rotation().GetNormalized();
		TargetLookYaw = FMath::Clamp(static_cast<float>(LookRot.Yaw), -38.0f, 38.0f);
		TargetLookPitch = FMath::Clamp(static_cast<float>(LookRot.Pitch), -18.0f, 16.0f);
	}
	CurrentHeadLookYaw = FMath::FInterpTo(CurrentHeadLookYaw, TargetLookYaw, DeltaSeconds, 5.2f);
	CurrentHeadLookPitch = FMath::FInterpTo(CurrentHeadLookPitch, TargetLookPitch, DeltaSeconds, 5.2f);

	// --- HEAD ---
	float HeadPitch = -SpineForwardLean * 0.72f + Breath * 1.4f + CurrentHeadLookPitch;
	float HeadYaw = FMath::Sin(IdleTime * 0.7f) * 3.5f * (1.0f - MoveAlpha) + CurrentHeadLookYaw;
	if (DadStoryAnimTimer > 0.0f)
	{
		HeadPitch += FMath::Sin(IdleTime * 8.5f) * 6.5f;
		HeadYaw += FMath::Sin(IdleTime * 4.2f) * 14.0f;
	}
	HeadPivot->SetRelativeRotation(FRotator(HeadPitch, HeadYaw, 0.0f));

	// --- NATURAL PERIODIC EYE BLINKING ---
	if (BlinkProgress >= 0.0f)
	{
		BlinkProgress += DeltaSeconds / 0.15f;
		if (BlinkProgress >= 1.0f)
		{
			BlinkProgress = -1.0f;
			NextBlinkCountdown = FMath::FRandRange(2.8f, 5.2f);
		}
	}
	else
	{
		NextBlinkCountdown -= DeltaSeconds;
		if (NextBlinkCountdown <= 0.0f)
		{
			BlinkProgress = 0.0f;
		}
	}
	const float BlinkAlpha = (BlinkProgress >= 0.0f) ? FMath::Sin(BlinkProgress * PI) : 0.0f;
	const float LidPitch = FMath::Lerp(28.0f, -38.0f, BlinkAlpha);
	LeftUpperEyelidPivot->SetRelativeRotation(FRotator(LidPitch, 0.0f, 0.0f));
	RightUpperEyelidPivot->SetRelativeRotation(FRotator(LidPitch, 0.0f, 0.0f));

	// --- ARMS & ARTICULATED HANDS: Counter-swing, Cradle Loot, Lantern Hold, Interact Reach, Dad-Story Waving ---
	const float ArmSwingAmp = FMath::Lerp(26.0f, 46.0f, SprintAlpha) * MoveAlpha;
	float LeftShPitch = -SinW * ArmSwingAmp;
	float LeftShRoll = -5.0f;
	float LeftElPitch = 14.0f + FMath::Max(0.0f, -SinW) * FMath::Lerp(14.0f, 34.0f, SprintAlpha) * MoveAlpha;
	float LeftHandPitch = -SinW * 12.0f * MoveAlpha;
	float LeftHandRoll = 0.0f;

	float RightShPitch = SinW * ArmSwingAmp;
	float RightShRoll = 5.0f;
	float RightElPitch = 14.0f + FMath::Max(0.0f, SinW) * FMath::Lerp(14.0f, 34.0f, SprintAlpha) * MoveAlpha;
	float RightHandPitch = SinW * 12.0f * MoveAlpha;
	float RightHandRoll = 0.0f;

	const AGTAGameState* GS = GetGTAGameState();
	const bool bCarryingAntique = (GS && GS->UnbankedLoot.Num() > 0);

	if (bCarryingAntique)
	{
		const float CradleBob = FMath::Sin(WalkCyclePhase * 2.0f) * 2.5f * MoveAlpha;
		LeftShPitch = 46.0f + CradleBob;
		LeftShRoll = 16.0f;
		LeftElPitch = 56.0f;
		LeftHandPitch = 18.0f;
		LeftHandRoll = 20.0f;

		if (!bCavernLanternEnabled)
		{
			RightShPitch = 46.0f + CradleBob;
			RightShRoll = -16.0f;
			RightElPitch = 56.0f;
			RightHandPitch = 18.0f;
			RightHandRoll = -20.0f;
		}
		CarryAnchor->SetRelativeLocation(FVector(34.0f, 0.0f, 18.0f + CradleBob * 0.5f));
	}

	if (bCavernLanternEnabled)
	{
		RightShPitch = 52.0f + FMath::Sin(WalkCyclePhase) * 4.0f * MoveAlpha;
		RightShRoll = 8.0f;
		RightElPitch = 34.0f;
		RightHandPitch = -24.0f;
		RightHandRoll = 0.0f;
	}

	if (DadStoryAnimTimer > 0.0f)
	{
		const float StoryFade = FMath::Clamp(DadStoryAnimTimer / 0.5f, 0.0f, 1.0f);
		const float WaveL = FMath::Sin(IdleTime * 9.5f);
		const float WaveR = FMath::Cos(IdleTime * 8.8f);
		LeftShPitch = FMath::Lerp(LeftShPitch, 52.0f + WaveL * 24.0f, StoryFade);
		LeftShRoll = FMath::Lerp(LeftShRoll, -26.0f + WaveL * 14.0f, StoryFade);
		LeftElPitch = FMath::Lerp(LeftElPitch, 62.0f + WaveR * 22.0f, StoryFade);
		LeftHandPitch = FMath::Lerp(LeftHandPitch, 22.0f + WaveL * 26.0f, StoryFade);
		LeftHandRoll = FMath::Lerp(LeftHandRoll, -24.0f + WaveR * 18.0f, StoryFade);

		if (!bCavernLanternEnabled)
		{
			RightShPitch = FMath::Lerp(RightShPitch, 54.0f + WaveR * 24.0f, StoryFade);
			RightShRoll = FMath::Lerp(RightShRoll, 26.0f - WaveR * 14.0f, StoryFade);
			RightElPitch = FMath::Lerp(RightElPitch, 62.0f + WaveL * 22.0f, StoryFade);
			RightHandPitch = FMath::Lerp(RightHandPitch, 22.0f + WaveR * 26.0f, StoryFade);
			RightHandRoll = FMath::Lerp(RightHandRoll, 24.0f - WaveL * 18.0f, StoryFade);
		}
	}

	if (InteractAlpha > 0.001f)
	{
		if (bCavernLanternEnabled)
		{
			LeftShPitch = FMath::Lerp(LeftShPitch, 74.0f, InteractAlpha);
			LeftElPitch = FMath::Lerp(LeftElPitch, 22.0f, InteractAlpha);
			LeftHandPitch = FMath::Lerp(LeftHandPitch, 18.0f, InteractAlpha);
		}
		else
		{
			RightShPitch = FMath::Lerp(RightShPitch, 74.0f, InteractAlpha);
			RightElPitch = FMath::Lerp(RightElPitch, 22.0f, InteractAlpha);
			RightHandPitch = FMath::Lerp(RightHandPitch, 18.0f, InteractAlpha);
		}
	}

	LeftShoulderPivot->SetRelativeRotation(FRotator(LeftShPitch, 0.0f, LeftShRoll));
	LeftElbowPivot->SetRelativeRotation(FRotator(LeftElPitch, 0.0f, 0.0f));
	LeftHandPivot->SetRelativeRotation(FRotator(LeftHandPitch, 0.0f, LeftHandRoll));
	RightShoulderPivot->SetRelativeRotation(FRotator(RightShPitch, 0.0f, RightShRoll));
	RightElbowPivot->SetRelativeRotation(FRotator(RightElPitch, 0.0f, 0.0f));
	RightHandPivot->SetRelativeRotation(FRotator(RightHandPitch, 0.0f, RightHandRoll));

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
	PlayerInputComponent->BindAction(TEXT("RadioNext"), IE_Pressed, this, &APappyCharacter::HandleRadioNext);
	PlayerInputComponent->BindAction(TEXT("SkipTime"), IE_Pressed, this, &APappyCharacter::HandleSkipTime);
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
	CameraZoomOffset = FMath::Clamp(CameraZoomOffset - Value * 55.0f, -525.0f, 520.0f);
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

void APappyCharacter::HandleRadioNext()
{
	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->CycleRadioStation();
	}
}

void APappyCharacter::HandleSkipTime()
{
	if (AGTAGameState* GS = GetGTAGameState())
	{
		GS->SkipTimeOfDay(3.0f);
	}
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
	if (SpawnedMetaHumanActor)
	{
		SpawnedMetaHumanActor->SetActorHiddenInGame(true);
	}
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
	if (SpawnedMetaHumanActor)
	{
		SpawnedMetaHumanActor->SetActorHiddenInGame(false);
	}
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
