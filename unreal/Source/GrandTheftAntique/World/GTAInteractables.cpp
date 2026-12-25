#include "World/GTAInteractables.h"
#include "Core/GTAGameState.h"
#include "Characters/PappyCharacter.h"
#include "Vehicles/VintageVWVehicle.h"
#include "World/SanPatinaWorldBuilder.h"
#include "Procedural/GTAMeshHelper.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

namespace
{
	void DestroyChildComponents(USceneComponent* Parent)
	{
		if (!Parent)
		{
			return;
		}
		TArray<USceneComponent*> Children;
		Parent->GetChildrenComponents(true, Children);
		for (USceneComponent* Child : Children)
		{
			if (IsValid(Child))
			{
				Child->DestroyComponent();
			}
		}
	}

	void OrientTextTowardCamera(UWorld* World, UTextRenderComponent* TextComp)
	{
		if (!World || !TextComp || !TextComp->IsVisible())
		{
			return;
		}
		APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(World, 0);
		if (!CamMgr)
		{
			return;
		}
		FVector ToCam = CamMgr->GetCameraLocation() - TextComp->GetComponentLocation();
		ToCam.Z = 0.0f;
		if (ToCam.SizeSquared() > 1.0f)
		{
			const FRotator LookRot = ToCam.Rotation();
			TextComp->SetWorldRotation(FRotator(0.0f, LookRot.Yaw, 0.0f));
		}
	}
}

// ============================================================================
// AGTAInteractableBase
// ============================================================================

AGTAInteractableBase::AGTAInteractableBase()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	FloatingLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FloatingLabel"));
	FloatingLabel->SetupAttachment(SceneRoot);
	FloatingLabel->SetHorizontalAlignment(EHTA_Center);
	FloatingLabel->SetVerticalAlignment(EVRTA_TextCenter);
	FloatingLabel->SetWorldSize(26.0f);
	FloatingLabel->SetTextRenderColor(FColor(255, 232, 110));
	FloatingLabel->SetText(FText::GetEmpty());
	FloatingLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
}

void AGTAInteractableBase::ConfigureFloatingLabel(const FVector& RelLocation, const FString& Text, const FColor& Color, float WorldSize)
{
	if (!FloatingLabel)
	{
		return;
	}
	FloatingLabel->SetRelativeLocation(RelLocation);
	FloatingLabel->SetText(FText::FromString(Text));
	FloatingLabel->SetTextRenderColor(Color);
	FloatingLabel->SetWorldSize(WorldSize);
}

void AGTAInteractableBase::UpdateFloatingLabelBillboard()
{
	OrientTextTowardCamera(GetWorld(), FloatingLabel);
}

void AGTAInteractableBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateFloatingLabelBillboard();
}

// ============================================================================
// AAntiquePickup
// ============================================================================

AAntiquePickup::AAntiquePickup()
{
	InteractRadiusCm = 420.0f;

	VisualRoot = CreateDefaultSubobject<USceneComponent>(TEXT("VisualRoot"));
	VisualRoot->SetupAttachment(SceneRoot);

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(SceneRoot);
	BeaconLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.28f));
	BeaconLight->SetIntensity(2600.0f);
	BeaconLight->SetAttenuationRadius(680.0f);
	BeaconLight->SetCastShadows(false);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 85.0f));
}

void AAntiquePickup::BeginPlay()
{
	Super::BeginPlay();
	if (!bVisualsBuilt)
	{
		RebuildVisuals();
	}
}

void AAntiquePickup::InitAntique(
	const FString& InId,
	const FString& InName,
	int32 InValue,
	int32 InHeatStars,
	const FString& InReason,
	const FString& InNote)
{
	AntiqueId = InId;
	DisplayName = InName;
	RestoredValue = InValue;
	PoliteHeatStars = InHeatStars;
	ViolationReason = InReason;
	PappyNote = InNote;
	bCollected = false;

	RebuildVisuals();
	SetActorHiddenInGame(false);
}

void AAntiquePickup::RebuildVisuals()
{
	bVisualsBuilt = true;
	DestroyChildComponents(VisualRoot);

	FGTAMeshHelper::BuildAntiqueVisual(this, VisualRoot, AntiqueId, 1.0f);

	if (!IsValid(BeaconRing))
	{
		UMaterialInstanceDynamic* GoldMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.84f, 0.22f), 2.0f);
		BeaconRing = FGTAMeshHelper::AddTorus(this, SceneRoot, 56.0f, 5.5f, 22, 10, FVector(0.0f, 0.0f, 8.0f), FRotator::ZeroRotator, GoldMat, TEXT("GoldBeaconRing"));
	}

	ConfigureFloatingLabel(
		FVector(0.0f, 0.0f, 165.0f),
		FString::Printf(TEXT("%s\nEst. $%d [E]"), *DisplayName, RestoredValue),
		FColor(255, 224, 96),
		24.0f);
}

void AAntiquePickup::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bCollected)
	{
		return;
	}

	AnimTime += DeltaSeconds;

	if (VisualRoot)
	{
		const float BobZ = 10.0f + FMath::Sin(AnimTime * 2.4f) * 9.0f;
		VisualRoot->SetRelativeLocation(FVector(0.0f, 0.0f, BobZ));
		const float YawDeg = FMath::Fmod(AnimTime * 64.0f, 360.0f);
		const float SwayRoll = FMath::Sin(AnimTime * 1.8f) * 3.5f;
		VisualRoot->SetRelativeRotation(FRotator(0.0f, YawDeg, SwayRoll));
	}

	if (BeaconRing)
	{
		const float Pulse = 1.0f + FMath::Sin(AnimTime * 3.2f) * 0.08f;
		BeaconRing->SetRelativeScale3D(FVector(Pulse, Pulse, 1.0f));
	}

	if (BeaconLight)
	{
		BeaconLight->SetIntensity(2400.0f + FMath::Sin(AnimTime * 3.2f) * 700.0f);
	}
}

FString AAntiquePickup::GetInteractPrompt(AGTAGameState* GS) const
{
	if (bCollected)
	{
		return TEXT("");
	}
	if (GS && GS->StatAppraisalEye >= 1)
	{
		return FString::Printf(TEXT("[E] Grab %s (Est. Restored Value: $%d)"), *DisplayName, RestoredValue);
	}
	return FString::Printf(TEXT("[E] Grab %s"), *DisplayName);
}

void AAntiquePickup::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (bCollected || !GS)
	{
		return;
	}

	bCollected = true;
	if (Pappy)
	{
		Pappy->TriggerInteractGesture();
	}

	GS->AddUnbankedAntique(AntiqueId, DisplayName, RestoredValue, PappyNote);
	if (PoliteHeatStars > 0)
	{
		GS->AddEtiquetteViolation(PoliteHeatStars, ViolationReason);
	}
	GS->ShowToast(
		TEXT("ANTIQUE ACQUIRED!"),
		FString::Printf(TEXT("%s\nPappy: \"%s\""), *DisplayName, *PappyNote));

	SetActorHiddenInGame(true);
	if (BeaconLight)
	{
		BeaconLight->SetVisibility(false);
	}
}

void AAntiquePickup::RespawnAntique()
{
	bCollected = false;
	SetActorHiddenInGame(false);
	if (BeaconLight)
	{
		BeaconLight->SetVisibility(true);
	}
}

// ============================================================================
// ACropPlot
// ============================================================================

ACropPlot::ACropPlot()
{
	InteractRadiusCm = 420.0f;

	PlantsRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PlantsRoot"));
	PlantsRoot->SetRelativeLocation(FVector(0.0f, 0.0f, 46.0f));
	PlantsRoot->SetupAttachment(SceneRoot);
}

void ACropPlot::BeginPlay()
{
	Super::BeginPlay();
	if (!bBedBuilt)
	{
		BuildRaisedBed();
		RebuildPlantVisuals(false);
	}
}

void ACropPlot::InitPlot(const FString& InCropName, bool bInMedicinal, bool bStartReady, int32 InPoints, int32 InCashVal)
{
	CropName = InCropName;
	bIsMedicinal = bInMedicinal;
	bStartReadyFlag = bStartReady;
	RewardPoints = InPoints;
	CashValue = InCashVal;

	if (!bBedBuilt)
	{
		BuildRaisedBed();
	}

	if (bStartReady)
	{
		Stage = EGTACropStage::Ready;
		bWatered = true;
		GrowthTimer = GrowDuration;
	}
	else
	{
		Stage = EGTACropStage::Seeded;
		bWatered = false;
		GrowthTimer = 0.0f;
	}

	RebuildPlantVisuals(false);
}

void ACropPlot::BuildRaisedBed()
{
	bBedBuilt = true;

	UMaterialInstanceDynamic* WoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.48f, 0.33f, 0.19f));
	UMaterialInstanceDynamic* CornerMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.34f, 0.22f, 0.12f));
	SoilMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.32f, 0.22f, 0.14f));

	// Timber raised bed frame with corner posts
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(340.0f, 200.0f, 42.0f), FVector(0.0f, 0.0f, 21.0f), FRotator::ZeroRotator, WoodMat, true);
	for (float CX : { -166.0f, 166.0f })
	{
		for (float CY : { -96.0f, 96.0f })
		{
			FGTAMeshHelper::AddBox(this, SceneRoot, FVector(16.0f, 16.0f, 52.0f), FVector(CX, CY, 26.0f), FRotator::ZeroRotator, CornerMat, false);
		}
	}

	SoilMesh = FGTAMeshHelper::AddBox(this, SceneRoot, FVector(312.0f, 172.0f, 12.0f), FVector(0.0f, 0.0f, 40.0f), FRotator::ZeroRotator, SoilMat, false);
}

void ACropPlot::ClearPlantVisuals()
{
	for (USceneComponent* Comp : PlantComponents)
	{
		if (IsValid(Comp))
		{
			Comp->DestroyComponent();
		}
	}
	PlantComponents.Empty();
	DestroyChildComponents(PlantsRoot);
}

void ACropPlot::RebuildPlantVisuals(bool bAnimatePop)
{
	ClearPlantVisuals();

	// Darken rich soil when watered
	if (SoilMat)
	{
		const FLinearColor SoilCol = bWatered ? FLinearColor(0.15f, 0.09f, 0.05f) : FLinearColor(0.34f, 0.24f, 0.16f);
		SoilMat->SetVectorParameterValue(TEXT("Color"), SoilCol);
	}

	switch (Stage)
	{
		case EGTACropStage::Empty:
			ConfigureFloatingLabel(FVector(0.0f, 0.0f, 165.0f),
				FString::Printf(TEXT("%s\n(Empty Bed - Plant [E])"), *CropName),
				FColor(215, 215, 215), 22.0f);
			break;

		case EGTACropStage::Seeded:
			ConfigureFloatingLabel(FVector(0.0f, 0.0f, 165.0f),
				FString::Printf(TEXT("%s\n%s"), *CropName, bWatered ? TEXT("Growing...") : TEXT("Needs Water [E]")),
				bWatered ? FColor(180, 242, 175) : FColor(255, 198, 86), 22.0f);
			SpawnPlantRow(0.30f, false);
			break;

		case EGTACropStage::Sprouting:
			ConfigureFloatingLabel(FVector(0.0f, 0.0f, 175.0f),
				FString::Printf(TEXT("%s\nSprouting!"), *CropName),
				FColor(140, 245, 140), 23.0f);
			SpawnPlantRow(0.62f, false);
			break;

		case EGTACropStage::Ready:
			ConfigureFloatingLabel(FVector(0.0f, 0.0f, 190.0f),
				FString::Printf(TEXT("* %s *\nREADY TO HARVEST [E]"), *CropName),
				FColor(255, 232, 82), 25.0f);
			SpawnPlantRow(0.98f, true);
			break;
	}

	if (bAnimatePop && Stage != EGTACropStage::Empty && PlantsRoot)
	{
		PopProgress = 0.0f;
		PlantsRoot->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.18f));
	}
	else if (PlantsRoot)
	{
		PopProgress = 1.0f;
		PlantsRoot->SetRelativeScale3D(FVector::OneVector);
	}
}

void ACropPlot::SpawnPlantRow(float HeightScale, bool bShowFruit)
{
	UMaterialInstanceDynamic* LeafMat = FGTAMeshHelper::CreateMaterial(
		this, bIsMedicinal ? FLinearColor(0.14f, 0.56f, 0.22f) : FLinearColor(0.22f, 0.54f, 0.20f));
	UMaterialInstanceDynamic* StemMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.20f, 0.42f, 0.16f));
	UMaterialInstanceDynamic* ColaGlowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.44f, 0.88f, 0.42f), 1.35f);
	UMaterialInstanceDynamic* TomatoMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.14f, 0.10f), 0.15f);
	UMaterialInstanceDynamic* CornMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.82f, 0.20f), 0.15f);
	UMaterialInstanceDynamic* PumpkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.92f, 0.42f, 0.08f));

	const bool bIsPumpkin = CropName.Contains(TEXT("Pumpkin"));
	const bool bIsCorn = CropName.Contains(TEXT("Corn"));

	for (float XPos : { -95.0f, 0.0f, 95.0f })
	{
		for (float YPos : { -42.0f, 42.0f })
		{
			const FVector Base(XPos, YPos, 0.0f);
			if (bIsMedicinal)
			{
				// Sculpted bushy state-licensed medicinal cannabis with 3 tiered fan-leaf whorls & glowing frosty colas
				PlantComponents.Add(FGTAMeshHelper::AddCylinder(
					this, PlantsRoot, 4.2f, 94.0f * HeightScale,
					Base + FVector(0.0f, 0.0f, 47.0f * HeightScale), FRotator::ZeroRotator, StemMat));

				for (int32 Tier = 0; Tier < 3; ++Tier)
				{
					const float TZ = (28.0f + Tier * 26.0f) * HeightScale;
					const float Rad = (38.0f - Tier * 7.0f) * HeightScale;
					for (int32 LeafIdx = 0; LeafIdx < 7; ++LeafIdx)
					{
						const float Ang = (static_cast<float>(LeafIdx) / 7.0f) * TWO_PI + Tier * 0.45f;
						const FVector LeafPos = Base + FVector(FMath::Cos(Ang) * Rad * 0.56f, FMath::Sin(Ang) * Rad * 0.56f, TZ);
						const FRotator LeafRot(-14.0f, FMath::RadiansToDegrees(Ang), 0.0f);
						UStaticMeshComponent* Leaf = FGTAMeshHelper::AddBox(
							this, PlantsRoot, FVector(Rad * 1.15f, 8.5f * HeightScale, 2.5f),
							LeafPos, LeafRot, LeafMat);
						if (Leaf)
						{
							PlantComponents.Add(Leaf);
						}
					}
				}

				if (bShowFruit)
				{
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 11.0f, Base + FVector(0.0f, 0.0f, 98.0f * HeightScale),
						FVector(0.85f, 0.85f, 1.85f), ColaGlowMat));
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 8.0f, Base + FVector(15.0f, 8.0f, 74.0f * HeightScale),
						FVector(0.9f, 0.9f, 1.35f), ColaGlowMat));
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 8.0f, Base + FVector(-14.0f, -9.0f, 72.0f * HeightScale),
						FVector(0.9f, 0.9f, 1.35f), ColaGlowMat));
				}
			}
			else if (bIsPumpkin)
			{
				for (int32 LeafIdx = 0; LeafIdx < 4; ++LeafIdx)
				{
					const float Ang = (static_cast<float>(LeafIdx) / 4.0f) * TWO_PI + 0.35f;
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 16.0f * HeightScale,
						Base + FVector(FMath::Cos(Ang) * 24.0f, FMath::Sin(Ang) * 24.0f, 8.0f),
						FVector(1.45f, 1.25f, 0.32f), LeafMat));
				}
				if (bShowFruit)
				{
					for (int32 Rib = 0; Rib < 3; ++Rib)
					{
						UStaticMeshComponent* Lobe = FGTAMeshHelper::AddSphere(
							this, PlantsRoot, 24.0f, Base + FVector(0.0f, 0.0f, 22.0f),
							FVector(1.18f, 0.86f, 0.80f), PumpkinMat);
						if (Lobe)
						{
							Lobe->SetRelativeRotation(FRotator(0.0f, Rib * 60.0f, 0.0f));
							PlantComponents.Add(Lobe);
						}
					}
					PlantComponents.Add(FGTAMeshHelper::AddCylinder(
						this, PlantsRoot, 3.6f, 15.0f, Base + FVector(0.0f, 0.0f, 43.0f),
						FRotator(12.0f, 0.0f, 8.0f), StemMat));
				}
			}
			else if (bIsCorn)
			{
				PlantComponents.Add(FGTAMeshHelper::AddCylinder(
					this, PlantsRoot, 5.5f, 134.0f * HeightScale,
					Base + FVector(0.0f, 0.0f, 67.0f * HeightScale), FRotator::ZeroRotator, StemMat));
				for (int32 LeafIdx = 0; LeafIdx < 3; ++LeafIdx)
				{
					const float Ang = (static_cast<float>(LeafIdx) / 3.0f) * TWO_PI;
					const FVector BladePos = Base + FVector(FMath::Cos(Ang) * 18.0f, FMath::Sin(Ang) * 18.0f, (45.0f + LeafIdx * 26.0f) * HeightScale);
					PlantComponents.Add(FGTAMeshHelper::AddBox(
						this, PlantsRoot, FVector(38.0f * HeightScale, 7.0f, 2.2f),
						BladePos, FRotator(-26.0f, FMath::RadiansToDegrees(Ang), 0.0f), LeafMat));
				}
				if (bShowFruit)
				{
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 8.5f, Base + FVector(12.0f, 0.0f, 76.0f * HeightScale),
						FVector(0.85f, 0.85f, 2.1f), CornMat));
				}
			}
			else
			{
				// Heirloom Tomatoes: leafy bush + glossy red tomatoes
				PlantComponents.Add(FGTAMeshHelper::AddCylinder(
					this, PlantsRoot, 4.8f, 86.0f * HeightScale,
					Base + FVector(0.0f, 0.0f, 43.0f * HeightScale), FRotator::ZeroRotator, StemMat));
				PlantComponents.Add(FGTAMeshHelper::AddSphere(
					this, PlantsRoot, 25.0f * HeightScale,
					Base + FVector(0.0f, 0.0f, 56.0f * HeightScale), FVector(1.15f, 1.15f, 0.95f), LeafMat));
				PlantComponents.Add(FGTAMeshHelper::AddSphere(
					this, PlantsRoot, 18.0f * HeightScale,
					Base + FVector(12.0f, -8.0f, 42.0f * HeightScale), FVector(1.1f, 1.1f, 0.9f), LeafMat));
				if (bShowFruit)
				{
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 8.8f, Base + FVector(17.0f, 11.0f, 58.0f * HeightScale), FVector(1.05f, 1.05f, 0.88f), TomatoMat));
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 8.5f, Base + FVector(-15.0f, -9.0f, 46.0f * HeightScale), FVector(1.05f, 1.05f, 0.88f), TomatoMat));
					PlantComponents.Add(FGTAMeshHelper::AddSphere(
						this, PlantsRoot, 7.6f, Base + FVector(4.0f, -15.0f, 66.0f * HeightScale), FVector(1.05f, 1.05f, 0.88f), TomatoMat));
				}
			}
		}
	}
}

void ACropPlot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;

	// Natural Blue Ridge breeze sway + pop-up animation
	if (PlantsRoot && Stage != EGTACropStage::Empty)
	{
		if (PopProgress < 1.0f)
		{
			PopProgress = FMath::Min(1.0f, PopProgress + DeltaSeconds * 2.8f);
			const float EaseZ = FMath::InterpEaseOut(0.18f, 1.0f, PopProgress, 2.2f);
			PlantsRoot->SetRelativeScale3D(FVector(1.0f, 1.0f, EaseZ));
		}

		const float WindPitch = FMath::Sin(AnimTime * 2.1f + GetActorLocation().X * 0.01f) * 2.4f;
		const float WindRoll = FMath::Cos(AnimTime * 1.7f + GetActorLocation().Y * 0.01f) * 2.0f;
		PlantsRoot->SetRelativeRotation(FRotator(WindPitch, 0.0f, WindRoll));
	}

	// Real-time growth progression when watered
	if ((Stage == EGTACropStage::Seeded || Stage == EGTACropStage::Sprouting) && bWatered)
	{
		GrowthTimer += DeltaSeconds;
		const float HalfTime = GrowDuration * 0.5f;
		if (Stage == EGTACropStage::Seeded && GrowthTimer >= HalfTime)
		{
			Stage = EGTACropStage::Sprouting;
			RebuildPlantVisuals(true);
		}
		else if (GrowthTimer >= GrowDuration)
		{
			Stage = EGTACropStage::Ready;
			RebuildPlantVisuals(true);
		}
	}
}

int32 ACropPlot::GetSeedCost() const
{
	return bIsMedicinal ? 25 : 15;
}

void ACropPlot::WaterPlot()
{
	if (Stage == EGTACropStage::Seeded || Stage == EGTACropStage::Sprouting)
	{
		bWatered = true;
		RebuildPlantVisuals(true);
	}
}

void ACropPlot::MatureOnNewDay()
{
	if ((Stage == EGTACropStage::Seeded || Stage == EGTACropStage::Sprouting) && bWatered)
	{
		Stage = EGTACropStage::Ready;
		GrowthTimer = GrowDuration;
		RebuildPlantVisuals(true);
	}
}

FString ACropPlot::GetInteractPrompt(AGTAGameState* GS) const
{
	switch (Stage)
	{
		case EGTACropStage::Empty:
			return FString::Printf(TEXT("[E] Plant %s ($%d seeds)"), *CropName, GetSeedCost());

		case EGTACropStage::Seeded:
		case EGTACropStage::Sprouting:
			if (!bWatered)
			{
				return FString::Printf(TEXT("[E] Water %s"), *CropName);
			}
			else
			{
				const int32 RemainSec = FMath::Max(1, FMath::CeilToInt(GrowDuration - GrowthTimer));
				return FString::Printf(TEXT("%s Growing... (%ds -- or Rest on Porch)"), *CropName, RemainSec);
			}

		case EGTACropStage::Ready:
			return FString::Printf(TEXT("[E] Harvest %s (+%d Homestead Pts!)"), *CropName, RewardPoints);
	}
	return TEXT("");
}

void ACropPlot::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (!GS)
	{
		return;
	}

	switch (Stage)
	{
		case EGTACropStage::Empty:
		{
			const int32 Cost = GetSeedCost();
			if (GS->CashBalance < Cost)
			{
				GS->ShowToast(
					TEXT("Need Seed Cash"),
					FString::Printf(TEXT("You need $%d for %s seeds -- do a chore or sell a harvest!"), Cost, *CropName));
				return;
			}
			GS->CashBalance -= Cost;
			Stage = EGTACropStage::Seeded;
			bWatered = true;
			GrowthTimer = 0.0f;
			if (Pappy)
			{
				Pappy->TriggerInteractGesture();
			}
			RebuildPlantVisuals(true);
			GS->ShowToast(
				TEXT("PLANTED & WATERED!"),
				FString::Printf(TEXT("%s planted in Pappy's raised bed!"), *CropName));
			break;
		}

		case EGTACropStage::Seeded:
		case EGTACropStage::Sprouting:
		{
			if (!bWatered)
			{
				if (Pappy)
				{
					Pappy->TriggerInteractGesture();
				}
				WaterPlot();
				GS->ShowToast(
					TEXT("GARDEN WATERED!"),
					FString::Printf(TEXT("%s is soaking up that Blue Ridge sunshine!"), *CropName));
			}
			break;
		}

		case EGTACropStage::Ready:
		{
			if (Pappy)
			{
				Pappy->TriggerInteractGesture();
			}
			GS->RecordCropHarvest(CropName, bIsMedicinal, RewardPoints, CashValue);
			Stage = EGTACropStage::Empty;
			bWatered = false;
			GrowthTimer = 0.0f;
			RebuildPlantVisuals(false);
			break;
		}
	}
}

// ============================================================================
// AChoreStation
// ============================================================================

AChoreStation::AChoreStation()
{
	InteractRadiusCm = 420.0f;
}

void AChoreStation::BeginPlay()
{
	Super::BeginPlay();
	if (!bMarkerBuilt)
	{
		BuildMarker();
	}
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void AChoreStation::InitChore(const FString& InId, const FString& InTitle, int32 InPoints, int32 InCash, bool bInWatersAll, bool bInRestSpot)
{
	ChoreId = InId;
	ChoreTitle = InTitle;
	RewardPoints = InPoints;
	RewardCash = InCash;
	bWatersAllCrops = bInWatersAll;
	bIsRestSpot = bInRestSpot;

	BuildMarker();
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void AChoreStation::BuildMarker()
{
	const FLinearColor RingCol = bIsRestSpot ? FLinearColor(0.32f, 0.85f, 1.0f) : FLinearColor(0.42f, 0.96f, 0.46f);
	if (!MarkerMat)
	{
		MarkerMat = FGTAMeshHelper::CreateMaterial(this, RingCol, 1.6f);
	}
	else
	{
		const float Mult = 2.6f;
		MarkerMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(RingCol.R * Mult, RingCol.G * Mult, RingCol.B * Mult, 1.0f));
	}

	if (!bMarkerBuilt)
	{
		bMarkerBuilt = true;
		MarkerRing = FGTAMeshHelper::AddTorus(this, SceneRoot, 68.0f, 7.0f, 22, 10, FVector(0.0f, 0.0f, 10.0f), FRotator::ZeroRotator, MarkerMat, TEXT("ChoreBeacon"));
	}
}

void AChoreStation::RefreshVisualState(AGTAGameState* GS)
{
	const bool bDoneToday = !bIsRestSpot && GS && GS->CompletedChoresToday.Contains(ChoreId);
	bCachedDoneToday = bDoneToday;

	if (bIsRestSpot)
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 195.0f), TEXT("FARMHOUSE PORCH\nRest & Start New Day [E]"), FColor(178, 240, 255), 25.0f);
		if (MarkerRing)
		{
			MarkerRing->SetVisibility(true);
		}
	}
	else if (bDoneToday)
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 185.0f),
			FString::Printf(TEXT("[DONE] %s\n(Completed Today)"), *ChoreTitle),
			FColor(168, 174, 180), 22.0f);
		if (MarkerRing)
		{
			MarkerRing->SetVisibility(false);
		}
	}
	else
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 185.0f),
			FString::Printf(TEXT("CHORE: %s\n+%d Pts [E]"), *ChoreTitle, RewardPoints),
			FColor(135, 255, 145), 24.0f);
		if (MarkerRing)
		{
			MarkerRing->SetVisibility(true);
		}
	}
}

void AChoreStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;

	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			const bool bNowDone = !bIsRestSpot && GS->CompletedChoresToday.Contains(ChoreId);
			if (bNowDone != bCachedDoneToday)
			{
				RefreshVisualState(GS);
			}
		}
	}

	if (MarkerRing && MarkerRing->IsVisible())
	{
		const float BobZ = 10.0f + FMath::Sin(AnimTime * 3.0f) * 4.0f;
		const float Pulse = 1.0f + FMath::Sin(AnimTime * 2.6f) * 0.07f;
		MarkerRing->SetRelativeLocation(FVector(0.0f, 0.0f, BobZ));
		MarkerRing->SetRelativeScale3D(FVector(Pulse, Pulse, 1.0f));
	}
}

FString AChoreStation::GetInteractPrompt(AGTAGameState* GS) const
{
	if (bIsRestSpot)
	{
		return TEXT("[E] Rest on Farmhouse Porch (Advance to Next Morning & Grow Crops)");
	}
	if (GS && GS->CompletedChoresToday.Contains(ChoreId))
	{
		return FString::Printf(TEXT("%s -- Done Today! (Rest on Farmhouse Porch for Next Day)"), *ChoreTitle);
	}
	return FString::Printf(TEXT("[E] Do Chore: %s (+%d Homestead Pts)"), *ChoreTitle, RewardPoints);
}

void AChoreStation::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (!GS)
	{
		return;
	}

	if (Pappy)
	{
		Pappy->TriggerInteractGesture();
	}

	UWorld* World = GetWorld();

	if (bIsRestSpot)
	{
		GS->AdvanceNewDay();
		if (World)
		{
			for (TActorIterator<ACropPlot> It(World); It; ++It)
			{
				if (ACropPlot* Plot = *It)
				{
					Plot->MatureOnNewDay();
				}
			}
		}
		return;
	}

	if (GS->CompleteChore(ChoreId, ChoreTitle, RewardPoints, RewardCash))
	{
		if (bWatersAllCrops && World)
		{
			int32 WateredCount = 0;
			for (TActorIterator<ACropPlot> It(World); It; ++It)
			{
				if (ACropPlot* Plot = *It)
				{
					Plot->WaterPlot();
					WateredCount++;
				}
			}
			if (WateredCount > 0)
			{
				GS->BroadcastShoutout(TEXT("Pappy"),
					FString::Printf(TEXT("Pumped fresh well water across all %d garden beds!"), WateredCount));
			}
		}
	}

	RefreshVisualState(GS);
}

// ============================================================================
// AJunkTrailer
// ============================================================================

AJunkTrailer::AJunkTrailer()
{
	InteractRadiusCm = 520.0f;
}

void AJunkTrailer::BeginPlay()
{
	Super::BeginPlay();
	if (!bVisualsBuilt)
	{
		BuildTrailerVisuals();
		bVisualsBuilt = true;
	}
	if (UWorld* World = GetWorld())
	{
		RefreshLabelState(World->GetGameState<AGTAGameState>());
	}
}

void AJunkTrailer::BuildTrailerVisuals()
{
	UMaterialInstanceDynamic* SteelMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.30f, 0.32f, 0.35f));
	UMaterialInstanceDynamic* WoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.50f, 0.34f, 0.18f));
	UMaterialInstanceDynamic* CrateMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.68f, 0.52f, 0.32f));
	UMaterialInstanceDynamic* TireMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.10f, 0.10f, 0.11f));
	UMaterialInstanceDynamic* TarpMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.44f, 0.68f));
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.90f, 0.92f), 0.2f);

	// Long tandem-axle steel trailer frame, hitch tongue, and wooden slatted walls (+X = length)
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(540.0f, 255.0f, 22.0f), FVector(0.0f, 0.0f, 62.0f), FRotator::ZeroRotator, SteelMat, true);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(165.0f, 22.0f, 14.0f), FVector(345.0f, 0.0f, 58.0f), FRotator::ZeroRotator, SteelMat, false);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(540.0f, 12.0f, 88.0f), FVector(0.0f, -122.0f, 114.0f), FRotator::ZeroRotator, WoodMat, true);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(540.0f, 12.0f, 88.0f), FVector(0.0f, 122.0f, 114.0f), FRotator::ZeroRotator, WoodMat, true);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(12.0f, 255.0f, 88.0f), FVector(-266.0f, 0.0f, 114.0f), FRotator::ZeroRotator, WoodMat, true);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(12.0f, 255.0f, 88.0f), FVector(266.0f, 0.0f, 114.0f), FRotator::ZeroRotator, WoodMat, true);

	// Tandem trailer wheels with torus treads & chrome hubs
	for (float SideY : { -134.0f, 134.0f })
	{
		for (float AxleX : { -55.0f, 55.0f })
		{
			FGTAMeshHelper::AddTorus(this, SceneRoot, 26.0f, 10.0f, 18, 10, FVector(AxleX, SideY, 36.0f), FRotator(0.0f, 0.0f, 90.0f), TireMat);
			FGTAMeshHelper::AddCylinder(this, SceneRoot, 17.0f, 18.0f, FVector(AxleX, SideY, 36.0f), FRotator(0.0f, 0.0f, 90.0f), ChromeMat);
		}
	}

	// Overflowing wooden crates, draped blue tarp, spare VW tire & chrome hubcap
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(120.0f, 110.0f, 95.0f), FVector(145.0f, -45.0f, 120.0f), FRotator(0.0f, 8.0f, 0.0f), CrateMat);
	FGTAMeshHelper::AddBox(this, SceneRoot, FVector(110.0f, 95.0f, 115.0f), FVector(75.0f, 50.0f, 130.0f), FRotator(4.0f, -12.0f, 0.0f), WoodMat);
	FGTAMeshHelper::AddSphere(this, SceneRoot, 90.0f, FVector(-95.0f, 0.0f, 120.0f), FVector(1.18f, 1.06f, 0.72f), TarpMat);
	FGTAMeshHelper::AddTorus(this, SceneRoot, 26.0f, 9.0f, 18, 10, FVector(-175.0f, 75.0f, 155.0f), FRotator(18.0f, 0.0f, 75.0f), TireMat);
	FGTAMeshHelper::AddSphere(this, SceneRoot, 24.0f, FVector(-185.0f, -72.0f, 165.0f), FVector(0.28f, 1.0f, 1.0f), ChromeMat);

	// Iconic visible antiques peeking right out of the trailer!
	USceneComponent* LampAnchor = NewObject<USceneComponent>(this, TEXT("PeekingLampAnchor"));
	LampAnchor->SetRelativeLocation(FVector(140.0f, -52.0f, 168.0f));
	LampAnchor->SetupAttachment(SceneRoot);
	LampAnchor->RegisterComponent();
	FGTAMeshHelper::BuildAntiqueVisual(this, LampAnchor, TEXT("tiffany_dragonfly_lamp_1912"), 0.85f);

	USceneComponent* ClockAnchor = NewObject<USceneComponent>(this, TEXT("PeekingClockAnchor"));
	ClockAnchor->SetRelativeLocation(FVector(48.0f, 55.0f, 156.0f));
	ClockAnchor->SetRelativeRotation(FRotator(0.0f, 35.0f, 12.0f));
	ClockAnchor->SetupAttachment(SceneRoot);
	ClockAnchor->RegisterComponent();
	FGTAMeshHelper::BuildAntiqueVisual(this, ClockAnchor, TEXT("atomic_starburst_clock_1958"), 0.78f);
}

void AJunkTrailer::RefreshLabelState(AGTAGameState* GS)
{
	const bool bRummaged = GS && GS->bTrailerRummagedToday;
	bCachedRummagedToday = bRummaged;

	if (bRummaged)
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 285.0f), TEXT("TRAILER FULL OF STUFF\n(Checked Today)"), FColor(182, 186, 192), 25.0f);
	}
	else
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 285.0f), TEXT("TRAILER FULL OF STUFF\nRummage for Treasures [E]"), FColor(255, 224, 88), 27.0f);
	}
}

void AJunkTrailer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			if (GS->bTrailerRummagedToday != bCachedRummagedToday)
			{
				RefreshLabelState(GS);
			}
		}
	}
}

FString AJunkTrailer::GetInteractPrompt(AGTAGameState* GS) const
{
	if (GS && GS->bTrailerRummagedToday)
	{
		return TEXT("Pappy's Packed Trailer -- Already Rummaged Today (Rest on Porch to Restock)");
	}
	return TEXT("[E] Rummage Pappy's Trailer Full of Stuff (Daily Surprise Find!)");
}

void AJunkTrailer::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (!GS)
	{
		return;
	}

	if (GS->bTrailerRummagedToday)
	{
		GS->ShowToast(TEXT("Trailer Already Searched Today"),
			TEXT("Rest on the Farmhouse Porch for tomorrow's hidden treasures!"));
		return;
	}

	if (Pappy)
	{
		Pappy->TriggerInteractGesture();
	}

	GS->bTrailerRummagedToday = true;
	const int32 Slot = FindIndex % 4;
	FindIndex++;

	switch (Slot)
	{
		case 0:
		{
			FAntiqueItemData Item;
			Item.AntiqueId = TEXT("cream_leather_lockbox_1952");
			Item.DisplayName = TEXT("1952 Cream Leather Collector's Lockbox");
			Item.RestoredValue = 680;
			Item.Condition = 0.90f;
			Item.bIsRestored = false;
			Item.PappyNote = TEXT("Buried right behind three spare VW hubcaps!");
			GS->ShopInventory.Add(Item);
			GS->HomesteadPoints += 25;
			GS->ShowToast(TEXT("DUG UP A FORGOTTEN LOCKBOX!"),
				TEXT("Found a 1952 Cream Leather Lockbox behind three vintage VW hubcaps! Added to Shop Inventory (+25 Pts)!"));
			break;
		}
		case 1:
		{
			GS->HomesteadPoints += 45;
			GS->CashBalance += 90;
			GS->ShowToast(TEXT("SPARE AIR-COOLED VW PARTS!"),
				TEXT("Unearthed an original 1965 VW chrome roof-rack bracket and $90 in vintage silver dimes (+45 Homestead Pts)!"));
			break;
		}
		case 2:
		{
			FAntiqueItemData Item;
			Item.AntiqueId = TEXT("tiffany_dragonfly_lamp_1912");
			Item.DisplayName = TEXT("1912 Tiffany Dragonfly Table Lamp");
			Item.RestoredValue = 1150;
			Item.Condition = 0.92f;
			Item.bIsRestored = false;
			Item.PappyNote = TEXT("Wrapped safe in an old quilted moving blanket!");
			GS->ShopInventory.Add(Item);
			GS->HomesteadPoints += 25;
			GS->ShowToast(TEXT("TRAILER TREASURE DISCOVERY!"),
				TEXT("Wrapped in an old moving blanket -- a genuine Tiffany Dragonfly Lamp! Sent to Pappy's Shop Inventory!"));
			break;
		}
		default:
		{
			GS->HomesteadPoints += 55;
			GS->CashBalance += 125;
			GS->ShowToast(TEXT("BOX OF MID-CENTURY CURIOSITIES!"),
				TEXT("Sorted a crate of vintage brass clock gears & VW Bus emblems (+$125 & +55 Homestead Pts)!"));
			break;
		}
	}

	RefreshLabelState(GS);
}

// ============================================================================
// AHieroglyphPanel
// ============================================================================

AHieroglyphPanel::AHieroglyphPanel()
{
	InteractRadiusCm = 460.0f;

	GlyphRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GlyphRoot"));
	GlyphRoot->SetupAttachment(SceneRoot);

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(SceneRoot);
	GlowLight->SetLightColor(FLinearColor(1.0f, 0.74f, 0.26f));
	GlowLight->SetIntensity(3200.0f);
	GlowLight->SetAttenuationRadius(950.0f);
	GlowLight->SetCastShadows(false);
	GlowLight->SetRelativeLocation(FVector(110.0f, 0.0f, 160.0f));
}

void AHieroglyphPanel::BeginPlay()
{
	Super::BeginPlay();
	if (!bStoneBuilt)
	{
		RebuildStoneAndGlyphs();
	}
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void AHieroglyphPanel::InitGlyph(const FString& InClueId, const FString& InSymbolType)
{
	ClueId = InClueId;
	SymbolType = InSymbolType;

	RebuildStoneAndGlyphs();
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void AHieroglyphPanel::RebuildStoneAndGlyphs()
{
	if (!bStoneBuilt)
	{
		bStoneBuilt = true;
		UMaterialInstanceDynamic* StoneMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.30f, 0.25f, 0.20f));

		// Carved stone monolith (+X = front carving face, Y = width, Z = height) flanked by boulders
		FGTAMeshHelper::AddBox(this, SceneRoot, FVector(56.0f, 320.0f, 280.0f), FVector(0.0f, 0.0f, 150.0f), FRotator::ZeroRotator, StoneMat, true);
		FGTAMeshHelper::AddBoulder(this, SceneRoot, 85.0f, FVector(0.90f, 1.10f, 0.75f), 19, FVector(10.0f, -175.0f, 45.0f), StoneMat, true);
		FGTAMeshHelper::AddBoulder(this, SceneRoot, 85.0f, FVector(0.90f, 1.10f, 0.75f), 27, FVector(10.0f, 175.0f, 45.0f), StoneMat, true);
		FGTAMeshHelper::AddBoulder(this, SceneRoot, 95.0f, FVector(0.80f, 2.10f, 0.55f), 33, FVector(0.0f, 0.0f, 295.0f), StoneMat, false);
	}

	DestroyChildComponents(GlyphRoot);

	if (!GlyphMat)
	{
		GlyphMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.74f, 0.18f), 2.2f);
	}

	// Raised glowing HDR 3D reliefs on the front (+X = +31cm) stone face
	if (SymbolType == TEXT("water_serpent"))
	{
		for (int32 Idx = 0; Idx < 6; ++Idx)
		{
			const float YPos = -100.0f + Idx * 40.0f;
			const float ZPos = 148.0f + ((Idx % 2 == 0) ? 20.0f : -20.0f);
			const float RollDeg = (Idx % 2 == 0) ? 30.0f : -30.0f;
			FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 48.0f, 11.0f), FVector(31.0f, YPos, ZPos), FRotator(0.0f, 0.0f, RollDeg), GlyphMat);
		}
		FGTAMeshHelper::AddSphere(this, GlyphRoot, 16.0f, FVector(31.0f, 120.0f, 148.0f), FVector(0.6f, 1.0f, 1.0f), GlyphMat);
	}
	else if (SymbolType == TEXT("starburst_bear"))
	{
		// 8-ray glowing starburst sky + carved bear paw print
		for (int32 Idx = 0; Idx < 8; ++Idx)
		{
			const float Ang = (static_cast<float>(Idx) / 8.0f) * TWO_PI;
			const float YPos = -50.0f + FMath::Cos(Ang) * 36.0f;
			const float ZPos = 178.0f + FMath::Sin(Ang) * 36.0f;
			FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(9.0f, 68.0f, 8.0f), FVector(31.0f, YPos, ZPos), FRotator(0.0f, 0.0f, FMath::RadiansToDegrees(Ang)), GlyphMat);
		}
		FGTAMeshHelper::AddSphere(this, GlyphRoot, 26.0f, FVector(31.0f, 68.0f, 126.0f), FVector(0.35f, 1.10f, 0.85f), GlyphMat);
		for (int32 Toe = 0; Toe < 4; ++Toe)
		{
			const float ToeY = 38.0f + Toe * 20.0f;
			const float ToeZ = 166.0f + ((Toe == 1 || Toe == 2) ? 7.0f : 0.0f);
			FGTAMeshHelper::AddSphere(this, GlyphRoot, 9.0f, FVector(31.0f, ToeY, ToeZ), FVector(0.5f, 1.0f, 1.0f), GlyphMat);
		}
	}
	else if (SymbolType == TEXT("great_owl"))
	{
		// Great Owl outstretched wings + twin glowing eyes + living flame
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 162.0f, 12.0f), FVector(31.0f, 0.0f, 196.0f), FRotator::ZeroRotator, GlyphMat);
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 96.0f, 10.0f), FVector(31.0f, -72.0f, 152.0f), FRotator(0.0f, 0.0f, 48.0f), GlyphMat);
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 96.0f, 10.0f), FVector(31.0f, 72.0f, 152.0f), FRotator(0.0f, 0.0f, -48.0f), GlyphMat);
		FGTAMeshHelper::AddCylinder(this, GlyphRoot, 16.0f, 9.0f, FVector(31.0f, -28.0f, 174.0f), FRotator(90.0f, 0.0f, 0.0f), GlyphMat);
		FGTAMeshHelper::AddCylinder(this, GlyphRoot, 16.0f, 9.0f, FVector(31.0f, 28.0f, 174.0f), FRotator(90.0f, 0.0f, 0.0f), GlyphMat);
		FGTAMeshHelper::AddCone(this, GlyphRoot, 22.0f, 58.0f, FVector(31.0f, 0.0f, 114.0f), FRotator::ZeroRotator, GlyphMat);
	}
	else
	{
		// Default: three_peaks — Three Blue Ridge mountain peaks + radiant sun above
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 92.0f, 10.0f), FVector(31.0f, -76.0f, 112.0f), FRotator(0.0f, 0.0f, 52.0f), GlyphMat);
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 92.0f, 10.0f), FVector(31.0f, -24.0f, 112.0f), FRotator(0.0f, 0.0f, -52.0f), GlyphMat);
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 112.0f, 10.0f), FVector(31.0f, 26.0f, 122.0f), FRotator(0.0f, 0.0f, 56.0f), GlyphMat);
		FGTAMeshHelper::AddBox(this, GlyphRoot, FVector(10.0f, 112.0f, 10.0f), FVector(31.0f, 78.0f, 122.0f), FRotator(0.0f, 0.0f, -56.0f), GlyphMat);
		FGTAMeshHelper::AddCylinder(this, GlyphRoot, 28.0f, 9.0f, FVector(31.0f, 0.0f, 218.0f), FRotator(90.0f, 0.0f, 0.0f), GlyphMat);
	}
}

bool AHieroglyphPanel::IsClueDecoded(AGTAGameState* GS) const
{
	if (!GS)
	{
		return false;
	}
	for (const FHieroglyphClueData& Clue : GS->CavernClues)
	{
		if (Clue.ClueId == ClueId)
		{
			return Clue.bDecoded;
		}
	}
	return false;
}

FString AHieroglyphPanel::GetClueTitle(AGTAGameState* GS) const
{
	if (GS)
	{
		for (const FHieroglyphClueData& Clue : GS->CavernClues)
		{
			if (Clue.ClueId == ClueId)
			{
				return Clue.Title;
			}
		}
	}
	return TEXT("Ancient Hieroglyphic");
}

void AHieroglyphPanel::RefreshVisualState(AGTAGameState* GS)
{
	const bool bDecoded = IsClueDecoded(GS);
	bCachedDecoded = bDecoded;
	const FString Title = GetClueTitle(GS);

	if (bDecoded)
	{
		ConfigureFloatingLabel(FVector(20.0f, 0.0f, 330.0f),
			FString::Printf(TEXT("[DECODED] %s"), *Title),
			FColor(140, 255, 184), 26.0f);
		if (GlyphMat)
		{
			GlyphMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.4f, 3.4f, 2.2f, 1.0f));
		}
		if (GlowLight)
		{
			GlowLight->SetLightColor(FLinearColor(0.45f, 1.0f, 0.72f));
		}
	}
	else
	{
		ConfigureFloatingLabel(FVector(20.0f, 0.0f, 330.0f),
			FString::Printf(TEXT("* %s *\nInspect with Loupe [E]"), *Title),
			FColor(255, 214, 82), 26.0f);
		if (GlyphMat)
		{
			GlyphMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(3.1f, 2.35f, 0.56f, 1.0f));
		}
		if (GlowLight)
		{
			GlowLight->SetLightColor(FLinearColor(1.0f, 0.74f, 0.26f));
		}
	}
}

void AHieroglyphPanel::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;

	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			const bool bNowDecoded = IsClueDecoded(GS);
			if (bNowDecoded != bCachedDecoded)
			{
				RefreshVisualState(GS);
			}
		}
	}

	if (GlowLight)
	{
		const float BaseIntensity = bCachedDecoded ? 4600.0f : 2600.0f;
		GlowLight->SetIntensity(BaseIntensity + FMath::Sin(AnimTime * 2.8f) * 650.0f);
	}
}

FString AHieroglyphPanel::GetInteractPrompt(AGTAGameState* GS) const
{
	const FString Title = GetClueTitle(GS);
	if (IsClueDecoded(GS))
	{
		return FString::Printf(TEXT("[E] Re-read %s (Decoded)"), *Title);
	}
	return FString::Printf(TEXT("[E] Inspect & Decode %s with Pappy's Loupe"), *Title);
}

void AHieroglyphPanel::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (Pappy)
	{
		Pappy->TriggerInteractGesture();
	}
	if (GS)
	{
		GS->DecodeClue(ClueId);
		RefreshVisualState(GS);
	}
}

// ============================================================================
// ACavePortal
// ============================================================================

ACavePortal::ACavePortal()
{
	InteractRadiusCm = 480.0f;

	PortalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PortalLight"));
	PortalLight->SetupAttachment(SceneRoot);
	PortalLight->SetLightColor(FLinearColor(0.24f, 0.84f, 0.88f));
	PortalLight->SetIntensity(4400.0f);
	PortalLight->SetAttenuationRadius(1250.0f);
	PortalLight->SetCastShadows(false);
	PortalLight->SetRelativeLocation(FVector(110.0f, 0.0f, 220.0f));
}

void ACavePortal::BeginPlay()
{
	Super::BeginPlay();
	if (!bArchBuilt)
	{
		BuildArchway();
	}
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void ACavePortal::InitPortal(const FString& InTitle, const FString& InVerb, const FVector& InDest, const FString& InZone, bool bInRequiresAllClues)
{
	PortalTitle = InTitle;
	PromptVerb = InVerb;
	DestinationPos = InDest;
	TargetZone = InZone;
	bRequiresAllClues = bInRequiresAllClues;

	if (!bArchBuilt)
	{
		BuildArchway();
	}
	if (UWorld* World = GetWorld())
	{
		RefreshVisualState(World->GetGameState<AGTAGameState>());
	}
}

void ACavePortal::BuildArchway()
{
	bArchBuilt = true;

	UMaterialInstanceDynamic* RockMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.32f, 0.29f, 0.26f));
	VeilMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.80f, 0.84f), 2.0f);

	// Sculpted megalithic boulder archway (open center doorway along X, pillars at Y = +-215cm)
	const float PillarHeights[3] = { 90.0f, 220.0f, 350.0f };
	for (int32 Idx = 0; Idx < 3; ++Idx)
	{
		const float PZ = PillarHeights[Idx];
		FGTAMeshHelper::AddBoulder(this, SceneRoot, 95.0f, FVector(1.15f, 0.95f, 0.95f), Idx * 11 + 3, FVector(0.0f, -215.0f, PZ), RockMat, true);
		FGTAMeshHelper::AddBoulder(this, SceneRoot, 95.0f, FVector(1.15f, 0.95f, 0.95f), Idx * 11 + 9, FVector(0.0f, 215.0f, PZ), RockMat, true);
	}
	FGTAMeshHelper::AddBoulder(this, SceneRoot, 135.0f, FVector(1.05f, 2.35f, 0.75f), 42, FVector(0.0f, 0.0f, 465.0f), RockMat, true);

	// Glowing energy veil inside the archway
	VeilMesh = FGTAMeshHelper::AddBox(this, SceneRoot, FVector(20.0f, 310.0f, 385.0f), FVector(0.0f, 0.0f, 200.0f), FRotator::ZeroRotator, VeilMat, false, TEXT("PortalVeil"));
}

bool ACavePortal::IsLocked(AGTAGameState* GS) const
{
	return bRequiresAllClues && (!GS || !GS->bSanctuaryUnlocked);
}

void ACavePortal::RefreshVisualState(AGTAGameState* GS)
{
	const bool bLocked = IsLocked(GS);
	const int32 DecodedCount = GS ? GS->GetDecodedClueCount() : 0;
	bCachedLocked = bLocked;
	CachedDecodedCount = DecodedCount;

	if (bLocked)
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 575.0f),
			FString::Printf(TEXT("[LOCKED] %s\n(Decode 4 Hieroglyphics: %d/4)"), *PortalTitle, DecodedCount),
			FColor(245, 135, 92), 30.0f);
		if (VeilMat)
		{
			VeilMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.34f, 0.16f, 1.0f));
		}
		if (PortalLight)
		{
			PortalLight->SetLightColor(FLinearColor(0.95f, 0.45f, 0.22f));
		}
	}
	else
	{
		const FLinearColor OpenCol = bRequiresAllClues
			? FLinearColor(1.0f, 0.86f, 0.30f)
			: FLinearColor(0.24f, 0.84f, 0.88f);
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 575.0f),
			FString::Printf(TEXT("* %s *\n%s [E]"), *PortalTitle, *PromptVerb),
			bRequiresAllClues ? FColor(255, 234, 110) : FColor(140, 245, 255), 30.0f);
		if (VeilMat)
		{
			const float Mult = 2.8f;
			VeilMat->SetVectorParameterValue(TEXT("Color"), FLinearColor(OpenCol.R * Mult, OpenCol.G * Mult, OpenCol.B * Mult, 1.0f));
		}
		if (PortalLight)
		{
			PortalLight->SetLightColor(OpenCol);
		}
	}
}

void ACavePortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;

	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			const bool bNowLocked = IsLocked(GS);
			const int32 NowDecoded = GS->GetDecodedClueCount();
			if (bNowLocked != bCachedLocked || NowDecoded != CachedDecodedCount)
			{
				RefreshVisualState(GS);
			}
		}
	}

	if (PortalLight)
	{
		const float BaseIntensity = bCachedLocked ? 1800.0f : 4800.0f;
		PortalLight->SetIntensity(BaseIntensity + FMath::Sin(AnimTime * 2.6f) * 800.0f);
	}
}

FString ACavePortal::GetInteractPrompt(AGTAGameState* GS) const
{
	if (IsLocked(GS))
	{
		const int32 DecodedCount = GS ? GS->GetDecodedClueCount() : 0;
		return FString::Printf(TEXT("LOCKED: %s -- Decode all 4 Ancient Hieroglyphics first (%d/4)"), *PortalTitle, DecodedCount);
	}
	return FString::Printf(TEXT("[E] %s (%s)"), *PromptVerb, *PortalTitle);
}

void ACavePortal::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	if (!Pappy || !GS)
	{
		return;
	}

	if (IsLocked(GS))
	{
		GS->ShowToast(
			FString::Printf(TEXT("ANCIENT SUN-STONE SEAL LOCKED (%d/4 CLUES)"), GS->GetDecodedClueCount()),
			FString::Printf(TEXT("Next Hint: %s"), *GS->GetLatestClueHint()));
		return;
	}

	// Exit vintage VW cleanly before stepping through the cave portal
	if (Pappy->ActiveVehicle && Pappy->ActiveVehicle->bIsPlayerDriving)
	{
		Pappy->ActiveVehicle->ExitDriverSeat();
	}

	Pappy->SetActorLocation(DestinationPos, false, nullptr, ETeleportType::TeleportPhysics);
	Pappy->SetCavernLanternEnabled(TargetZone == TEXT("CAVERN"));

	GS->CurrentZone = TargetZone;
	if (TargetZone == TEXT("CAVERN"))
	{
		GS->CurrentDistrictName = TEXT("Whispering Hollow Cavern");
	}
	else if (TargetZone == TEXT("SANCTUARY"))
	{
		GS->CurrentDistrictName = TEXT("Sanctuary of the Whispering Valley");
	}
	else
	{
		GS->CurrentDistrictName = TEXT("Pappy's 1910 Blue Ridge Homestead");
	}

	if (UWorld* World = GetWorld())
	{
		if (ASanPatinaWorldBuilder* WorldBuilder = Cast<ASanPatinaWorldBuilder>(
			UGameplayStatics::GetActorOfClass(World, ASanPatinaWorldBuilder::StaticClass())))
		{
			WorldBuilder->ApplyZoneAtmosphere(TargetZone);
		}
	}

	GS->ShowToast(PortalTitle, FString::Printf(TEXT("Arrived at %s!"), *GS->CurrentDistrictName));
}

// ============================================================================
// ASanctuaryElder
// ============================================================================

ASanctuaryElder::ASanctuaryElder()
{
	InteractRadiusCm = 460.0f;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("ElderRig"));
	BodyRoot->SetupAttachment(SceneRoot);

	HeadPivot = CreateDefaultSubobject<USceneComponent>(TEXT("HeadPivot"));
	HeadPivot->SetRelativeLocation(FVector(0.0f, 0.0f, 156.0f));
	HeadPivot->SetupAttachment(BodyRoot);

	LeftArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeftArmPivot"));
	LeftArmPivot->SetRelativeLocation(FVector(0.0f, -34.0f, 136.0f));
	LeftArmPivot->SetupAttachment(BodyRoot);

	RightArmPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RightArmPivot"));
	RightArmPivot->SetRelativeLocation(FVector(0.0f, 34.0f, 136.0f));
	RightArmPivot->SetRelativeRotation(FRotator(35.0f, 0.0f, -10.0f));
	RightArmPivot->SetupAttachment(BodyRoot);

	StaffCrystalLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("StaffCrystalLight"));
	StaffCrystalLight->SetLightColor(FLinearColor(0.20f, 0.88f, 0.90f));
	StaffCrystalLight->SetIntensity(2200.0f);
	StaffCrystalLight->SetAttenuationRadius(700.0f);
	StaffCrystalLight->SetCastShadows(false);
	StaffCrystalLight->SetRelativeLocation(FVector(26.0f, 46.0f, 208.0f));
	StaffCrystalLight->SetupAttachment(BodyRoot);
}

void ASanctuaryElder::BeginPlay()
{
	Super::BeginPlay();
	if (!bVisualsBuilt)
	{
		BuildElderVisuals();
		bVisualsBuilt = true;
	}
	if (UWorld* World = GetWorld())
	{
		RefreshLabelState(World->GetGameState<AGTAGameState>());
	}
}

void ASanctuaryElder::BuildElderVisuals()
{
	UMaterialInstanceDynamic* SkinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.68f, 0.47f, 0.34f));
	UMaterialInstanceDynamic* RobeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.76f, 0.36f, 0.20f));
	UMaterialInstanceDynamic* ShawlMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.92f, 0.84f, 0.68f));
	UMaterialInstanceDynamic* TurquoiseMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.80f, 0.82f), 1.5f);
	UMaterialInstanceDynamic* HairMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.86f, 0.88f));
	UMaterialInstanceDynamic* WoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.26f, 0.14f));
	UMaterialInstanceDynamic* EyeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.12f, 0.10f, 0.10f));

	// Lathed terracotta woven robe & cream ceremonial shawl
	const TArray<FVector2D> RobeProfile = {
		FVector2D(44.0f, 0.0f),
		FVector2D(40.0f, 45.0f),
		FVector2D(32.0f, 92.0f),
		FVector2D(34.0f, 124.0f),
		FVector2D(24.0f, 144.0f),
		FVector2D(12.0f, 148.0f),
		FVector2D(0.0f, 148.0f)
	};
	FGTAMeshHelper::AddLathe(this, BodyRoot, RobeProfile, 22, FVector::ZeroVector, FVector::OneVector, RobeMat, true);

	const TArray<FVector2D> ShawlProfile = {
		FVector2D(39.0f, 106.0f),
		FVector2D(37.0f, 132.0f),
		FVector2D(26.0f, 145.0f),
		FVector2D(13.0f, 149.0f)
	};
	FGTAMeshHelper::AddLathe(this, BodyRoot, ShawlProfile, 20, FVector::ZeroVector, FVector::OneVector, ShawlMat);

	// Turquoise collar & ceremonial sash rings
	FGTAMeshHelper::AddTorus(this, BodyRoot, 16.5f, 3.0f, 18, 8, FVector(0.0f, 0.0f, 144.0f), FRotator::ZeroRotator, TurquoiseMat);
	FGTAMeshHelper::AddTorus(this, BodyRoot, 32.5f, 3.2f, 20, 8, FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, TurquoiseMat);

	// Sculpted Head (+X = forward facing), silver hair crown, twin braids & turquoise headband
	FGTAMeshHelper::AddCylinder(this, HeadPivot, 8.2f, 14.0f, FVector(0.0f, 0.0f, -2.0f), FRotator::ZeroRotator, SkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 18.5f, FVector(0.0f, 0.0f, 12.0f), FVector(0.98f, 0.92f, 1.08f), SkinMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 3.2f, FVector(17.5f, 0.0f, 11.0f), FVector(0.8f, 0.65f, 1.25f), SkinMat);
	for (float EyeY : { -5.8f, 5.8f })
	{
		FGTAMeshHelper::AddSphere(this, HeadPivot, 1.8f, FVector(16.5f, EyeY, 15.0f), FVector::OneVector, EyeMat);
	}
	FGTAMeshHelper::AddTorus(this, HeadPivot, 18.0f, 2.2f, 20, 8, FVector(0.0f, 0.0f, 21.0f), FRotator::ZeroRotator, TurquoiseMat);
	FGTAMeshHelper::AddSphere(this, HeadPivot, 19.0f, FVector(-4.0f, 0.0f, 18.0f), FVector(1.05f, 1.02f, 0.86f), HairMat);
	for (float BraidY : { -15.5f, 15.5f })
	{
		FGTAMeshHelper::AddCylinder(this, HeadPivot, 5.2f, 54.0f, FVector(5.0f, BraidY, -10.0f), FRotator(-10.0f, 0.0f, BraidY * 0.45f), HairMat);
	}

	// Articulated Arms
	FGTAMeshHelper::AddCylinder(this, LeftArmPivot, 8.0f, 46.0f, FVector(0.0f, -3.0f, -22.0f), FRotator(0.0f, 0.0f, 12.0f), RobeMat);
	FGTAMeshHelper::AddSphere(this, LeftArmPivot, 6.2f, FVector(0.0f, -6.0f, -46.0f), FVector::OneVector, SkinMat);

	FGTAMeshHelper::AddCylinder(this, RightArmPivot, 8.0f, 46.0f, FVector(0.0f, 0.0f, -22.0f), FRotator::ZeroRotator, RobeMat);
	FGTAMeshHelper::AddSphere(this, RightArmPivot, 6.2f, FVector(0.0f, 0.0f, -46.0f), FVector::OneVector, SkinMat);

	// Carved cedar staff topped with glowing turquoise crystal
	FGTAMeshHelper::AddCylinder(this, BodyRoot, 3.8f, 202.0f, FVector(26.0f, 46.0f, 101.0f), FRotator::ZeroRotator, WoodMat);
	FGTAMeshHelper::AddSphere(this, BodyRoot, 10.5f, FVector(26.0f, 46.0f, 208.0f), FVector(0.85f, 0.85f, 1.38f), TurquoiseMat);
}

void ASanctuaryElder::RefreshLabelState(AGTAGameState* GS)
{
	const bool bClaimed = GS && GS->bElderBlessingClaimed;
	bCachedBlessingClaimed = bClaimed;

	if (bClaimed)
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 250.0f), TEXT("ELDER TALA\nFriend of Pappy [E]"), FColor(152, 245, 198), 26.0f);
	}
	else
	{
		ConfigureFloatingLabel(FVector(0.0f, 0.0f, 250.0f), TEXT("* ELDER TALA *\nKeeper of the Hidden Valley [E]"), FColor(255, 224, 88), 27.0f);
	}
}

void ASanctuaryElder::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;
	GreetTimer = FMath::Max(0.0f, GreetTimer - DeltaSeconds);

	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			if (GS->bElderBlessingClaimed != bCachedBlessingClaimed)
			{
				RefreshLabelState(GS);
			}
		}
	}

	// Calm breathing animation
	if (BodyRoot)
	{
		BodyRoot->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f + FMath::Sin(AnimTime * 1.9f) * 0.014f));
	}

	// Warm welcoming hand wave on greet
	if (LeftArmPivot)
	{
		const float GreetWave = FMath::Sin(FMath::Clamp(GreetTimer / 1.6f, 0.0f, 1.0f) * PI);
		const float TargetPitch = 10.0f + GreetWave * 82.0f + FMath::Sin(AnimTime * 4.8f) * 10.0f * GreetWave;
		const float TargetRoll = 8.0f + GreetWave * 24.0f;
		const FRotator Cur = LeftArmPivot->GetRelativeRotation();
		LeftArmPivot->SetRelativeRotation(FMath::RInterpTo(Cur, FRotator(TargetPitch, 0.0f, TargetRoll), DeltaSeconds, 8.0f));
	}

	// Gently turn head toward Pappy when nearby
	if (HeadPivot)
	{
		float TargetYawDeg = FMath::Sin(AnimTime * 0.6f) * 5.0f;
		if (UWorld* World = GetWorld())
		{
			if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
			{
				const float Dist = FVector::Dist(GetActorLocation(), PlayerPawn->GetActorLocation());
				if (Dist < 1200.0f)
				{
					const FVector LocalTarget = GetActorTransform().InverseTransformPosition(PlayerPawn->GetActorLocation());
					const float RelYawDeg = FMath::RadiansToDegrees(FMath::Atan2(LocalTarget.Y, LocalTarget.X));
					TargetYawDeg = FMath::Clamp(RelYawDeg, -52.0f, 52.0f);
				}
			}
		}
		const FRotator Cur = HeadPivot->GetRelativeRotation();
		HeadPivot->SetRelativeRotation(FMath::RInterpTo(Cur, FRotator(0.0f, TargetYawDeg, 0.0f), DeltaSeconds, 5.0f));
	}

	if (StaffCrystalLight)
	{
		StaffCrystalLight->SetIntensity(2000.0f + FMath::Sin(AnimTime * 2.4f) * 450.0f);
	}
}

FString ASanctuaryElder::GetInteractPrompt(AGTAGameState* GS) const
{
	if (GS && GS->bElderBlessingClaimed)
	{
		return TEXT("[E] Speak with Elder Tala (Keeper of the Whispering Valley)");
	}
	return TEXT("[E] Greet Elder Tala & Receive the Whispering Valley Blessing!");
}

void ASanctuaryElder::Interact(APappyCharacter* Pappy, AGTAGameState* GS)
{
	GreetTimer = 1.6f;
	if (Pappy)
	{
		Pappy->TriggerInteractGesture();
	}
	if (GS)
	{
		GS->ClaimElderBlessing();
		RefreshLabelState(GS);
	}
}

// ============================================================================
// ADonutBoxActor
// ============================================================================

ADonutBoxActor::ADonutBoxActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;
}

void ADonutBoxActor::BeginPlay()
{
	Super::BeginPlay();

	if (!bVisualsBuilt)
	{
		bVisualsBuilt = true;

		UMaterialInstanceDynamic* PinkBoxMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.62f, 0.74f));
		UMaterialInstanceDynamic* RibbonMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.96f, 0.92f));
		UMaterialInstanceDynamic* DoughMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.58f, 0.26f));
		UMaterialInstanceDynamic* PinkGlazeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.42f, 0.68f), 0.35f);
		UMaterialInstanceDynamic* ChocGlazeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.32f, 0.16f, 0.08f));
		UMaterialInstanceDynamic* VanillaGlazeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.94f, 0.80f), 0.25f);

		// Classic pink bakery box with popped-open lid
		FGTAMeshHelper::AddBox(this, SceneRoot, FVector(52.0f, 38.0f, 16.0f), FVector(0.0f, 0.0f, 8.0f), FRotator::ZeroRotator, PinkBoxMat);
		FGTAMeshHelper::AddBox(this, SceneRoot, FVector(54.0f, 40.0f, 3.0f), FVector(-20.0f, 0.0f, 28.0f), FRotator(48.0f, 0.0f, 0.0f), PinkBoxMat);
		FGTAMeshHelper::AddBox(this, SceneRoot, FVector(53.0f, 6.0f, 17.0f), FVector(0.0f, 0.0f, 8.5f), FRotator::ZeroRotator, RibbonMat);

		// Half-dozen glazed torus donuts peeking out!
		UMaterialInstanceDynamic* Glazes[3] = { PinkGlazeMat, ChocGlazeMat, VanillaGlazeMat };
		int32 GlazeIdx = 0;
		for (float DX : { -14.0f, 0.0f, 14.0f })
		{
			for (float DY : { -9.0f, 9.0f })
			{
				FGTAMeshHelper::AddTorus(this, SceneRoot, 5.2f, 2.4f, 14, 8, FVector(DX, DY, 16.5f), FRotator::ZeroRotator, DoughMat);
				FGTAMeshHelper::AddTorus(this, SceneRoot, 5.1f, 1.9f, 14, 8, FVector(DX, DY, 18.0f), FRotator::ZeroRotator, Glazes[GlazeIdx % 3]);
				GlazeIdx++;
			}
		}
	}
}

void ADonutBoxActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ElapsedTime += DeltaSeconds;
	AddActorLocalRotation(FRotator(0.0f, 36.0f * DeltaSeconds, 0.0f));

	if (ElapsedTime >= LifetimeSeconds)
	{
		Destroy();
	}
}

// ============================================================================
// AShopDropoffZone
// ============================================================================

AShopDropoffZone::AShopDropoffZone()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	RingLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RingLight"));
	RingLight->SetupAttachment(SceneRoot);
	RingLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.24f));
	RingLight->SetIntensity(3600.0f);
	RingLight->SetAttenuationRadius(950.0f);
	RingLight->SetCastShadows(false);
	RingLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));

	ZoneLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ZoneLabel"));
	ZoneLabel->SetupAttachment(SceneRoot);
	ZoneLabel->SetHorizontalAlignment(EHTA_Center);
	ZoneLabel->SetVerticalAlignment(EVRTA_TextCenter);
	ZoneLabel->SetWorldSize(32.0f);
	ZoneLabel->SetTextRenderColor(FColor(255, 224, 82));
	ZoneLabel->SetText(FText::FromString(TEXT("PAPPY'S ANTIQUES\nDRIVE-IN LOOT DROPOFF")));
	ZoneLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
}

void AShopDropoffZone::BeginPlay()
{
	Super::BeginPlay();

	if (!bVisualsBuilt)
	{
		bVisualsBuilt = true;
		UMaterialInstanceDynamic* GoldMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.84f, 0.22f), 2.2f);
		DropoffRing = FGTAMeshHelper::AddTorus(this, SceneRoot, 480.0f, 12.0f, 36, 10, FVector(0.0f, 0.0f, 12.0f), FRotator::ZeroRotator, GoldMat, TEXT("ShopDropoffRing"));
	}
}

void AShopDropoffZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;
	OrientTextTowardCamera(GetWorld(), ZoneLabel);

	if (DropoffRing)
	{
		const float Pulse = 1.0f + FMath::Sin(AnimTime * 2.5f) * 0.03f;
		DropoffRing->SetRelativeScale3D(FVector(Pulse, Pulse, 1.0f));
	}
	if (RingLight)
	{
		RingLight->SetIntensity(3200.0f + FMath::Sin(AnimTime * 2.5f) * 900.0f);
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AGTAGameState* GS = World->GetGameState<AGTAGameState>();
	APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0);
	if (GS && PlayerPawn && GS->UnbankedLoot.Num() > 0)
	{
		if (FVector::Dist2D(GetActorLocation(), PlayerPawn->GetActorLocation()) <= 520.0f)
		{
			GS->BankAllUnbankedLoot();
		}
	}
}

// ============================================================================
// APayNPatinaTrigger
// ============================================================================

APayNPatinaTrigger::APayNPatinaTrigger()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	GarageLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GarageLabel"));
	GarageLabel->SetupAttachment(SceneRoot);
	GarageLabel->SetHorizontalAlignment(EHTA_Center);
	GarageLabel->SetVerticalAlignment(EVRTA_TextCenter);
	GarageLabel->SetWorldSize(30.0f);
	GarageLabel->SetTextRenderColor(FColor(115, 240, 235));
	GarageLabel->SetText(FText::FromString(TEXT("PAY 'N' PATINA\nDRIVE VW IN TO CLEAR HEAT")));
	GarageLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 230.0f));
}

void APayNPatinaTrigger::BeginPlay()
{
	Super::BeginPlay();

	if (!bVisualsBuilt)
	{
		bVisualsBuilt = true;
		UMaterialInstanceDynamic* TealMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.86f, 0.84f), 2.0f);
		TriggerRing = FGTAMeshHelper::AddTorus(this, SceneRoot, 380.0f, 10.0f, 32, 10, FVector(0.0f, 0.0f, 12.0f), FRotator::ZeroRotator, TealMat, TEXT("PayNPatinaRing"));
	}
}

void APayNPatinaTrigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AnimTime += DeltaSeconds;
	CooldownTimer = FMath::Max(0.0f, CooldownTimer - DeltaSeconds);
	OrientTextTowardCamera(GetWorld(), GarageLabel);

	if (TriggerRing)
	{
		const float Pulse = 1.0f + FMath::Sin(AnimTime * 2.8f) * 0.035f;
		TriggerRing->SetRelativeScale3D(FVector(Pulse, Pulse, 1.0f));
	}

	if (CooldownTimer > 0.0f)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AVintageVWVehicle* VW = Cast<AVintageVWVehicle>(UGameplayStatics::GetPlayerPawn(World, 0)))
	{
		if (FVector::Dist2D(GetActorLocation(), VW->GetActorLocation()) <= 460.0f)
		{
			VW->ApplyPayNPatinaRespray();
			if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
			{
				GS->ClearAllPoliteHeat(TEXT("Fresh vintage two-tone coat at Pay 'N' Patina! HOA Patrol drove right past!"));
			}
			CooldownTimer = 6.0f;
		}
	}
}

// ============================================================================
// AHOALawnViolationZone
// ============================================================================

AHOALawnViolationZone::AHOALawnViolationZone()
{
	PrimaryActorTick.bCanEverTick = true;

	BoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsBox"));
	BoundsBox->InitBoxExtent(ZoneExtentCm);
	BoundsBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RootComponent = BoundsBox;
}

void AHOALawnViolationZone::InitZone(const FVector& BoxExtentCm)
{
	ZoneExtentCm = BoxExtentCm;
	if (BoundsBox)
	{
		BoundsBox->SetBoxExtent(ZoneExtentCm, false);
	}
}

void AHOALawnViolationZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CooldownTimer > 0.0f)
	{
		CooldownTimer = FMath::Max(0.0f, CooldownTimer - DeltaSeconds);
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AVintageVWVehicle* VW = Cast<AVintageVWVehicle>(UGameplayStatics::GetPlayerPawn(World, 0)))
	{
		const FVector LocalPos = GetActorTransform().InverseTransformPosition(VW->GetActorLocation());
		if (FMath::Abs(LocalPos.X) <= ZoneExtentCm.X
			&& FMath::Abs(LocalPos.Y) <= ZoneExtentCm.Y
			&& FMath::Abs(LocalPos.Z) <= ZoneExtentCm.Z)
		{
			if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
			{
				GS->AddEtiquetteViolation(1, TEXT("Drove a classic Volkswagen right across the HOA begonias!"));
			}
			CooldownTimer = 12.0f;
		}
	}
}
