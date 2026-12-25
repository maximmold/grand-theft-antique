#include "World/SanPatinaWorldBuilder.h"

#include "AI/HOAPatrolCart.h"
#include "Core/GTAGameState.h"
#include "Procedural/GTACustomAssetResolver.h"
#include "Procedural/GTAMeshHelper.h"
#include "Vehicles/VintageVWVehicle.h"
#include "World/GTAInteractables.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

ASanPatinaWorldBuilder::ASanPatinaWorldBuilder()
{
	PrimaryActorTick.bCanEverTick = false;

	WorldRoot = CreateDefaultSubobject<USceneComponent>(TEXT("WorldRoot"));
	RootComponent = WorldRoot;

	NightSkyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("NightSkyRoot"));
	NightSkyRoot->SetupAttachment(WorldRoot);

	// Pin Engine BasicShapes & BasicShapeMaterial on the CDO so UE5's Cooker always bundles them in packaged Shipping .exe builds!
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded()) { CookedCubeMesh = CubeFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded()) { CookedSphereMesh = SphereFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded()) { CookedCylinderMesh = CylinderFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeFinder.Succeeded()) { CookedConeMesh = ConeFinder.Object; }
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatFinder.Succeeded()) { CookedBasicShapeMaterial = BasicMatFinder.Object; }
}

void ASanPatinaWorldBuilder::BeginPlay()
{
	Super::BeginPlay();

	LoadCustomMegascansAssets();
	BuildLumenAtmosphere();
	BuildBaseLandscapeAndRoads();
	BuildDistrict1_Homestead();
	BuildDistrict2_OldTownMaplewood();
	BuildDistrict3_GildedHills();
	BuildDistrict4_BaysideBoardwalk();
	BuildDistrict5_CavernAndSanctuary();
	BuildLushMeadowGrassAndGroves();
	SpawnVintageVWFleet();

	ApplyZoneAtmosphere(TEXT("OVERWORLD"));
	UpdateDayNightCycle(9.5f, 0.0f, TEXT("OVERWORLD"));
}

void ASanPatinaWorldBuilder::LoadCustomMegascansAssets()
{
	auto LoadPool = [](const TCHAR* Path, TArray<TObjectPtr<UStaticMesh>>& OutPool)
	{
		OutPool.Reset();
		TArray<UStaticMesh*> RawMeshes;
		FGTACustomAssetResolver::FindStaticMeshesInPath(Path, RawMeshes);
		for (UStaticMesh* Mesh : RawMeshes)
		{
			OutPool.Add(Mesh);
		}
	};

	LoadPool(TEXT("/Game/CustomAssets/Megascans/Oaks"),   MegascansOakMeshes);
	LoadPool(TEXT("/Game/CustomAssets/Megascans/Pines"),  MegascansPineMeshes);
	LoadPool(TEXT("/Game/CustomAssets/Megascans/Palms"),  MegascansPalmMeshes);
	LoadPool(TEXT("/Game/CustomAssets/Megascans/Shrubs"), MegascansShrubMeshes);
	LoadPool(TEXT("/Game/CustomAssets/Megascans/Grass"),  MegascansGrassMeshes);
	LoadPool(TEXT("/Game/CustomAssets/Megascans/Rocks"),  MegascansRockMeshes);

	MegascansGroundMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Grass"));
	if (!MegascansGroundMat)
	{
		MegascansGroundMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Ground"));
	}
	MegascansRoadMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Asphalt"));
	if (!MegascansRoadMat)
	{
		MegascansRoadMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Road"));
	}
	MegascansGravelMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Gravel"));
	if (!MegascansGravelMat)
	{
		MegascansGravelMat = FGTACustomAssetResolver::FindMaterialInPath(TEXT("/Game/CustomAssets/Megascans/Materials"), TEXT("Dirt"));
	}

	UE_LOG(LogTemp, Display,
		TEXT("[GTA Custom Assets] Megascans loaded -> Oaks:%d Pines:%d Palms:%d Shrubs:%d Grass:%d Rocks:%d GroundMat:%s RoadMat:%s GravelMat:%s"),
		MegascansOakMeshes.Num(),
		MegascansPineMeshes.Num(),
		MegascansPalmMeshes.Num(),
		MegascansShrubMeshes.Num(),
		MegascansGrassMeshes.Num(),
		MegascansRockMeshes.Num(),
		MegascansGroundMat ? TEXT("YES") : TEXT("Procedural"),
		MegascansRoadMat ? TEXT("YES") : TEXT("Procedural"),
		MegascansGravelMat ? TEXT("YES") : TEXT("Procedural"));
}

void ASanPatinaWorldBuilder::BuildLumenAtmosphere()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// 1. Dynamic Moving Sun Directional Light (drives UE5 SkyAtmosphere & VolumetricClouds across 24 hours!)
	SunLight = World->SpawnActor<ADirectionalLight>(
		ADirectionalLight::StaticClass(),
		FVector(0.0f, 0.0f, 6000.0f),
		FRotator(-28.0f, 38.0f, 0.0f),
		SpawnParams);
	if (SunLight)
	{
		if (UDirectionalLightComponent* DirComp = Cast<UDirectionalLightComponent>(SunLight->GetLightComponent()))
		{
			DirComp->SetMobility(EComponentMobility::Movable);
			DirComp->SetIntensity(9.5f);
			DirComp->SetLightColor(FLinearColor(1.0f, 0.90f, 0.74f));
			DirComp->bEnableLightShaftOcclusion = true;
			DirComp->SetAtmosphereSunLight(true);
			DirComp->DynamicShadowDistanceMovableLight = 14000.0f;
			DirComp->DynamicShadowCascades = 3;
		}
	}

	// 1b. Dedicated Cool Silver-Blue Blue Ridge Moonlight (shadow-free fill light so only SunLight pays directional shadow cost!)
	MoonLight = World->SpawnActor<ADirectionalLight>(
		ADirectionalLight::StaticClass(),
		FVector(0.0f, 0.0f, 6000.0f),
		FRotator(-38.0f, -132.0f, 0.0f),
		SpawnParams);
	if (MoonLight)
	{
		if (UDirectionalLightComponent* MoonComp = Cast<UDirectionalLightComponent>(MoonLight->GetLightComponent()))
		{
			MoonComp->SetMobility(EComponentMobility::Movable);
			MoonComp->SetIntensity(0.0f);
			MoonComp->SetLightColor(FLinearColor(0.50f, 0.64f, 0.94f));
			MoonComp->SetAtmosphereSunLight(false);
			MoonComp->SetCastShadows(false);
		}
	}

	// 2. Physically-based Rayleigh / Mie Sky Atmosphere
	SkyAtmosphere = World->SpawnActor<ASkyAtmosphere>(
		ASkyAtmosphere::StaticClass(),
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		SpawnParams);

	// 3. On-demand Captured SkyLight for authentic UE5 Lumen sky bounce GI without per-frame D3D12 cubemap stall!
	SkyLight = World->SpawnActor<ASkyLight>(
		ASkyLight::StaticClass(),
		FVector(0.0f, 0.0f, 4000.0f),
		FRotator::ZeroRotator,
		SpawnParams);
	if (SkyLight)
	{
		if (USkyLightComponent* SkyComp = SkyLight->GetLightComponent())
		{
			SkyComp->SetMobility(EComponentMobility::Movable);
			SkyComp->bRealTimeCapture = false;
			SkyComp->SetIntensity(1.15f);
			SkyComp->RecaptureSky();
		}
	}

	// 4. Real 3D Volumetric Clouds drifting across San Patina County
	VolumetricCloud = World->SpawnActor<AVolumetricCloud>(
		AVolumetricCloud::StaticClass(),
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		SpawnParams);

	// 5. Dynamic Exponential Height Fog (morning valley haze <-> sunset glow <-> moonlit midnight mist <-> cavern teal)
	HeightFog = World->SpawnActor<AExponentialHeightFog>(
		AExponentialHeightFog::StaticClass(),
		FVector(0.0f, 0.0f, 200.0f),
		FRotator::ZeroRotator,
		SpawnParams);
	if (HeightFog)
	{
		if (UExponentialHeightFogComponent* FogComp = HeightFog->GetComponent())
		{
			FogComp->SetMobility(EComponentMobility::Movable);
			FogComp->SetFogDensity(0.012f);
			FogComp->SetFogHeightFalloff(0.18f);
			FogComp->SetStartDistance(2200.0f);
			FogComp->SetFogInscatteringColor(FLinearColor(0.90f, 0.78f, 0.58f));
		}
	}

	// 6. Unbound Post Process Volume for warm golden bloom & crisp exposure
	PostProcessVolume = World->SpawnActor<APostProcessVolume>(
		APostProcessVolume::StaticClass(),
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		SpawnParams);
	if (PostProcessVolume)
	{
		PostProcessVolume->bUnbound = true;
		PostProcessVolume->Settings.bOverride_BloomIntensity = true;
		PostProcessVolume->Settings.BloomIntensity = 0.65f;
		PostProcessVolume->Settings.bOverride_AutoExposureBias = true;
		PostProcessVolume->Settings.AutoExposureBias = 0.15f;
	}

	// 7. Glowing Harvest Moon & 140 Batched Stars (2 GPU draw calls total, zero shadows/MDF overhead!)
	if (NightSkyRoot)
	{
		UMaterialInstanceDynamic* MoonMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.96f, 0.84f), 6.5f);
		UMaterialInstanceDynamic* StarBrightMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.98f, 1.0f), 8.0f);
		UMaterialInstanceDynamic* StarWarmMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.90f, 0.72f), 6.5f);

		// Large glowing Harvest Moon floating high above the Blue Ridge horizon
		if (UStaticMeshComponent* MoonMesh = FGTAMeshHelper::AddSphere(this, NightSkyRoot, 2200.0f, FVector(38000.0f, -34000.0f, 38000.0f), FVector::OneVector, MoonMat))
		{
			MoonMesh->SetCastShadow(false);
			MoonMesh->bAffectDistanceFieldLighting = false;
			MoonMesh->bAffectDynamicIndirectLighting = false;
		}

		TArray<FVector> BrightPos; TArray<float> BrightRad;
		TArray<FVector> WarmPos;   TArray<float> WarmRad;
		FRandomStream StarRng(19670704);
		for (int32 i = 0; i < 140; ++i)
		{
			const float Azimuth = StarRng.FRandRange(0.0f, TWO_PI);
			const float Dist = StarRng.FRandRange(18000.0f, 82000.0f);
			const float ElevZ = StarRng.FRandRange(34000.0f, 58000.0f);
			const float Rad = StarRng.FRandRange(115.0f, 240.0f);
			const FVector Pos(-4000.0f + FMath::Cos(Azimuth) * Dist, -6000.0f + FMath::Sin(Azimuth) * Dist, ElevZ);
			if (i % 3 == 0)
			{
				WarmPos.Add(Pos);
				WarmRad.Add(Rad);
			}
			else
			{
				BrightPos.Add(Pos);
				BrightRad.Add(Rad);
			}
		}
		FGTAMeshHelper::AddStarfieldMesh(this, NightSkyRoot, BrightPos, BrightRad, StarBrightMat, TEXT("StarfieldBright"));
		FGTAMeshHelper::AddStarfieldMesh(this, NightSkyRoot, WarmPos,   WarmRad,   StarWarmMat,   TEXT("StarfieldWarm"));

		NightSkyRoot->SetVisibility(false, true);
		bNightSkyVisible = false;
	}
}

void ASanPatinaWorldBuilder::ApplyZoneAtmosphere(const FString& ZoneName)
{
	const bool bIsCavern = ZoneName.Equals(TEXT("CAVERN"), ESearchCase::IgnoreCase);
	const bool bIsSanctuary = ZoneName.Equals(TEXT("SANCTUARY"), ESearchCase::IgnoreCase);

	if (bIsCavern)
	{
		if (SunLight)
		{
			if (UDirectionalLightComponent* DirComp = Cast<UDirectionalLightComponent>(SunLight->GetLightComponent()))
			{
				DirComp->SetIntensity(0.25f);
				DirComp->SetLightColor(FLinearColor(0.20f, 0.48f, 0.56f));
			}
		}
		if (MoonLight)
		{
			if (UDirectionalLightComponent* MoonComp = Cast<UDirectionalLightComponent>(MoonLight->GetLightComponent()))
			{
				MoonComp->SetIntensity(0.0f);
			}
		}
		if (NightSkyRoot)
		{
			NightSkyRoot->SetVisibility(false, true);
			bNightSkyVisible = false;
		}
		if (SkyLight)
		{
			if (USkyLightComponent* SkyComp = SkyLight->GetLightComponent())
			{
				SkyComp->SetIntensity(0.14f);
				SkyComp->SetLightColor(FLinearColor(0.14f, 0.36f, 0.42f));
			}
		}
		if (HeightFog)
		{
			if (UExponentialHeightFogComponent* FogComp = HeightFog->GetComponent())
			{
				HeightFog->SetActorLocation(FVector(0.0f, -33500.0f, -5800.0f));
				FogComp->SetFogDensity(0.052f);
				FogComp->SetFogHeightFalloff(0.06f);
				FogComp->SetStartDistance(260.0f);
				FogComp->SetFogInscatteringColor(FLinearColor(0.05f, 0.24f, 0.29f));
			}
		}
		if (PostProcessVolume)
		{
			PostProcessVolume->Settings.BloomIntensity = 0.95f;
			PostProcessVolume->Settings.AutoExposureBias = 0.42f;
		}
		return;
	}

	// Outdoor Overworld or Hidden Sanctuary: set fog origin and immediately apply current dynamic time-of-day lighting!
	if (HeightFog)
	{
		HeightFog->SetActorLocation(bIsSanctuary ? FVector(0.0f, -48000.0f, 200.0f) : FVector(0.0f, 0.0f, 200.0f));
	}
	LastAppliedNightAlpha = -1.0f;
	LastSunUpdateHour = -999.0f;
	LastSkyRecaptureHour = -999.0f;
	if (const UWorld* World = GetWorld())
	{
		if (const AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			UpdateDayNightCycle(GS->TimeOfDayHours, GS->GetNightBlendAlpha(), ZoneName);
		}
	}
}

void ASanPatinaWorldBuilder::UpdateDayNightCycle(float TimeOfDayHours, float NightAlpha, const FString& ZoneName)
{
	if (ZoneName.Equals(TEXT("CAVERN"), ESearchCase::IgnoreCase))
	{
		return;
	}

	const bool bIsSanctuary = ZoneName.Equals(TEXT("SANCTUARY"), ESearchCase::IgnoreCase);
	const float H = FMath::Fmod(FMath::Max(0.0f, TimeOfDayHours), 24.0f);

	// Throttle atmosphere & sun shadow updates so we don't dirty DirectionalLight/SkyAtmosphere GPU state 120x/sec
	const float HourDelta = FMath::Min(FMath::Abs(H - LastSunUpdateHour), 24.0f - FMath::Abs(H - LastSunUpdateHour));
	if (LastSunUpdateHour >= 0.0f && HourDelta < 0.012f && FMath::Abs(NightAlpha - LastAppliedNightAlpha) < 0.015f)
	{
		return;
	}
	LastSunUpdateHour = H;

	// Smooth 24-hour solar arc: 6:00 AM sunrise (0 deg), 12:00 PM noon (+68 deg), 6:00 PM sunset (0 deg), midnight (-68 deg)
	const float SunAngleRad = ((H - 6.0f) / 24.0f) * TWO_PI;
	const float SunElevDeg = FMath::Sin(SunAngleRad) * 68.0f;
	const float DayProgress = FMath::Clamp((H - 6.0f) / 12.0f, 0.0f, 1.0f);
	const float SunYawDeg = FMath::Lerp(-88.0f, 92.0f, DayProgress);

	// 0 = sun at/below horizon, 1 = high midday sun; SunsetGlow peaks right near sunrise/sunset!
	const float DayHeightAlpha = FMath::Clamp(SunElevDeg / 26.0f, 0.0f, 1.0f);
	const float SunsetGlow = FMath::Clamp(1.0f - FMath::Abs(SunElevDeg - 4.0f) / 18.0f, 0.0f, 1.0f);

	// 1. Orbit Sun DirectionalLight (drives UE5 SkyAtmosphere + VolumetricClouds automatically!)
	if (SunLight)
	{
		// Negative pitch points light down toward terrain; positive pitch places sun below horizon for true night sky!
		const float SunPitch = -SunElevDeg;
		SunLight->SetActorRotation(FRotator(SunPitch, SunYawDeg, 0.0f));
		if (UDirectionalLightComponent* DirComp = Cast<UDirectionalLightComponent>(SunLight->GetLightComponent()))
		{
			const float SunAbove = FMath::Clamp((SunElevDeg + 2.5f) / 10.0f, 0.0f, 1.0f);
			const float PeakIntensity = bIsSanctuary ? 11.2f : 10.6f;
			DirComp->SetIntensity(SunAbove * FMath::Lerp(3.2f, PeakIntensity, DayHeightAlpha));

			const FLinearColor HorizonSun(1.0f, 0.46f, 0.20f, 1.0f);
			const FLinearColor NoonSun(1.0f, 0.95f, 0.86f, 1.0f);
			DirComp->SetLightColor(FMath::Lerp(HorizonSun, NoonSun, DayHeightAlpha));
		}
	}

	// 2. Fade in silvery Blue Ridge Moonlight during night so scenery & chrome VWs shine beautifully
	if (MoonLight)
	{
		if (UDirectionalLightComponent* MoonComp = Cast<UDirectionalLightComponent>(MoonLight->GetLightComponent()))
		{
			MoonComp->SetIntensity(NightAlpha * 1.85f);
		}
	}

	// 3. Reveal Glowing Harvest Moon & 140 Stars smoothly once twilight deepens
	const bool bShowStars = (NightAlpha > 0.25f);
	if (NightSkyRoot && bShowStars != bNightSkyVisible)
	{
		NightSkyRoot->SetVisibility(bShowStars, true);
		bNightSkyVisible = bShowStars;
	}

	// 4. Smoothly grade SkyLight ambient bounce (bright midday -> warm golden dusk -> atmospheric indigo night)
	if (SkyLight)
	{
		if (USkyLightComponent* SkyComp = SkyLight->GetLightComponent())
		{
			const FLinearColor DaySky(1.0f, 0.96f, 0.89f, 1.0f);
			const FLinearColor DuskSky(0.98f, 0.68f, 0.48f, 1.0f);
			const FLinearColor NightSky(0.28f, 0.38f, 0.64f, 1.0f);
			const FLinearColor BaseCol = FMath::Lerp(DaySky, DuskSky, SunsetGlow * 0.75f);
			SkyComp->SetLightColor(FMath::Lerp(BaseCol, NightSky, NightAlpha));
			SkyComp->SetIntensity(FMath::Lerp(bIsSanctuary ? 1.28f : 1.18f, 0.56f, NightAlpha));

			// Refresh sky cubemap gently once per game hour (or immediately on [N] time-skip) — zero per-frame stall!
			const float RecaptureDelta = FMath::Min(FMath::Abs(H - LastSkyRecaptureHour), 24.0f - FMath::Abs(H - LastSkyRecaptureHour));
			if (LastSkyRecaptureHour < 0.0f || RecaptureDelta >= 1.0f)
			{
				LastSkyRecaptureHour = H;
				SkyComp->RecaptureSky();
			}
		}
	}

	// 5. Smoothly grade ExponentialHeightFog valley mist
	if (HeightFog)
	{
		if (UExponentialHeightFogComponent* FogComp = HeightFog->GetComponent())
		{
			const FLinearColor DayFog(0.84f, 0.86f, 0.82f, 1.0f);
			const FLinearColor SunsetFog(0.96f, 0.56f, 0.34f, 1.0f);
			const FLinearColor NightFog(0.09f, 0.14f, 0.26f, 1.0f);
			const FLinearColor WarmFog = FMath::Lerp(DayFog, SunsetFog, SunsetGlow);
			FogComp->SetFogInscatteringColor(FMath::Lerp(WarmFog, NightFog, NightAlpha));
			FogComp->SetFogDensity(FMath::Lerp(bIsSanctuary ? 0.010f : 0.012f, 0.018f, NightAlpha));
			FogComp->SetFogHeightFalloff(0.18f);
			FogComp->SetStartDistance(FMath::Lerp(2200.0f, 1400.0f, NightAlpha));
		}
	}

	// 6. Gentle PostProcess bloom & exposure boost at sunset/night so streetlamps & headlights sparkle
	if (PostProcessVolume)
	{
		PostProcessVolume->Settings.BloomIntensity = FMath::Lerp(0.62f, 0.92f, FMath::Max(NightAlpha, SunsetGlow * 0.6f));
		PostProcessVolume->Settings.AutoExposureBias = FMath::Lerp(0.14f, 0.38f, NightAlpha);
	}

	// 7. Automatically fade Streetlamps, Farmhouse Porch Light & Cozy Lit Windows on at dusk and off at dawn!
	if (FMath::Abs(NightAlpha - LastAppliedNightAlpha) > 0.015f)
	{
		LastAppliedNightAlpha = NightAlpha;
		const float LampIntensity = FMath::Lerp(0.0f, 16500.0f, NightAlpha);
		for (UPointLightComponent* Light : NightPointLights)
		{
			if (Light)
			{
				Light->SetVisibility(NightAlpha > 0.04f);
				Light->SetIntensity(LampIntensity);
			}
		}

		// Warm glowing window & streetlamp globe emissive tint
		const float GlowBoost = FMath::Lerp(0.25f, 4.2f, NightAlpha);
		const FLinearColor WindowCol(1.0f * (1.0f + GlowBoost), 0.84f * (1.0f + GlowBoost), 0.48f * (1.0f + GlowBoost), 1.0f);
		for (UMaterialInstanceDynamic* Mat : NightLampMaterials)
		{
			if (Mat)
			{
				Mat->SetVectorParameterValue(TEXT("Color"), WindowCol);
			}
		}
	}
}

FString ASanPatinaWorldBuilder::ResolveDistrictName(const FVector& WorldLoc, const FString& ZoneName) const
{
	if (ZoneName.Equals(TEXT("CAVERN"), ESearchCase::IgnoreCase) || WorldLoc.Z < -3000.0f)
	{
		return TEXT("Whispering Hollow Cavern");
	}
	if (ZoneName.Equals(TEXT("SANCTUARY"), ESearchCase::IgnoreCase) || WorldLoc.Y < -40000.0f)
	{
		return TEXT("Hidden Sanctuary of the Whispering Valley");
	}
	if (WorldLoc.X < -14000.0f)
	{
		return TEXT("Pappy's 1910 Blue Ridge Homestead");
	}
	if (WorldLoc.X >= 25000.0f)
	{
		return TEXT("Bayside Coastal Swap Meet & Lighthouse Pier");
	}
	if (WorldLoc.X >= 9500.0f && WorldLoc.Y <= -6500.0f)
	{
		return TEXT("Gilded Hills Estate Mansions");
	}
	return TEXT("Old Town Maplewood & Pappy's Antiques");
}

void ASanPatinaWorldBuilder::BuildBaseLandscapeAndRoads()
{
	UMaterialInterface* ValleyGrassMat = MegascansGroundMat ? MegascansGroundMat.Get() : static_cast<UMaterialInterface*>(FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.44f, 0.19f)));
	UMaterialInstanceDynamic* FoothillMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.20f, 0.36f, 0.22f));
	UMaterialInstanceDynamic* DistantRidgeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.21f, 0.30f, 0.40f));
	UMaterialInterface* AsphaltMat = MegascansRoadMat ? MegascansRoadMat.Get() : static_cast<UMaterialInterface*>(FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.15f, 0.17f)));
	UMaterialInstanceDynamic* SidewalkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.74f, 0.72f, 0.67f));
	UMaterialInstanceDynamic* YellowDashMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.76f, 0.16f), 0.18f);
	UMaterialInstanceDynamic* WhiteLineMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.92f, 0.92f, 0.90f), 0.10f);

	// Playable San Patina Valley Floor (~820m x 520m land + 800m coastal ocean on Far East = >1.2km x 1.0km!)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(84000.0f, 54000.0f, 100.0f), FVector(-5500.0f, -4000.0f, -50.0f), FRotator::ZeroRotator, ValleyGrassMat, true, TEXT("SanPatinaValleyFloor"));

	// Rolling Blue Ridge Foothills & Distant Mountain Silhouette (open on Far East for Pacific Bay!)
	FGTAMeshHelper::AddRollingHillRing(this, WorldRoot, 33000.0f, 22000.0f, 66000.0f, 52000.0f, 44, 40, 13800.0f, FVector(-6000.0f, -4000.0f, 0.0f), FoothillMat);
	FGTAMeshHelper::AddRollingHillRing(this, WorldRoot, 46000.0f, 32000.0f, 88000.0f, 68000.0f, 36, 32, 23500.0f, FVector(-8000.0f, -4000.0f, 0.0f), DistantRidgeMat);

	// Main East-West Artery: Hollow Road -> Maplewood Blvd -> Bayside Approach (X = -32000 .. +29000, Y = 0)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(61000.0f, 1400.0f, 6.0f), FVector(-1500.0f, 0.0f, 1.0f), FRotator::ZeroRotator, AsphaltMat, false, TEXT("MainBoulevardAsphalt"));

	// Dashed yellow centerline along entire Main Boulevard
	for (float X = -31000.0f; X <= 28000.0f; X += 1200.0f)
	{
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(520.0f, 24.0f, 2.0f), FVector(X, 0.0f, 5.0f), FRotator::ZeroRotator, YellowDashMat);
	}

	// White road edge shoulders along Main Boulevard
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(61000.0f, 18.0f, 2.0f), FVector(-1500.0f, -640.0f, 5.0f), FRotator::ZeroRotator, WhiteLineMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(61000.0f, 18.0f, 2.0f), FVector(-1500.0f, 640.0f, 5.0f), FRotator::ZeroRotator, WhiteLineMat);

	// Raised concrete sidewalks & curbs through Old Town Maplewood (X = -9200 .. +9200)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18400.0f, 440.0f, 18.0f), FVector(0.0f, -920.0f, 9.0f), FRotator::ZeroRotator, SidewalkMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18400.0f, 440.0f, 18.0f), FVector(0.0f, 920.0f, 9.0f), FRotator::ZeroRotator, SidewalkMat);

	// North-South Cross Avenue: Patina Ave (X = 0, Y = -9000 .. +8000)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 17000.0f, 6.0f), FVector(0.0f, -500.0f, 1.5f), FRotator::ZeroRotator, AsphaltMat);
	for (float Y = -8400.0f; Y <= 7200.0f; Y += 1100.0f)
	{
		if (FMath::Abs(Y) > 900.0f)
		{
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(22.0f, 480.0f, 2.0f), FVector(0.0f, Y, 5.5f), FRotator::ZeroRotator, YellowDashMat);
		}
	}

	// Crosswalk zebra stripes at Maplewood Central Intersection (X = 0, Y = 0)
	for (int32 i = -3; i <= 3; ++i)
	{
		const float Offset = i * 165.0f;
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 75.0f, 2.0f), FVector(-880.0f, Offset, 5.5f), FRotator::ZeroRotator, WhiteLineMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 75.0f, 2.0f), FVector(880.0f, Offset, 5.5f), FRotator::ZeroRotator, WhiteLineMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(75.0f, 280.0f, 2.0f), FVector(Offset, -880.0f, 5.5f), FRotator::ZeroRotator, WhiteLineMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(75.0f, 280.0f, 2.0f), FVector(Offset, 880.0f, 5.5f), FRotator::ZeroRotator, WhiteLineMat);
	}

	// Gilded Hills Connector & Upper Estate Mansion Loop
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1100.0f, 11000.0f, 6.0f), FVector(15000.0f, -5500.0f, 1.5f), FRotator::ZeroRotator, AsphaltMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14200.0f, 1000.0f, 6.0f), FVector(17200.0f, -10400.0f, 1.8f), FRotator::ZeroRotator, AsphaltMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14200.0f, 1000.0f, 6.0f), FVector(17200.0f, -20600.0f, 1.8f), FRotator::ZeroRotator, AsphaltMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1000.0f, 11200.0f, 6.0f), FVector(10600.0f, -15500.0f, 1.8f), FRotator::ZeroRotator, AsphaltMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1000.0f, 11200.0f, 6.0f), FVector(23800.0f, -15500.0f, 1.8f), FRotator::ZeroRotator, AsphaltMat);

	// Bayside Coastal Palm Boulevard (X = +27600, Y = -11000 .. +9000)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 20000.0f, 6.0f), FVector(27600.0f, -1000.0f, 1.5f), FRotator::ZeroRotator, AsphaltMat);
}

void ASanPatinaWorldBuilder::BuildDistrict1_Homestead()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UMaterialInterface* GravelMat = MegascansGravelMat ? MegascansGravelMat.Get() : static_cast<UMaterialInterface*>(FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.58f, 0.54f, 0.46f)));
	UMaterialInstanceDynamic* WhiteClapboardMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.94f, 0.90f));
	UMaterialInstanceDynamic* StoneFoundMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.45f, 0.43f, 0.40f));
	UMaterialInstanceDynamic* StandingSeamMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.34f, 0.30f));
	UMaterialInstanceDynamic* BrickMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.58f, 0.22f, 0.16f));
	UMaterialInstanceDynamic* ShutterGreenMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.32f, 0.20f));
	UMaterialInstanceDynamic* WarmWindowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.85f, 0.52f), 1.4f);
	UMaterialInstanceDynamic* PorchWoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.46f, 0.32f, 0.20f));
	UMaterialInstanceDynamic* BarnTimberMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.44f, 0.20f, 0.14f));
	UMaterialInstanceDynamic* GalvanizedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.62f, 0.65f, 0.68f));
	UMaterialInstanceDynamic* HayMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.72f, 0.30f));
	UMaterialInstanceDynamic* RedMetalMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.78f, 0.14f, 0.14f));
	UMaterialInstanceDynamic* FenceCedarMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.30f, 0.20f));
	UMaterialInstanceDynamic* CliffRockMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.34f, 0.35f, 0.36f));

	// --- Curving Gravel Driveway off Hollow Road ---
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(760.0f, 1500.0f, 5.0f), FVector(-25400.0f, -800.0f, 1.8f), FRotator(0.0f, -12.0f, 0.0f), GravelMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(3400.0f, 1700.0f, 5.0f), FVector(-25400.0f, -2100.0f, 1.8f), FRotator::ZeroRotator, GravelMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 1800.0f, 5.0f), FVector(-24200.0f, -2700.0f, 1.8f), FRotator::ZeroRotator, GravelMat);
	// Dirt trail leading south-west to Whispering Hollow Cavern entrance
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(520.0f, 3400.0f, 4.0f), FVector(-26000.0f, -4900.0f, 1.5f), FRotator::ZeroRotator, GravelMat);

	// --- Rural Roadside Mailbox (Hollow Road entry) ---
	const FVector MailboxPos(-24850.0f, -780.0f, 0.0f);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14.0f, 14.0f, 125.0f), MailboxPos + FVector(0.0f, 0.0f, 62.5f), FRotator::ZeroRotator, FenceCedarMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(56.0f, 26.0f, 26.0f), MailboxPos + FVector(8.0f, 0.0f, 134.0f), FRotator::ZeroRotator, GalvanizedMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(6.0f, 4.0f, 26.0f), MailboxPos + FVector(12.0f, 15.0f, 145.0f), FRotator::ZeroRotator, RedMetalMat);

	// --- 1910 White Clapboard Virginia Farmhouse (Centered X=-27200, Y=-2400) ---
	const FVector HousePos(-27200.0f, -2400.0f, 0.0f);
	// Stone foundation
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1260.0f, 1080.0f, 84.0f), HousePos + FVector(0.0f, 0.0f, 42.0f), FRotator::ZeroRotator, StoneFoundMat, true);
	// 2-story white clapboard main body
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1220.0f, 1040.0f, 640.0f), HousePos + FVector(0.0f, 0.0f, 404.0f), FRotator::ZeroRotator, WhiteClapboardMat, true);
	// Pitched standing-seam metal roof
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(840.0f, 1140.0f, 24.0f), HousePos + FVector(-310.0f, 0.0f, 835.0f), FRotator(28.0f, 0.0f, 0.0f), StandingSeamMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(840.0f, 1140.0f, 24.0f), HousePos + FVector(310.0f, 0.0f, 835.0f), FRotator(-28.0f, 0.0f, 0.0f), StandingSeamMat);
	// Central ridge cap
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(80.0f, 1145.0f, 36.0f), HousePos + FVector(0.0f, 0.0f, 1015.0f), FRotator::ZeroRotator, StandingSeamMat);
	// Gable infill panels
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(780.0f, 40.0f, 210.0f), HousePos + FVector(0.0f, -500.0f, 810.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(780.0f, 40.0f, 210.0f), HousePos + FVector(0.0f, 500.0f, 810.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	// Front Gable Dormer overlooking driveway
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(260.0f, 240.0f, 200.0f), HousePos + FVector(410.0f, 0.0f, 845.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(290.0f, 165.0f, 18.0f), HousePos + FVector(420.0f, -72.0f, 965.0f), FRotator(0.0f, 0.0f, 26.0f), StandingSeamMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(290.0f, 165.0f, 18.0f), HousePos + FVector(420.0f, 72.0f, 965.0f), FRotator(0.0f, 0.0f, -26.0f), StandingSeamMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(16.0f, 110.0f, 125.0f), HousePos + FVector(542.0f, 0.0f, 840.0f), FRotator::ZeroRotator, WarmWindowMat);
	// Warm red brick chimney
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(150.0f, 150.0f, 460.0f), HousePos + FVector(-220.0f, -340.0f, 980.0f), FRotator::ZeroRotator, BrickMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(176.0f, 176.0f, 26.0f), HousePos + FVector(-220.0f, -340.0f, 1215.0f), FRotator::ZeroRotator, StoneFoundMat);

	// Front windows with dark green louvered shutters (1st & 2nd floor, facing +X)
	const float WinYs[3] = { -320.0f, 0.0f, 320.0f };
	for (int32 Floor = 0; Floor < 2; ++Floor)
	{
		const float WinZ = Floor == 0 ? 250.0f : 560.0f;
		for (int32 i = 0; i < 3; ++i)
		{
			if (Floor == 0 && i == 1)
			{
				// Front Entry Door
				FGTAMeshHelper::AddBox(this, WorldRoot, FVector(22.0f, 130.0f, 240.0f), HousePos + FVector(612.0f, 0.0f, 204.0f), FRotator::ZeroRotator, PorchWoodMat);
				continue;
			}
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 120.0f, 160.0f), HousePos + FVector(612.0f, WinYs[i], WinZ), FRotator::ZeroRotator, WarmWindowMat);
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(20.0f, 42.0f, 165.0f), HousePos + FVector(614.0f, WinYs[i] - 85.0f, WinZ), FRotator::ZeroRotator, ShutterGreenMat);
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(20.0f, 42.0f, 165.0f), HousePos + FVector(614.0f, WinYs[i] + 85.0f, WinZ), FRotator::ZeroRotator, ShutterGreenMat);
		}
	}

	// Welcoming Front Porch with columns, railings, steps & rocking chairs
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(380.0f, 1080.0f, 84.0f), HousePos + FVector(800.0f, 0.0f, 42.0f), FRotator::ZeroRotator, PorchWoodMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(420.0f, 1120.0f, 22.0f), HousePos + FVector(810.0f, 0.0f, 405.0f), FRotator(-10.0f, 0.0f, 0.0f), StandingSeamMat);
	// Porch Steps
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 260.0f, 52.0f), HousePos + FVector(1040.0f, 0.0f, 26.0f), FRotator::ZeroRotator, PorchWoodMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(110.0f, 260.0f, 24.0f), HousePos + FVector(1130.0f, 0.0f, 12.0f), FRotator::ZeroRotator, PorchWoodMat, true);
	// Porch Columns
	const float ColYs[4] = { -490.0f, -155.0f, 155.0f, 490.0f };
	for (float CY : ColYs)
	{
		FGTAMeshHelper::AddCylinder(this, WorldRoot, 14.0f, 305.0f, HousePos + FVector(965.0f, CY, 236.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	}
	// Porch Railings
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 330.0f, 14.0f), HousePos + FVector(965.0f, -322.0f, 175.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 330.0f, 14.0f), HousePos + FVector(965.0f, 322.0f, 175.0f), FRotator::ZeroRotator, WhiteClapboardMat);
	// Two Cozy Wooden Rocking Chairs
	for (float ChairY : { -310.0f, 310.0f })
	{
		const FVector CP = HousePos + FVector(790.0f, ChairY, 84.0f);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(62.0f, 60.0f, 10.0f), CP + FVector(0.0f, 0.0f, 42.0f), FRotator::ZeroRotator, PorchWoodMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(12.0f, 58.0f, 74.0f), CP + FVector(-26.0f, 0.0f, 78.0f), FRotator(-10.0f, 0.0f, 0.0f), PorchWoodMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(78.0f, 8.0f, 8.0f), CP + FVector(0.0f, -26.0f, 6.0f), FRotator::ZeroRotator, PorchWoodMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(78.0f, 8.0f, 8.0f), CP + FVector(0.0f, 26.0f, 6.0f), FRotator::ZeroRotator, PorchWoodMat);
	}
	// Warm Porch Light (automatically brightens at dusk & night!)
	NightLampMaterials.Add(WarmWindowMat);
	if (UPointLightComponent* PorchLight = NewObject<UPointLightComponent>(this, TEXT("FarmhousePorchLight")))
	{
		PorchLight->SetLightColor(FLinearColor(1.0f, 0.80f, 0.45f));
		PorchLight->SetIntensity(0.0f);
		PorchLight->SetAttenuationRadius(2400.0f);
		PorchLight->SetCastShadows(false);
		PorchLight->SetRelativeLocation(HousePos + FVector(840.0f, 0.0f, 355.0f));
		PorchLight->SetupAttachment(WorldRoot);
		PorchLight->RegisterComponent();
		NightPointLights.Add(PorchLight);
	}

	// Farmhouse Porch Rest & Sweep Chore Station
	if (AChoreStation* PorchChore = World->SpawnActor<AChoreStation>(AChoreStation::StaticClass(), FVector(-26020.0f, -2120.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		PorchChore->InitChore(TEXT("porch_rest_sweep"), TEXT("Sweep Porch & Rest Until Morning"), 30, 15, false, true);
	}

	// --- Detached Weathered Timber Barn & VW Workshop (X=-24200, Y=-3400) ---
	const FVector BarnPos(-24200.0f, -3400.0f, 0.0f);
	// Back & side timber walls (front +Y open so Pappy can drive a VW right in!)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1280.0f, 40.0f, 620.0f), BarnPos + FVector(0.0f, -520.0f, 310.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(40.0f, 1080.0f, 620.0f), BarnPos + FVector(-620.0f, 0.0f, 310.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(40.0f, 1080.0f, 620.0f), BarnPos + FVector(620.0f, 0.0f, 310.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	// Open front header + sliding barn doors pushed to sides
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1280.0f, 40.0f, 220.0f), BarnPos + FVector(0.0f, 520.0f, 510.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 46.0f, 400.0f), BarnPos + FVector(-490.0f, 525.0f, 200.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 46.0f, 400.0f), BarnPos + FVector(490.0f, 525.0f, 200.0f), FRotator::ZeroRotator, BarnTimberMat, true);
	// Cross-braced white trim on barn doors
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(260.0f, 16.0f, 16.0f), BarnPos + FVector(-490.0f, 550.0f, 200.0f), FRotator(0.0f, 0.0f, 45.0f), WhiteClapboardMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(260.0f, 16.0f, 16.0f), BarnPos + FVector(490.0f, 550.0f, 200.0f), FRotator(0.0f, 0.0f, -45.0f), WhiteClapboardMat);
	// Pitched Galvanized Metal Barn Roof
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(840.0f, 1180.0f, 24.0f), BarnPos + FVector(-340.0f, 0.0f, 755.0f), FRotator(28.0f, 0.0f, 0.0f), GalvanizedMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(840.0f, 1180.0f, 24.0f), BarnPos + FVector(340.0f, 0.0f, 755.0f), FRotator(-28.0f, 0.0f, 0.0f), GalvanizedMat);
	// Hay Bales inside & beside barn
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(150.0f, 95.0f, 75.0f), BarnPos + FVector(-440.0f, -340.0f, 38.0f), FRotator(0.0f, 8.0f, 0.0f), HayMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(150.0f, 95.0f, 75.0f), BarnPos + FVector(-430.0f, -330.0f, 113.0f), FRotator(0.0f, -5.0f, 0.0f), HayMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(150.0f, 95.0f, 75.0f), BarnPos + FVector(-760.0f, 280.0f, 38.0f), FRotator(0.0f, 18.0f, 0.0f), HayMat, true);
	// VW Mechanic Workbench + Red Toolbox
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 100.0f, 92.0f), BarnPos + FVector(340.0f, -390.0f, 46.0f), FRotator::ZeroRotator, PorchWoodMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(95.0f, 48.0f, 54.0f), BarnPos + FVector(350.0f, -390.0f, 118.0f), FRotator::ZeroRotator, RedMetalMat);

	// Tune VW Barn Chore Station
	if (AChoreStation* BarnChore = World->SpawnActor<AChoreStation>(AChoreStation::StaticClass(), FVector(-23860.0f, -3260.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		BarnChore->InitChore(TEXT("tune_vw_valves"), TEXT("Tune Air-Cooled VW Valves & Carbs"), 35, 30, false, false);
	}

	// Junk Trailer beside Barn
	World->SpawnActor<AJunkTrailer>(AJunkTrailer::StaticClass(), FVector(-22650.0f, -3100.0f, 0.0f), FRotator(0.0f, 14.0f, 0.0f), SpawnParams);

	// Firewood Chopping Block & Chore Station
	const FVector WoodPos(-25450.0f, -3520.0f, 0.0f);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 44.0f, 72.0f, WoodPos + FVector(0.0f, 0.0f, 36.0f), FRotator::ZeroRotator, PorchWoodMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(140.0f, 75.0f, 65.0f), WoodPos + FVector(-140.0f, -40.0f, 32.0f), FRotator::ZeroRotator, FenceCedarMat, true);
	if (AChoreStation* WoodChore = World->SpawnActor<AChoreStation>(AChoreStation::StaticClass(), WoodPos + FVector(95.0f, 40.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		WoodChore->InitChore(TEXT("chop_firewood"), TEXT("Chop & Stack Blue Ridge Firewood"), 25, 25, false, false);
	}

	// --- Split-Rail Fenced Produce & State-Licensed Medicinal Marijuana Garden ---
	const FVector GardenCenter(-28400.0f, -4300.0f, 0.0f);
	// Split-rail perimeter fence (open on +X east entry!)
	const float FenceW = 2400.0f;
	const float FenceH = 2000.0f;
	// North, South, West rails
	for (float RailZ : { 45.0f, 92.0f })
	{
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(FenceW, 14.0f, 12.0f), GardenCenter + FVector(0.0f, -FenceH * 0.5f, RailZ), FRotator::ZeroRotator, FenceCedarMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(FenceW, 14.0f, 12.0f), GardenCenter + FVector(0.0f, FenceH * 0.5f, RailZ), FRotator::ZeroRotator, FenceCedarMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14.0f, FenceH, 12.0f), GardenCenter + FVector(-FenceW * 0.5f, 0.0f, RailZ), FRotator::ZeroRotator, FenceCedarMat);
		// East fence segments leaving 600cm wide gate opening
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14.0f, 700.0f, 12.0f), GardenCenter + FVector(FenceW * 0.5f, -650.0f, RailZ), FRotator::ZeroRotator, FenceCedarMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(14.0f, 700.0f, 12.0f), GardenCenter + FVector(FenceW * 0.5f, 650.0f, RailZ), FRotator::ZeroRotator, FenceCedarMat);
	}
	for (int32 p = -3; p <= 3; ++p)
	{
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 18.0f, 125.0f), GardenCenter + FVector(p * 390.0f, -FenceH * 0.5f, 62.0f), FRotator::ZeroRotator, FenceCedarMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 18.0f, 125.0f), GardenCenter + FVector(p * 390.0f, FenceH * 0.5f, 62.0f), FRotator::ZeroRotator, FenceCedarMat);
	}

	// 6 Raised Crop Plots (3 Heirloom Produce + 3 State-Licensed Medicinal)
	struct FCropDef { FString Name; bool bMedicinal; bool bStartReady; int32 Pts; int32 Cash; FVector Offset; };
	const TArray<FCropDef> Crops = {
		{ TEXT("Heirloom Tomatoes"),     false, true,  20,  55, FVector(-680.0f, -460.0f, 0.0f) },
		{ TEXT("Sweet Corn"),            false, false, 20,  50, FVector(   0.0f, -460.0f, 0.0f) },
		{ TEXT("Giant Pumpkins"),        false, true,  25,  75, FVector( 680.0f, -460.0f, 0.0f) },
		{ TEXT("Blue Ridge Relief"),     true,  true,  35, 135, FVector(-680.0f,  460.0f, 0.0f) },
		{ TEXT("Patina Kush"),           true,  false, 40, 145, FVector(   0.0f,  460.0f, 0.0f) },
		{ TEXT("Mellow Maplewood CBD"),  true,  true,  35, 130, FVector( 680.0f,  460.0f, 0.0f) }
	};
	for (const FCropDef& C : Crops)
	{
		if (ACropPlot* Plot = World->SpawnActor<ACropPlot>(ACropPlot::StaticClass(), GardenCenter + C.Offset, FRotator::ZeroRotator, SpawnParams))
		{
			Plot->InitPlot(C.Name, C.bMedicinal, C.bStartReady, C.Pts, C.Cash);
		}
	}

	// Hand Well Pump Chore Station inside Garden Gate (Waters all crops!)
	const FVector WellPos = GardenCenter + FVector(1100.0f, 0.0f, 0.0f);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 72.0f, 75.0f, WellPos + FVector(0.0f, 0.0f, 38.0f), FRotator::ZeroRotator, StoneFoundMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 14.0f, 95.0f, WellPos + FVector(0.0f, 0.0f, 118.0f), FRotator::ZeroRotator, RedMetalMat);
	if (AChoreStation* WellChore = World->SpawnActor<AChoreStation>(AChoreStation::StaticClass(), WellPos + FVector(130.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		WellChore->InitChore(TEXT("water_garden_well"), TEXT("Pump Well & Water All Garden Beds"), 30, 15, true, false);
	}

	// --- Mature Appalachian Oak, Autumn Maple & Pine Forest framing the Homestead ---
	const FLinearColor OakGreen(0.16f, 0.42f, 0.16f);
	const FLinearColor AutumnMaple(0.84f, 0.34f, 0.12f);
	const FLinearColor GoldenHickory(0.86f, 0.64f, 0.16f);

	AddDeciduousTree(FVector(-29400.0f, -1500.0f, 0.0f), 1.35f, AutumnMaple, 1);
	AddDeciduousTree(FVector(-28800.0f,  1600.0f, 0.0f), 1.25f, OakGreen, 2);
	AddDeciduousTree(FVector(-26200.0f,  1750.0f, 0.0f), 1.40f, GoldenHickory, 3);
	AddDeciduousTree(FVector(-23200.0f,  1650.0f, 0.0f), 1.20f, OakGreen, 4);
	AddDeciduousTree(FVector(-21200.0f, -1600.0f, 0.0f), 1.30f, AutumnMaple, 5);
	AddDeciduousTree(FVector(-29800.0f, -6200.0f, 0.0f), 1.30f, GoldenHickory, 6);
	AddDeciduousTree(FVector(-22000.0f, -5400.0f, 0.0f), 1.25f, OakGreen, 7);

	AddPineTree(FVector(-30600.0f, -3400.0f, 0.0f), 1.4f);
	AddPineTree(FVector(-30200.0f, -5200.0f, 0.0f), 1.5f);
	AddPineTree(FVector(-24500.0f, -6200.0f, 0.0f), 1.35f);
	AddPineTree(FVector(-27600.0f, -6900.0f, 0.0f), 1.45f);
	AddPineTree(FVector(-22600.0f, -6600.0f, 0.0f), 1.30f);
	AddPineTree(FVector(-20400.0f,  1800.0f, 0.0f), 1.35f);

	// --- Boulder-Framed Cave Entrance Portal to Whispering Hollow Cavern (X=-26000, Y=-6600) ---
	const FVector CaveEntPos(-26000.0f, -6600.0f, 0.0f);
	AddNaturalRock(420.0f, FVector(1.3f, 1.1f, 1.4f), 11, CaveEntPos + FVector(-460.0f, -160.0f, 260.0f), CliffRockMat, true);
	AddNaturalRock(440.0f, FVector(1.2f, 1.1f, 1.45f), 17, CaveEntPos + FVector(460.0f, -160.0f, 270.0f), CliffRockMat, true);
	AddNaturalRock(480.0f, FVector(1.8f, 1.2f, 0.9f), 23, CaveEntPos + FVector(0.0f, -260.0f, 520.0f), CliffRockMat, true);
	AddNaturalRock(560.0f, FVector(2.2f, 1.4f, 1.5f), 31, CaveEntPos + FVector(0.0f, -640.0f, 440.0f), CliffRockMat, true);

	if (ACavePortal* CaveEntry = World->SpawnActor<ACavePortal>(ACavePortal::StaticClass(), CaveEntPos, FRotator::ZeroRotator, SpawnParams))
	{
		CaveEntry->InitPortal(
			TEXT("WHISPERING HOLLOW CAVERN"),
			TEXT("Enter Whispering Hollow Cavern"),
			FVector(0.0f, -29050.0f, -5880.0f),
			TEXT("CAVERN"),
			false);
	}
}

void ASanPatinaWorldBuilder::BuildDistrict2_OldTownMaplewood()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UMaterialInstanceDynamic* BrickMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.56f, 0.22f, 0.16f));
	UMaterialInstanceDynamic* CreamStuccoMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.90f, 0.80f));
	UMaterialInstanceDynamic* AwningRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.80f, 0.14f, 0.14f));
	UMaterialInstanceDynamic* WarmDisplayMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.84f, 0.48f), 1.5f);
	UMaterialInstanceDynamic* GoldTrimMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.76f, 0.26f), 0.75f);
	UMaterialInstanceDynamic* NeonCyanMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.94f, 0.92f), 2.8f);
	UMaterialInstanceDynamic* NeonCoralMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.32f, 0.40f), 2.6f);
	UMaterialInstanceDynamic* ChromeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.88f, 0.92f), 0.18f);
	UMaterialInstanceDynamic* PlazaStoneMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.76f, 0.73f, 0.66f));
	UMaterialInstanceDynamic* WaterGlowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.76f, 0.86f), 0.85f);
	UMaterialInstanceDynamic* DarkSlateMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.18f, 0.22f));
	UMaterialInstanceDynamic* VelvetRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.68f, 0.08f, 0.12f));

	// --- Vintage Glowing Streetlamps & Palms along Maplewood Blvd ---
	for (float X = -7600.0f; X <= 7600.0f; X += 2600.0f)
	{
		if (FMath::Abs(X) > 900.0f)
		{
			AddStreetLamp(FVector(X, -980.0f, 0.0f), 90.0f, FMath::Abs(X) < 5500.0f);
			AddStreetLamp(FVector(X,  980.0f, 0.0f), -90.0f, FMath::Abs(X) < 5500.0f);
			AddPalmTree(FVector(X + 1100.0f, -1260.0f, 0.0f), 780.0f, X * 0.05f);
			AddPalmTree(FVector(X + 1100.0f,  1260.0f, 0.0f), 820.0f, -X * 0.04f);
		}
	}

	// --- Maplewood Town Square Fountain Plaza (X=1600, Y=3200) ---
	const FVector SqPos(1600.0f, 3200.0f, 0.0f);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2400.0f, 2200.0f, 14.0f), SqPos + FVector(0.0f, 0.0f, 7.0f), FRotator::ZeroRotator, PlazaStoneMat);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 360.0f, 58.0f, SqPos + FVector(0.0f, 0.0f, 38.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 325.0f, 44.0f, SqPos + FVector(0.0f, 0.0f, 48.0f), FRotator::ZeroRotator, WaterGlowMat);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 86.0f, 180.0f, SqPos + FVector(0.0f, 0.0f, 130.0f), FRotator::ZeroRotator, CreamStuccoMat);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 165.0f, 28.0f, SqPos + FVector(0.0f, 0.0f, 215.0f), FRotator::ZeroRotator, CreamStuccoMat);
	FGTAMeshHelper::AddCone(this, WorldRoot, 55.0f, 140.0f, SqPos + FVector(0.0f, 0.0f, 290.0f), FRotator::ZeroRotator, WaterGlowMat);

	// --- Pappy's Antiques & Curiosities Storefront (X=-4200, Y=3800) ---
	const FVector ShopPos(-4200.0f, 3800.0f, 0.0f);
	// Paved pull-in parking apron connecting Maplewood Blvd to Pappy's Shop
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2800.0f, 2400.0f, 8.0f), FVector(-4200.0f, 2100.0f, 2.0f), FRotator::ZeroRotator, PlazaStoneMat);
	// Warm Brick Storefront Building
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2100.0f, 1350.0f, 780.0f), ShopPos + FVector(0.0f, 0.0f, 390.0f), FRotator::ZeroRotator, BrickMat, true);
	// Cream Architectural Cornice & Parapet
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2200.0f, 1440.0f, 64.0f), ShopPos + FVector(0.0f, 0.0f, 800.0f), FRotator::ZeroRotator, CreamStuccoMat);
	// Gold-framed Rooftop Marquee Board
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1540.0f, 80.0f, 220.0f), ShopPos + FVector(0.0f, -660.0f, 940.0f), FRotator::ZeroRotator, DarkSlateMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1580.0f, 40.0f, 22.0f), ShopPos + FVector(0.0f, -685.0f, 1050.0f), FRotator::ZeroRotator, GoldTrimMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1580.0f, 40.0f, 22.0f), ShopPos + FVector(0.0f, -685.0f, 830.0f), FRotator::ZeroRotator, GoldTrimMat);
	// Striped Red & Cream Awning over storefront
	for (int32 s = -5; s <= 5; ++s)
	{
		UMaterialInstanceDynamic* StripeMat = (FMath::Abs(s) % 2 == 0) ? AwningRedMat : CreamStuccoMat;
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(165.0f, 310.0f, 22.0f), ShopPos + FVector(s * 168.0f, -810.0f, 440.0f), FRotator(0.0f, 0.0f, 18.0f), StripeMat);
	}
	// Glowing Display Windows + Center Door
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(560.0f, 24.0f, 260.0f), ShopPos + FVector(-540.0f, -680.0f, 210.0f), FRotator::ZeroRotator, WarmDisplayMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(560.0f, 24.0f, 260.0f), ShopPos + FVector( 540.0f, -680.0f, 210.0f), FRotator::ZeroRotator, WarmDisplayMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(220.0f, 26.0f, 290.0f), ShopPos + FVector(   0.0f, -680.0f, 145.0f), FRotator::ZeroRotator, DarkSlateMat);

	if (UPointLightComponent* ShopLight = NewObject<UPointLightComponent>(this, TEXT("PappysShopLight")))
	{
		ShopLight->SetLightColor(FLinearColor(1.0f, 0.82f, 0.44f));
		ShopLight->SetIntensity(12000.0f);
		ShopLight->SetAttenuationRadius(2400.0f);
		ShopLight->SetCastShadows(false);
		ShopLight->SetRelativeLocation(ShopPos + FVector(0.0f, -920.0f, 420.0f));
		ShopLight->SetupAttachment(WorldRoot);
		ShopLight->RegisterComponent();
	}

	// Shop Dropoff Zone right in front of Pappy's Antiques
	World->SpawnActor<AShopDropoffZone>(AShopDropoffZone::StaticClass(), FVector(-4200.0f, 2450.0f, 0.0f), FRotator::ZeroRotator, SpawnParams);

	// --- Pay 'n' Patina Neon Drive-Through VW Respray Garage (X=-4200, Y=-3600) ---
	const FVector SprayPos(-4200.0f, -3600.0f, 0.0f);
	// Paved driveway connecting Maplewood Blvd to Pay 'n' Patina
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2600.0f, 3400.0f, 8.0f), FVector(-4200.0f, -2200.0f, 2.0f), FRotator::ZeroRotator, PlazaStoneMat);
	// Open Drive-Through Garage Pillars & Roof Canopy (clear through-bay on X and Y!)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 120.0f, 520.0f), SprayPos + FVector(-680.0f, -480.0f, 260.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 120.0f, 520.0f), SprayPos + FVector( 680.0f, -480.0f, 260.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 120.0f, 520.0f), SprayPos + FVector(-680.0f,  480.0f, 260.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 120.0f, 520.0f), SprayPos + FVector( 680.0f,  480.0f, 260.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	// Sleek Mid-Century Winged Roof + Neon Cyan & Coral Tubing
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1720.0f, 1260.0f, 80.0f), SprayPos + FVector(0.0f, 0.0f, 550.0f), FRotator::ZeroRotator, DarkSlateMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1750.0f, 26.0f, 26.0f), SprayPos + FVector(0.0f, 640.0f, 555.0f), FRotator::ZeroRotator, NeonCyanMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1750.0f, 26.0f, 26.0f), SprayPos + FVector(0.0f, -640.0f, 555.0f), FRotator::ZeroRotator, NeonCoralMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1100.0f, 60.0f, 180.0f), SprayPos + FVector(0.0f, 560.0f, 690.0f), FRotator::ZeroRotator, NeonCoralMat);

	if (UPointLightComponent* SprayLight = NewObject<UPointLightComponent>(this, TEXT("PayNPatinaLight")))
	{
		SprayLight->SetLightColor(FLinearColor(0.22f, 0.96f, 0.94f));
		SprayLight->SetIntensity(14000.0f);
		SprayLight->SetAttenuationRadius(2200.0f);
		SprayLight->SetCastShadows(false);
		SprayLight->SetRelativeLocation(SprayPos + FVector(0.0f, 0.0f, 460.0f));
		SprayLight->SetupAttachment(WorldRoot);
		SprayLight->RegisterComponent();
	}

	World->SpawnActor<APayNPatinaTrigger>(APayNPatinaTrigger::StaticClass(), SprayPos, FRotator::ZeroRotator, SpawnParams);

	// --- Mid-Century Chrome Diner ("Patina's Pancakes", X=4600, Y=3800) ---
	const FVector DinerPos(4600.0f, 3800.0f, 0.0f);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2400.0f, 1900.0f, 8.0f), DinerPos + FVector(0.0f, -700.0f, 2.0f), FRotator::ZeroRotator, PlazaStoneMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1950.0f, 1100.0f, 420.0f), DinerPos + FVector(0.0f, 0.0f, 210.0f), FRotator::ZeroRotator, ChromeMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 550.0f, 1960.0f, DinerPos + FVector(0.0f, 0.0f, 420.0f), FRotator(90.0f, 0.0f, 0.0f), ChromeMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1980.0f, 30.0f, 34.0f), DinerPos + FVector(0.0f, -560.0f, 395.0f), FRotator::ZeroRotator, NeonCoralMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1980.0f, 30.0f, 24.0f), DinerPos + FVector(0.0f, -560.0f, 355.0f), FRotator::ZeroRotator, NeonCyanMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1580.0f, 24.0f, 180.0f), DinerPos + FVector(0.0f, -555.0f, 215.0f), FRotator::ZeroRotator, WarmDisplayMat);
	// Diner Atomic Pylon Sign
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 28.0f, 920.0f, DinerPos + FVector(-1080.0f, -860.0f, 460.0f), FRotator::ZeroRotator, ChromeMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(460.0f, 85.0f, 220.0f), DinerPos + FVector(-1080.0f, -860.0f, 780.0f), FRotator(0.0f, 18.0f, 0.0f), NeonCoralMat);

	// --- Vintage Art-Deco Cinema ("The Starburst Theater", X=5200, Y=-3800) ---
	const FVector CinemaPos(5200.0f, -3800.0f, 0.0f);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2100.0f, 1600.0f, 920.0f), CinemaPos + FVector(0.0f, 0.0f, 460.0f), FRotator::ZeroRotator, CreamStuccoMat, true);
	// Stepped Art-Deco Tower & Glowing Vertical Blade Fin
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(680.0f, 520.0f, 460.0f), CinemaPos + FVector(0.0f, 640.0f, 1140.0f), FRotator::ZeroRotator, CreamStuccoMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(110.0f, 180.0f, 720.0f), CinemaPos + FVector(0.0f, 880.0f, 1120.0f), FRotator::ZeroRotator, GoldTrimMat);
	// Projecting Theater Marquee & Red Velvet Canopy
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 440.0f, 190.0f), CinemaPos + FVector(0.0f, 960.0f, 460.0f), FRotator::ZeroRotator, WarmDisplayMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1240.0f, 460.0f, 28.0f), CinemaPos + FVector(0.0f, 960.0f, 565.0f), FRotator::ZeroRotator, NeonCoralMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(520.0f, 420.0f, 16.0f), CinemaPos + FVector(0.0f, 960.0f, 8.0f), FRotator::ZeroRotator, VelvetRedMat);
}

void ASanPatinaWorldBuilder::BuildDistrict3_GildedHills()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UMaterialInstanceDynamic* StuccoMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.93f, 0.86f));
	UMaterialInstanceDynamic* TerracottaMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.74f, 0.31f, 0.18f));
	UMaterialInstanceDynamic* MarbleColMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.95f, 0.92f));
	UMaterialInstanceDynamic* LawnEmeraldMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.18f, 0.56f, 0.22f));
	UMaterialInstanceDynamic* BegoniaPinkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.95f, 0.24f, 0.46f), 0.22f);
	UMaterialInstanceDynamic* WarmWinMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.88f, 0.58f), 1.1f);
	UMaterialInstanceDynamic* PoolAquaMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.82f, 0.92f), 0.9f);
	UMaterialInstanceDynamic* HedgeMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.12f, 0.36f, 0.14f));

	// Helper lambda to sculpt a Grand Mid-Century / Mediterranean Estate Mansion
	auto BuildEstateMansion = [&](const FVector& Center, float ScaleX)
	{
		// Manicured HOA Emerald Lawn
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(4600.0f * ScaleX, 3800.0f, 10.0f), Center + FVector(0.0f, 1300.0f, 3.0f), FRotator::ZeroRotator, LawnEmeraldMat);

		// Main 2-story Villa Wing + Side Wings
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2400.0f * ScaleX, 1450.0f, 820.0f), Center + FVector(0.0f, 0.0f, 410.0f), FRotator::ZeroRotator, StuccoMat, true);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(900.0f * ScaleX, 1750.0f, 640.0f), Center + FVector(-1450.0f * ScaleX, 240.0f, 320.0f), FRotator::ZeroRotator, StuccoMat, true);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(900.0f * ScaleX, 1750.0f, 640.0f), Center + FVector( 1450.0f * ScaleX, 240.0f, 320.0f), FRotator::ZeroRotator, StuccoMat, true);

		// Terracotta Pitched Roofs
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2650.0f * ScaleX, 920.0f, 34.0f), Center + FVector(0.0f, -380.0f, 940.0f), FRotator(0.0f, 0.0f, -20.0f), TerracottaMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(2650.0f * ScaleX, 920.0f, 34.0f), Center + FVector(0.0f,  380.0f, 940.0f), FRotator(0.0f, 0.0f,  20.0f), TerracottaMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1040.0f * ScaleX, 1880.0f, 34.0f), Center + FVector(-1450.0f * ScaleX, 240.0f, 670.0f), FRotator::ZeroRotator, TerracottaMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1040.0f * ScaleX, 1880.0f, 34.0f), Center + FVector( 1450.0f * ScaleX, 240.0f, 670.0f), FRotator::ZeroRotator, TerracottaMat);

		// Grand Classical Portico Columns
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1100.0f, 440.0f, 60.0f), Center + FVector(0.0f, 920.0f, 700.0f), FRotator::ZeroRotator, MarbleColMat);
		for (int32 c = -2; c <= 2; ++c)
		{
			if (c == 0) continue;
			FGTAMeshHelper::AddCylinder(this, WorldRoot, 32.0f, 660.0f, Center + FVector(c * 240.0f, 1060.0f, 330.0f), FRotator::ZeroRotator, MarbleColMat, true);
		}

		// Warm Mansion Windows
		for (int32 w = -2; w <= 2; ++w)
		{
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(180.0f, 24.0f, 210.0f), Center + FVector(w * 420.0f * ScaleX, 730.0f, 560.0f), FRotator::ZeroRotator, WarmWinMat);
		}

		// Prized HOA Begonia Flowerbeds & Trimmed Hedges
		for (int32 b = -3; b <= 3; ++b)
		{
			FGTAMeshHelper::AddBox(this, WorldRoot, FVector(340.0f, 160.0f, 48.0f), Center + FVector(b * 540.0f * ScaleX, 1380.0f, 24.0f), FRotator::ZeroRotator, HedgeMat);
			FGTAMeshHelper::AddSphere(this, WorldRoot, 54.0f, Center + FVector(b * 540.0f * ScaleX, 1380.0f, 62.0f), FVector(2.2f, 1.1f, 0.65f), BegoniaPinkMat);
		}

		// Backyard Sparkling Pool
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 680.0f, 16.0f), Center + FVector(0.0f, -1380.0f, 8.0f), FRotator::ZeroRotator, MarbleColMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1040.0f, 540.0f, 12.0f), Center + FVector(0.0f, -1380.0f, 14.0f), FRotator::ZeroRotator, PoolAquaMat);
	};

	// Mansion 1: West Villa (X=13400, Y=-15600)
	const FVector WestVillaPos(13400.0f, -15600.0f, 0.0f);
	BuildEstateMansion(WestVillaPos, 1.0f);
	if (AHOALawnViolationZone* Lawn1 = World->SpawnActor<AHOALawnViolationZone>(AHOALawnViolationZone::StaticClass(), WestVillaPos + FVector(0.0f, 1900.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		Lawn1->InitZone(FVector(2200.0f, 1300.0f, 300.0f));
	}

	// Mansion 2: Grand Hilltop Estate (X=20600, Y=-17000)
	const FVector GrandEstatePos(20600.0f, -17000.0f, 0.0f);
	BuildEstateMansion(GrandEstatePos, 1.12f);
	if (AHOALawnViolationZone* Lawn2 = World->SpawnActor<AHOALawnViolationZone>(AHOALawnViolationZone::StaticClass(), GrandEstatePos + FVector(0.0f, 2000.0f, 0.0f), FRotator::ZeroRotator, SpawnParams))
	{
		Lawn2->InitZone(FVector(2500.0f, 1400.0f, 300.0f));
	}

	// Scenic Cypress / Deciduous Trees around Gilded Hills
	AddPalmTree(FVector(11400.0f, -11400.0f, 0.0f), 850.0f, 20.0f);
	AddPalmTree(FVector(15800.0f, -11400.0f, 0.0f), 880.0f, 140.0f);
	AddPalmTree(FVector(18200.0f, -11400.0f, 0.0f), 860.0f, 65.0f);
	AddPalmTree(FVector(22800.0f, -11400.0f, 0.0f), 900.0f, -30.0f);
	AddDeciduousTree(FVector(16900.0f, -15500.0f, 0.0f), 1.35f, FLinearColor(0.20f, 0.48f, 0.22f), 21);
	AddDeciduousTree(FVector(17200.0f, -18400.0f, 0.0f), 1.25f, FLinearColor(0.84f, 0.56f, 0.16f), 22);

	// --- 10 Collectible Estate Sale Antiques on Draped Tables ---
	AddEstateDisplayTable(WestVillaPos + FVector(-950.0f,  1750.0f, 0.0f),
		TEXT("atomic_starburst_clock_1958"), TEXT("1958 Atomic Starburst Clock"), 620, 1,
		TEXT("Solid spun brass rays—ticks quieter than a well-tuned Beetle!"),
		TEXT("SIR! THAT 1958 STARBURST CLOCK WAS TAGGED FOR EARLY BIRD NUMBER ONE!"));

	AddEstateDisplayTable(WestVillaPos + FVector(   0.0f,  1950.0f, 0.0f),
		TEXT("cream_leather_lockbox_1952"), TEXT("1952 Cream Leather Lockbox"), 480, 1,
		TEXT("Stitched cream calfskin with original brass clasp!"),
		TEXT("EXCUSE ME! YOU DID NOT PAY THE ESTATE CASHIER FOR THAT LOCKBOX!"));

	AddEstateDisplayTable(WestVillaPos + FVector( 950.0f,  1750.0f, 0.0f),
		TEXT("tiffany_dragonfly_lamp_1912"), TEXT("1912 Tiffany Dragonfly Lamp"), 940, 2,
		TEXT("Leaded turquoise stained glass—pure museum crown jewel!"),
		TEXT("ALERT HOA SECURITY! HE'S CARRYING THE 1912 TIFFANY LAMP!"));

	AddEstateDisplayTable(WestVillaPos + FVector(-1550.0f, 2450.0f, 0.0f),
		TEXT("grandfather_clock_1895"), TEXT("1895 Grandfather Clock"), 880, 2,
		TEXT("Hand-carved walnut chimes on the quarter-hour!"),
		TEXT("HOW IS THAT GENTLEMAN LIFTING AN ENTIRE GRANDFATHER CLOCK?!"));

	AddEstateDisplayTable(WestVillaPos + FVector( 1550.0f, 2450.0f, 0.0f),
		TEXT("vw_porcelain_dealership_sign_1961"), TEXT("1961 VW Porcelain Dealership Sign"), 1180, 2,
		TEXT("Heavy cobalt-blue German enamel—belongs on Pappy's Barn!"),
		TEXT("HEY! THAT 1961 VOLKSWAGEN SIGN WAS RESERVED FOR THE MAYOR!"));

	AddEstateDisplayTable(GrandEstatePos + FVector(-1150.0f, 1850.0f, 0.0f),
		TEXT("eames_lounge_chair_1956"), TEXT("1956 Eames Lounge Chair"), 820, 1,
		TEXT("Molded rosewood plywood and butter-soft mid-century leather!"),
		TEXT("SIR! KINDLY SET DOWN THAT MID-CENTURY LOUNGE CHAIR!"));

	AddEstateDisplayTable(GrandEstatePos + FVector(  -50.0f, 2100.0f, 0.0f),
		TEXT("brass_ship_telegraph_1948"), TEXT("1948 Brass Ship Telegraph"), 710, 1,
		TEXT("Full Ahead! Solid marine bronze engine-order telegraph!"),
		TEXT("STOP! HE'S RINGING THE SHIP TELEGRAPH ON THE FRONT LAWN!"));

	AddEstateDisplayTable(GrandEstatePos + FVector( 1150.0f, 1850.0f, 0.0f),
		TEXT("wurlitzer_jukebox_1954"), TEXT("1954 Wurlitzer Jukebox"), 1320, 3,
		TEXT("Bubble-tube chrome classic loaded with 45rpm rockabilly!"),
		TEXT("CODE 3 POLITE PURSUIT! SOMEONE STRAPPED A WURLITZER JUKEBOX TO A VW!"));

	AddEstateDisplayTable(GrandEstatePos + FVector(-1650.0f, 2750.0f, 0.0f),
		TEXT("art_deco_radio_1938"), TEXT("1938 Art Deco Radio"), 560, 1,
		TEXT("Warm glowing vacuum tubes and burled walnut cathedral cabinet!"),
		TEXT("SIR! THAT 1938 RADIO HASN'T BEEN CLEARED BY ESTATE CHECKOUT!"));

	AddEstateDisplayTable(GrandEstatePos + FVector( 1650.0f, 2750.0f, 0.0f),
		TEXT("mid_century_bar_cart_1962"), TEXT("1962 Mid-Century Bar Cart"), 650, 1,
		TEXT("Rolling brass-and-walnut tea & lemonade hospitality cart!"),
		TEXT("DISPATCH! HE'S ROLLING AWAY WITH THE 1962 BAR CART!"));

	// --- 4 Patrolling HOA Security Golf Carts ---
	auto SpawnHOACart = [&](const FVector& StartPos, const TArray<FVector>& Waypoints)
	{
		if (AHOAPatrolCart* Cart = World->SpawnActor<AHOAPatrolCart>(AHOAPatrolCart::StaticClass(), StartPos, FRotator::ZeroRotator, SpawnParams))
		{
			Cart->PatrolWaypoints = Waypoints;
		}
	};

	SpawnHOACart(FVector(11200.0f, -10400.0f, 30.0f), {
		FVector(11200.0f, -10400.0f, 30.0f),
		FVector(16800.0f, -10400.0f, 30.0f),
		FVector(16800.0f, -13800.0f, 30.0f),
		FVector(10600.0f, -13800.0f, 30.0f)
	});

	SpawnHOACart(FVector(23400.0f, -10400.0f, 30.0f), {
		FVector(23400.0f, -10400.0f, 30.0f),
		FVector(23400.0f, -20400.0f, 30.0f),
		FVector(17600.0f, -20400.0f, 30.0f),
		FVector(17600.0f, -10400.0f, 30.0f)
	});

	SpawnHOACart(FVector(10600.0f, -20400.0f, 30.0f), {
		FVector(10600.0f, -20400.0f, 30.0f),
		FVector(17400.0f, -20400.0f, 30.0f),
		FVector(17400.0f, -16200.0f, 30.0f),
		FVector(10600.0f, -16200.0f, 30.0f)
	});

	SpawnHOACart(FVector(15000.0f, -5200.0f, 30.0f), {
		FVector(15000.0f, -5200.0f, 30.0f),
		FVector(15000.0f, -10400.0f, 30.0f),
		FVector(20400.0f, -10400.0f, 30.0f),
		FVector(15000.0f, -10400.0f, 30.0f)
	});
}

void ASanPatinaWorldBuilder::BuildDistrict4_BaysideBoardwalk()
{
	UMaterialInstanceDynamic* SandMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.91f, 0.82f, 0.58f));
	UMaterialInstanceDynamic* OceanMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.06f, 0.38f, 0.58f), 0.14f);
	UMaterialInstanceDynamic* SurfFoamMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.96f, 0.98f), 0.35f);
	UMaterialInstanceDynamic* PierTimberMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.46f, 0.34f, 0.22f));
	UMaterialInstanceDynamic* PilingMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.28f, 0.21f, 0.15f));
	UMaterialInstanceDynamic* PoleMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.84f, 0.86f, 0.88f));
	UMaterialInstanceDynamic* LighthouseWhiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.96f, 0.96f, 0.95f));
	UMaterialInstanceDynamic* LighthouseRedMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.82f, 0.12f, 0.12f));
	UMaterialInstanceDynamic* DarkIronMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.16f, 0.18f));
	UMaterialInstanceDynamic* BeaconGlowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.90f, 0.52f), 4.5f);
	UMaterialInstanceDynamic* RockMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.36f, 0.35f, 0.34f));
	UMaterialInstanceDynamic* BannerBlueMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.10f, 0.42f, 0.82f), 0.65f);

	// --- Golden Sandy Beach & Vast Shimmering Pacific Ocean Bay ---
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(8200.0f, 46000.0f, 96.0f), FVector(32500.0f, -2000.0f, -46.0f), FRotator::ZeroRotator, SandMat, true, TEXT("BaysideGoldenBeach"));
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(84000.0f, 130000.0f, 20.0f), FVector(77500.0f, -2000.0f, -48.0f), FRotator::ZeroRotator, OceanMat, false, TEXT("PacificCoastalBay"));
	// Shimmering white surf strip along shoreline
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(380.0f, 52000.0f, 8.0f), FVector(36400.0f, -2000.0f, -34.0f), FRotator::ZeroRotator, SurfFoamMat);

	// --- Palm Boulevard along Bayside ---
	for (float Y = -7200.0f; Y <= 7200.0f; Y += 1800.0f)
	{
		if (FMath::Abs(Y) > 1000.0f)
		{
			AddPalmTree(FVector(28500.0f, Y, 0.0f), 840.0f, Y * 0.06f);
			AddStreetLamp(FVector(26900.0f, Y, 0.0f), 0.0f, false);
		}
	}

	// --- Bayside Coastal Swap Meet Pop-Up Tents & VW Club Car Show Archway ---
	const TArray<FLinearColor> TentColors = {
		FLinearColor(0.84f, 0.18f, 0.16f),
		FLinearColor(0.14f, 0.72f, 0.74f),
		FLinearColor(0.92f, 0.70f, 0.14f),
		FLinearColor(0.20f, 0.64f, 0.34f),
		FLinearColor(0.92f, 0.38f, 0.24f),
		FLinearColor(0.18f, 0.36f, 0.78f)
	};

	for (int32 i = 0; i < 4; ++i)
	{
		AddSwapMeetTent(FVector(30400.0f, -4400.0f + i * 1150.0f, 0.0f), 0.0f, TentColors[i % TentColors.Num()], PoleMat);
		AddSwapMeetTent(FVector(32400.0f,  1500.0f + i * 1150.0f, 0.0f), 180.0f, TentColors[(i + 2) % TentColors.Num()], PoleMat);
	}

	// Vintage Air-Cooled VW Club Car Show Welcome Archway (X=29200, Y=2400)
	const FVector ArchPos(29200.0f, 2400.0f, 0.0f);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 24.0f, 520.0f, ArchPos + FVector(-560.0f, 0.0f, 260.0f), FRotator::ZeroRotator, PoleMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 24.0f, 520.0f, ArchPos + FVector( 560.0f, 0.0f, 260.0f), FRotator::ZeroRotator, PoleMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1200.0f, 40.0f, 150.0f), ArchPos + FVector(0.0f, 0.0f, 480.0f), FRotator::ZeroRotator, BannerBlueMat);

	// --- Timber Boardwalk Pier Jutting Out Over the Bay (X=34400 .. 44200, Y=0) ---
	// Gentle entry ramp from beach up to pier deck (Z = 0 -> 130)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1280.0f, 920.0f, 26.0f), FVector(34950.0f, 0.0f, 62.0f), FRotator(6.0f, 0.0f, 0.0f), PierTimberMat, true);
	// Main elevated pier boardwalk deck
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(8800.0f, 940.0f, 34.0f), FVector(39900.0f, 0.0f, 122.0f), FRotator::ZeroRotator, PierTimberMat, true, TEXT("BaysideBoardwalkPier"));
	// Pier end scenic overlook deck
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1400.0f, 1700.0f, 34.0f), FVector(44400.0f, 0.0f, 122.0f), FRotator::ZeroRotator, PierTimberMat, true);

	// Timber pilings, side rails & glowing pier lamps
	for (float X = 35800.0f; X <= 44400.0f; X += 1050.0f)
	{
		FGTAMeshHelper::AddCylinder(this, WorldRoot, 32.0f, 440.0f, FVector(X, -420.0f, -80.0f), FRotator::ZeroRotator, PilingMat);
		FGTAMeshHelper::AddCylinder(this, WorldRoot, 32.0f, 440.0f, FVector(X,  420.0f, -80.0f), FRotator::ZeroRotator, PilingMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 18.0f, 110.0f), FVector(X, -450.0f, 188.0f), FRotator::ZeroRotator, PierTimberMat);
		FGTAMeshHelper::AddBox(this, WorldRoot, FVector(18.0f, 18.0f, 110.0f), FVector(X,  450.0f, 188.0f), FRotator::ZeroRotator, PierTimberMat);
	}
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(8600.0f, 16.0f, 16.0f), FVector(39900.0f, -450.0f, 236.0f), FRotator::ZeroRotator, PierTimberMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(8600.0f, 16.0f, 16.0f), FVector(39900.0f,  450.0f, 236.0f), FRotator::ZeroRotator, PierTimberMat);
	AddStreetLamp(FVector(37800.0f, -400.0f, 138.0f), 90.0f, false);
	AddStreetLamp(FVector(41400.0f,  400.0f, 138.0f), -90.0f, false);
	AddStreetLamp(FVector(44200.0f,  680.0f, 138.0f), -90.0f, true);

	// --- Towering Red-and-White San Patina Coastal Lighthouse (X=44200, Y=-1650) ---
	const FVector LHPos(44200.0f, -1650.0f, 0.0f);
	// Rocky breakwater island base
	AddNaturalRock(720.0f, FVector(1.5f, 1.4f, 0.65f), 41, LHPos + FVector(0.0f, 0.0f, 80.0f), RockMat, true);
	AddNaturalRock(420.0f, FVector(1.2f, 1.1f, 0.7f), 43, LHPos + FVector(-560.0f, 340.0f, 40.0f), RockMat, true);
	AddNaturalRock(440.0f, FVector(1.3f, 1.0f, 0.6f), 47, LHPos + FVector(520.0f, -320.0f, 40.0f), RockMat, true);

	// Red-and-White Striped Cylindrical Tower (24m tall!)
	const float BandHeights[6] = { 360.0f, 360.0f, 360.0f, 360.0f, 360.0f, 360.0f };
	float CurZ = 220.0f;
	for (int32 b = 0; b < 6; ++b)
	{
		const float Rad = FMath::Lerp(320.0f, 195.0f, static_cast<float>(b) / 5.0f);
		UMaterialInstanceDynamic* BandMat = (b % 2 == 0) ? LighthouseWhiteMat : LighthouseRedMat;
		FGTAMeshHelper::AddCylinder(this, WorldRoot, Rad, BandHeights[b], LHPos + FVector(0.0f, 0.0f, CurZ + BandHeights[b] * 0.5f), FRotator::ZeroRotator, BandMat, true);
		CurZ += BandHeights[b];
	}
	// Black Iron Gallery Deck, Lantern Room & Red Cupola
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 270.0f, 34.0f, LHPos + FVector(0.0f, 0.0f, CurZ + 17.0f), FRotator::ZeroRotator, DarkIronMat);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 170.0f, 260.0f, LHPos + FVector(0.0f, 0.0f, CurZ + 160.0f), FRotator::ZeroRotator, BeaconGlowMat);
	FGTAMeshHelper::AddCone(this, WorldRoot, 225.0f, 220.0f, LHPos + FVector(0.0f, 0.0f, CurZ + 380.0f), FRotator::ZeroRotator, LighthouseRedMat);

	if (UPointLightComponent* BeaconLight = NewObject<UPointLightComponent>(this, TEXT("LighthouseBeaconLight")))
	{
		BeaconLight->SetLightColor(FLinearColor(1.0f, 0.88f, 0.48f));
		BeaconLight->SetIntensity(85000.0f);
		BeaconLight->SetAttenuationRadius(12000.0f);
		BeaconLight->SetCastShadows(false);
		BeaconLight->SetRelativeLocation(LHPos + FVector(0.0f, 0.0f, CurZ + 180.0f));
		BeaconLight->SetupAttachment(WorldRoot);
		BeaconLight->RegisterComponent();
	}
}

void ASanPatinaWorldBuilder::BuildDistrict5_CavernAndSanctuary()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UMaterialInstanceDynamic* LimestoneMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.20f, 0.21f, 0.24f));
	UMaterialInstanceDynamic* WetStoneMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.15f, 0.19f, 0.22f));
	UMaterialInstanceDynamic* RiverGlowMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.10f, 0.82f, 0.86f), 2.1f);
	UMaterialInstanceDynamic* BridgeWoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.28f, 0.16f));
	UMaterialInstanceDynamic* StalactiteMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.28f, 0.29f, 0.32f));

	// =========================================================================
	// PART A: WHISPERING HOLLOW CAVERN (Origin X=0, Y=-28000, Z=-6000)
	// Enclosed 56m x 110m subterranean limestone cavern
	// =========================================================================
	const FVector CavernCenter(0.0f, -33500.0f, -6000.0f);

	// Solid Floor, Ceiling & Enclosing Walls (with collision, light-tight for Lumen mood!)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(5800.0f, 11400.0f, 120.0f), CavernCenter + FVector(0.0f, 0.0f, -60.0f), FRotator::ZeroRotator, WetStoneMat, true, TEXT("CavernFloor"));
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(6200.0f, 11800.0f, 180.0f), CavernCenter + FVector(0.0f, 0.0f, 1420.0f), FRotator::ZeroRotator, LimestoneMat, true, TEXT("CavernCeiling"));
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(240.0f, 11600.0f, 1540.0f), CavernCenter + FVector(-2900.0f, 0.0f, 700.0f), FRotator::ZeroRotator, LimestoneMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(240.0f, 11600.0f, 1540.0f), CavernCenter + FVector( 2900.0f, 0.0f, 700.0f), FRotator::ZeroRotator, LimestoneMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(6000.0f, 240.0f, 1540.0f), CavernCenter + FVector(0.0f,  5700.0f, 700.0f), FRotator::ZeroRotator, LimestoneMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(6000.0f, 240.0f, 1540.0f), CavernCenter + FVector(0.0f, -5700.0f, 700.0f), FRotator::ZeroRotator, LimestoneMat, true);

	// Organic Cavern Wall Boulders, Stalactites & Stalagmites
	for (int32 i = 0; i < 11; ++i)
	{
		const float Y = -28600.0f - i * 980.0f;
		AddNaturalRock(440.0f, FVector(1.1f, 1.3f, 1.7f), 100 + i, FVector(-2550.0f, Y, -5520.0f), LimestoneMat, true);
		AddNaturalRock(440.0f, FVector(1.1f, 1.3f, 1.7f), 200 + i, FVector( 2550.0f, Y, -5520.0f), LimestoneMat, true);

		// Hanging Stalactites
		const float SX = (i % 2 == 0 ? -1050.0f : 1100.0f);
		FGTAMeshHelper::AddCone(this, WorldRoot, 110.0f, 440.0f, FVector(SX, Y, -4820.0f), FRotator(180.0f, 0.0f, 0.0f), StalactiteMat);
		// Rising Stalagmites along walls
		FGTAMeshHelper::AddCone(this, WorldRoot, 95.0f, 340.0f, FVector(-SX * 1.45f, Y - 240.0f, -5830.0f), FRotator::ZeroRotator, StalactiteMat, true);
	}

	// Twin Stalagmites landmark near Glyph III
	FGTAMeshHelper::AddCone(this, WorldRoot, 140.0f, 560.0f, FVector(850.0f, -34900.0f, -5720.0f), FRotator::ZeroRotator, StalactiteMat, true);
	FGTAMeshHelper::AddCone(this, WorldRoot, 115.0f, 440.0f, FVector(1080.0f, -35150.0f, -5780.0f), FRotator::ZeroRotator, StalactiteMat, true);

	// Glowing Turquoise Subterranean River & Planked Timber Footbridge (Y=-33000)
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(5600.0f, 760.0f, 18.0f), FVector(0.0f, -33000.0f, -5992.0f), FRotator(0.0f, 12.0f, 0.0f), RiverGlowMat);
	// Sturdy Planked Footbridge spanning the river
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(820.0f, 1280.0f, 24.0f), FVector(0.0f, -33000.0f, -5978.0f), FRotator::ZeroRotator, BridgeWoodMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(22.0f, 1280.0f, 16.0f), FVector(-390.0f, -33000.0f, -5895.0f), FRotator::ZeroRotator, BridgeWoodMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(22.0f, 1280.0f, 16.0f), FVector( 390.0f, -33000.0f, -5895.0f), FRotator::ZeroRotator, BridgeWoodMat);

	// Glowing Turquoise Crystal Clusters & Flickering Amber Torch Sconces
	const FLinearColor TealCrystal(0.14f, 0.90f, 0.94f);
	const FLinearColor AmethystCrystal(0.62f, 0.28f, 0.98f);
	AddCrystalCluster(FVector(-1950.0f, -29400.0f, -6000.0f), TealCrystal, 1.3f, true);
	AddCrystalCluster(FVector( 1950.0f, -32400.0f, -6000.0f), TealCrystal, 1.5f, true);
	AddCrystalCluster(FVector(-1850.0f, -33600.0f, -6000.0f), AmethystCrystal, 1.4f, true);
	AddCrystalCluster(FVector( 1850.0f, -36400.0f, -6000.0f), TealCrystal, 1.4f, true);
	AddCrystalCluster(FVector( -900.0f, -38100.0f, -6000.0f), TealCrystal, 1.2f, false);
	AddCrystalCluster(FVector(  900.0f, -38100.0f, -6000.0f), TealCrystal, 1.2f, false);

	AddTorchSconce(FVector(-520.0f, -28700.0f, -6000.0f), true);
	AddTorchSconce(FVector( 520.0f, -28700.0f, -6000.0f), false);
	AddTorchSconce(FVector(-500.0f, -32300.0f, -6000.0f), true);
	AddTorchSconce(FVector( 500.0f, -33700.0f, -6000.0f), true);
	AddTorchSconce(FVector(-580.0f, -37900.0f, -6000.0f), true);
	AddTorchSconce(FVector( 580.0f, -37900.0f, -6000.0f), false);

	// --- 4 Ancient Hieroglyph Monoliths (exact ClueIds & SymbolTypes from GTAGameState + GTAInteractables) ---
	if (AHieroglyphPanel* G1 = World->SpawnActor<AHieroglyphPanel>(AHieroglyphPanel::StaticClass(), FVector(-1550.0f, -29650.0f, -6000.0f), FRotator(0.0f, 35.0f, 0.0f), SpawnParams))
	{
		G1->InitGlyph(TEXT("glyph_1_three_peaks"), TEXT("three_peaks"));
	}
	if (AHieroglyphPanel* G2 = World->SpawnActor<AHieroglyphPanel>(AHieroglyphPanel::StaticClass(), FVector(1680.0f, -32050.0f, -6000.0f), FRotator(0.0f, -145.0f, 0.0f), SpawnParams))
	{
		G2->InitGlyph(TEXT("glyph_2_water_serpent"), TEXT("water_serpent"));
	}
	if (AHieroglyphPanel* G3 = World->SpawnActor<AHieroglyphPanel>(AHieroglyphPanel::StaticClass(), FVector(1520.0f, -35250.0f, -6000.0f), FRotator(0.0f, -155.0f, 0.0f), SpawnParams))
	{
		G3->InitGlyph(TEXT("glyph_3_starburst_bear"), TEXT("starburst_bear"));
	}
	if (AHieroglyphPanel* G4 = World->SpawnActor<AHieroglyphPanel>(AHieroglyphPanel::StaticClass(), FVector(-1520.0f, -37250.0f, -6000.0f), FRotator(0.0f, 30.0f, 0.0f), SpawnParams))
	{
		G4->InitGlyph(TEXT("glyph_4_great_owl"), TEXT("great_owl"));
	}

	// --- 2 Cavern Antique Relics ---
	if (AAntiquePickup* Lantern = World->SpawnActor<AAntiquePickup>(AAntiquePickup::StaticClass(), FVector(1780.0f, -30400.0f, -6000.0f), FRotator::ZeroRotator, SpawnParams))
	{
		Lantern->InitAntique(
			TEXT("brass_miners_lantern_1888"),
			TEXT("1888 Brass Miner's Lantern"),
			980,
			0,
			TEXT("Subterranean heirloom relic—no HOA jurisdiction underground!"),
			TEXT("Hand-stamped 1888 Blue Ridge coal & copper surveyor's lantern!"));
	}
	if (AAntiquePickup* Geode = World->SpawnActor<AAntiquePickup>(AAntiquePickup::StaticClass(), FVector(-1780.0f, -34700.0f, -6000.0f), FRotator::ZeroRotator, SpawnParams))
	{
		Geode->InitAntique(
			TEXT("blue_ridge_amethyst_geode"),
			TEXT("Blue Ridge Amethyst Geode"),
			1120,
			0,
			TEXT("Found sparkling beside the subterranean river!"),
			TEXT("Cathedral-grade Appalachian amethyst and turquoise quartz cluster!"));
	}

	// --- Cavern Exit Portal -> Pappy's Homestead ---
	if (ACavePortal* ExitPortal = World->SpawnActor<ACavePortal>(ACavePortal::StaticClass(), FVector(0.0f, -28400.0f, -6000.0f), FRotator(0.0f, 180.0f, 0.0f), SpawnParams))
	{
		ExitPortal->InitPortal(
			TEXT("EXIT TO PAPPY'S HOMESTEAD"),
			TEXT("Return to Blue Ridge Homestead"),
			FVector(-26000.0f, -5850.0f, 120.0f),
			TEXT("OVERWORLD"),
			false);
	}

	// --- Locked Sun-Stone Archway Portal -> Hidden Sanctuary of the Whispering Valley ---
	if (ACavePortal* SunArch = World->SpawnActor<ACavePortal>(ACavePortal::StaticClass(), FVector(0.0f, -38450.0f, -6000.0f), FRotator::ZeroRotator, SpawnParams))
	{
		SunArch->InitPortal(
			TEXT("SUN-STONE ARCHWAY — HIDDEN SANCTUARY"),
			TEXT("Step into the Whispering Valley Sanctuary"),
			FVector(0.0f, -45400.0f, 120.0f),
			TEXT("SANCTUARY"),
			true);
	}

	// =========================================================================
	// PART B: HIDDEN SANCTUARY OF THE WHISPERING VALLEY (Origin X=0, Y=-48000, Z=0)
	// Sunlit mountain-cliff bowl with waterfall, cedar longhouses, hearth & Elder Tala
	// =========================================================================
	const FVector SancOrigin(0.0f, -48000.0f, 0.0f);
	UMaterialInstanceDynamic* SancGrassMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.54f, 0.22f));
	UMaterialInstanceDynamic* CliffMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.36f, 0.34f, 0.32f));
	UMaterialInstanceDynamic* WaterfallMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.36f, 0.90f, 0.98f), 1.9f);
	UMaterialInstanceDynamic* HearthFireMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.56f, 0.14f), 3.6f);

	// Sunlit Sanctuary Meadow Floor
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(12200.0f, 12200.0f, 120.0f), SancOrigin + FVector(0.0f, 0.0f, -60.0f), FRotator::ZeroRotator, SancGrassMat, true, TEXT("SanctuaryMeadowFloor"));

	// Towering Mountain Cliff Ring encircling the Sanctuary Bowl
	const int32 CliffCount = 26;
	for (int32 i = 0; i < CliffCount; ++i)
	{
		const float Angle = (static_cast<float>(i) / CliffCount) * TWO_PI;
		const float R = 5200.0f + FMath::Sin(i * 1.9f) * 350.0f;
		const FVector CliffPos = SancOrigin + FVector(FMath::Cos(Angle) * R, FMath::Sin(Angle) * R, 950.0f);
		AddNaturalRock(1150.0f, FVector(1.3f, 1.2f, 1.9f), 300 + i, CliffPos, CliffMat, true);
	}

	// Cascading Mountain Waterfall & Crystal Pool on North Cliff
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(860.0f, 180.0f, 2400.0f), SancOrigin + FVector(0.0f, -4550.0f, 1200.0f), FRotator::ZeroRotator, WaterfallMat);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 1180.0f, 16.0f, SancOrigin + FVector(0.0f, -3350.0f, 6.0f), FRotator::ZeroRotator, RiverGlowMat);
	AddNaturalRock(340.0f, FVector(1.2f, 1.0f, 0.7f), 350, SancOrigin + FVector(-1180.0f, -3400.0f, 110.0f), CliffMat, true);
	AddNaturalRock(360.0f, FVector(1.3f, 1.0f, 0.75f), 351, SancOrigin + FVector( 1200.0f, -3300.0f, 120.0f), CliffMat, true);

	// 3 Painted Cedar Longhouses
	AddCedarLonghouse(SancOrigin + FVector(-2550.0f, -300.0f, 0.0f), 25.0f);
	AddCedarLonghouse(SancOrigin + FVector( 2550.0f, -300.0f, 0.0f), -25.0f);
	AddCedarLonghouse(SancOrigin + FVector(-2050.0f, -2450.0f, 0.0f), 55.0f);

	// Central Stone Council Hearth Fire & Warm Light
	for (int32 r = 0; r < 10; ++r)
	{
		const float A = (static_cast<float>(r) / 10.0f) * TWO_PI;
		AddNaturalRock(48.0f, FVector(1.0f, 1.0f, 0.75f), 400 + r, SancOrigin + FVector(FMath::Cos(A) * 165.0f, FMath::Sin(A) * 165.0f, 22.0f), CliffMat);
	}
	FGTAMeshHelper::AddCone(this, WorldRoot, 86.0f, 175.0f, SancOrigin + FVector(0.0f, 0.0f, 88.0f), FRotator::ZeroRotator, HearthFireMat);
	if (UPointLightComponent* HearthLight = NewObject<UPointLightComponent>(this, TEXT("SanctuaryHearthLight")))
	{
		HearthLight->SetLightColor(FLinearColor(1.0f, 0.64f, 0.24f));
		HearthLight->SetIntensity(16000.0f);
		HearthLight->SetAttenuationRadius(3200.0f);
		HearthLight->SetCastShadows(false);
		HearthLight->SetRelativeLocation(SancOrigin + FVector(0.0f, 0.0f, 190.0f));
		HearthLight->SetupAttachment(WorldRoot);
		HearthLight->RegisterComponent();
	}

	// Autumn Oaks & Pines ringing the Sanctuary Meadow
	AddDeciduousTree(SancOrigin + FVector(-3400.0f,  1500.0f, 0.0f), 1.45f, FLinearColor(0.86f, 0.36f, 0.14f), 61);
	AddDeciduousTree(SancOrigin + FVector( 3400.0f,  1400.0f, 0.0f), 1.40f, FLinearColor(0.90f, 0.66f, 0.18f), 62);
	AddDeciduousTree(SancOrigin + FVector( 2800.0f, -2500.0f, 0.0f), 1.35f, FLinearColor(0.22f, 0.50f, 0.20f), 63);
	AddPineTree(SancOrigin + FVector(-3800.0f, -2000.0f, 0.0f), 1.5f);
	AddPineTree(SancOrigin + FVector( 3800.0f, -1800.0f, 0.0f), 1.55f);

	// Elder Tala beside the Council Hearth
	World->SpawnActor<ASanctuaryElder>(ASanctuaryElder::StaticClass(), SancOrigin + FVector(0.0f, -620.0f, 0.0f), FRotator(0.0f, 90.0f, 0.0f), SpawnParams);

	// Shortcut Portals back to Cavern & Pappy's 1910 Farmhouse
	if (ACavePortal* BackToCavern = World->SpawnActor<ACavePortal>(ACavePortal::StaticClass(), SancOrigin + FVector(0.0f, 3400.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f), SpawnParams))
	{
		BackToCavern->InitPortal(
			TEXT("RETURN TO WHISPERING CAVERN"),
			TEXT("Return to Whispering Hollow Cavern"),
			FVector(0.0f, -37400.0f, -5880.0f),
			TEXT("CAVERN"),
			false);
	}
	if (ACavePortal* ShortcutHome = World->SpawnActor<ACavePortal>(ACavePortal::StaticClass(), SancOrigin + FVector(-2650.0f, 2500.0f, 0.0f), FRotator(0.0f, 145.0f, 0.0f), SpawnParams))
	{
		ShortcutHome->InitPortal(
			TEXT("ANCIENT TRAIL TO PAPPY'S FARMHOUSE"),
			TEXT("Take Shortcut Home to 1910 Farmhouse"),
			FVector(-26000.0f, -1450.0f, 120.0f),
			TEXT("OVERWORLD"),
			false);
	}
}

void ASanPatinaWorldBuilder::SpawnVintageVWFleet()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	struct FVWSpawnDef
	{
		FString VehicleId;
		FString DisplayName;
		bool bIsBug;
		bool bIsBaja;
		bool bIsSamba;
		bool bIsWesty;
		FLinearColor BodyColor;
		FLinearColor TopColor;
		FVector Location;
		float YawDeg;
	};

	const TArray<FVWSpawnDef> Fleet = {
		// 1. '65 Split-Window VW Bus ("Turquoise Titan") at Homestead Drive
		{ TEXT("vw_bus_65_kombi"), TEXT("'65 Split-Window VW Bus (\"Turquoise Titan\")"),
		  false, false, false, false,
		  FLinearColor(0.14f, 0.58f, 0.62f), FLinearColor(0.95f, 0.93f, 0.86f),
		  FVector(-25400.0f, -900.0f, 100.0f), 15.0f },

		// 2. '71 Super Beetle Convertible at Homestead Barn
		{ TEXT("vw_bug_71_convertible"), TEXT("'71 Super Beetle Convertible"),
		  true, false, false, false,
		  FLinearColor(0.94f, 0.72f, 0.16f), FLinearColor(0.95f, 0.93f, 0.86f),
		  FVector(-24200.0f, -2300.0f, 100.0f), 90.0f },

		// 3. '67 Chrome-Bumper VW Bug ("Cherry Bomb") at Pappy's Shop
		{ TEXT("vw_bug_67_chrome"), TEXT("'67 Chrome-Bumper VW Bug (\"Cherry Bomb\")"),
		  true, false, false, false,
		  FLinearColor(0.78f, 0.11f, 0.14f), FLinearColor(0.96f, 0.94f, 0.90f),
		  FVector(-2800.0f, 2900.0f, 100.0f), -90.0f },

		// 4. '74 Bay-Window Westy Camper at Old Town Maplewood
		{ TEXT("vw_bus_74_westy"), TEXT("'74 Bay-Window Westy Camper"),
		  false, false, false, true,
		  FLinearColor(0.88f, 0.44f, 0.12f), FLinearColor(0.96f, 0.94f, 0.88f),
		  FVector(1600.0f, -2000.0f, 100.0f), 180.0f },

		// 5. '63 Sunroof Ragtop VW Bug at Bayside Swap Meet
		{ TEXT("vw_bug_63_ragtop"), TEXT("'63 Sunroof Ragtop VW Bug"),
		  true, false, false, false,
		  FLinearColor(0.30f, 0.66f, 0.48f), FLinearColor(0.95f, 0.93f, 0.86f),
		  FVector(27500.0f, 2200.0f, 100.0f), 0.0f },

		// 6. '73 Sunburst Baja Bug at Bayside Beach
		{ TEXT("vw_bug_73_baja"), TEXT("'73 Sunburst Baja Bug"),
		  true, true, false, false,
		  FLinearColor(0.96f, 0.56f, 0.10f), FLinearColor(0.18f, 0.19f, 0.22f),
		  FVector(29000.0f, 3800.0f, 100.0f), -35.0f },

		// 7. '62 23-Window Samba Microbus at Bayside Pier
		{ TEXT("vw_bus_62_samba"), TEXT("'62 23-Window Samba Microbus"),
		  false, false, true, false,
		  FLinearColor(0.76f, 0.15f, 0.16f), FLinearColor(0.96f, 0.94f, 0.86f),
		  FVector(30500.0f, 1200.0f, 100.0f), -10.0f },

		// 8. '59 Single-Cab VW Transporter Pickup at Gilded Hills
		{ TEXT("vw_bus_59_singlecab"), TEXT("'59 Single-Cab VW Transporter Pickup"),
		  false, false, false, false,
		  FLinearColor(0.24f, 0.46f, 0.64f), FLinearColor(0.94f, 0.92f, 0.84f),
		  FVector(11500.0f, -11000.0f, 100.0f), 0.0f },

		// 9. '69 Vintage Coastal VW Cruiser at Maplewood Diner
		{ TEXT("vw_bug_69_cruiser"), TEXT("'69 Vintage Coastal VW Cruiser"),
		  true, false, false, false,
		  FLinearColor(0.20f, 0.64f, 0.84f), FLinearColor(0.96f, 0.95f, 0.90f),
		  FVector(4200.0f, 2600.0f, 100.0f), -135.0f },

		// 10. '55 Oval-Window Cave VW Bug inside Whispering Hollow Cavern
		{ TEXT("vw_bug_55_cave"), TEXT("'55 Oval-Window Cave VW Bug"),
		  true, false, false, false,
		  FLinearColor(0.56f, 0.52f, 0.46f), FLinearColor(0.84f, 0.82f, 0.76f),
		  FVector(-1400.0f, -31200.0f, -5920.0f), -70.0f }
	};

	for (const FVWSpawnDef& V : Fleet)
	{
		if (AVintageVWVehicle* VW = World->SpawnActor<AVintageVWVehicle>(AVintageVWVehicle::StaticClass(), V.Location, FRotator(0.0f, V.YawDeg, 0.0f), SpawnParams))
		{
			VW->InitVehicle(V.VehicleId, V.DisplayName, V.bIsBug, V.bIsBaja, V.bIsSamba, V.bIsWesty, V.BodyColor, V.TopColor);
		}
	}
}

void ASanPatinaWorldBuilder::BuildLushMeadowGrassAndGroves()
{
	// Multi-tone lush meadow grass & wildflower palettes (warm Blue Ridge golden-hour sunlit greens!)
	UMaterialInstanceDynamic* GrassDeepMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.38f, 0.14f));
	UMaterialInstanceDynamic* GrassMidMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.26f, 0.50f, 0.18f));
	UMaterialInstanceDynamic* GrassSunlitMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.42f, 0.58f, 0.20f));
	UMaterialInstanceDynamic* CloverTurfMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.21f, 0.41f, 0.16f));
	UMaterialInstanceDynamic* SunlitTurfMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.30f, 0.49f, 0.21f));

	UMaterialInstanceDynamic* FlowerGoldMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.78f, 0.16f), 0.18f);
	UMaterialInstanceDynamic* FlowerDaisyMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.98f, 0.97f, 0.92f), 0.12f);
	UMaterialInstanceDynamic* FlowerLavenderMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.68f, 0.54f, 0.92f), 0.14f);

	auto AddMeadowZone = [&](const FVector& Center, float HalfX, float HalfY, int32 Density, int32 Seed, bool bAddFlowers)
	{
		// Subtle multi-tone ground turf variation disc underneath the 3D grass blades (breaks up flat valley floor!)
		if (!MegascansGroundMat)
		{
			if (UStaticMeshComponent* TurfDisc = FGTAMeshHelper::AddCylinder(this, WorldRoot, FMath::Max(HalfX, HalfY) * 0.92f, 2.2f,
				Center + FVector(0.0f, 0.0f, 0.5f), FRotator::ZeroRotator, (Seed % 2 == 0) ? CloverTurfMat : SunlitTurfMat))
			{
				TurfDisc->SetCastShadow(false);
				TurfDisc->bAffectDistanceFieldLighting = false;
			}
		}

		if (MegascansGrassMeshes.Num() > 0)
		{
			// Photorealistic GPU-instanced Quixel Megascans meadow grass (1-2 fast ISM draw calls per zone!)
			const int32 PrimaryIdx = FMath::Abs(Seed) % MegascansGrassMeshes.Num();
			FGTAMeshHelper::AddInstancedFoliagePatch(this, WorldRoot, MegascansGrassMeshes[PrimaryIdx], 44.0f, HalfX, HalfY, Density * 2, Seed, Center);
			if (MegascansGrassMeshes.Num() > 1)
			{
				const int32 SecondaryIdx = (PrimaryIdx + 1) % MegascansGrassMeshes.Num();
				FGTAMeshHelper::AddInstancedFoliagePatch(this, WorldRoot, MegascansGrassMeshes[SecondaryIdx], 36.0f, HalfX * 0.92f, HalfY * 0.92f, FMath::Max(10, Density), Seed + 131, Center);
			}
		}
		else
		{
			// 3 layered shades of curved 3D grass blades batched into just 3 fast draw calls!
			FGTAMeshHelper::AddGrassPatchMesh(this, WorldRoot, HalfX, HalfY, Density, 5, 22.0f, 44.0f, Seed,       Center, GrassDeepMat);
			FGTAMeshHelper::AddGrassPatchMesh(this, WorldRoot, HalfX, HalfY, Density, 4, 26.0f, 52.0f, Seed + 101, Center, GrassMidMat);
			FGTAMeshHelper::AddGrassPatchMesh(this, WorldRoot, HalfX, HalfY, FMath::Max(8, Density / 2), 4, 18.0f, 38.0f, Seed + 203, Center, GrassSunlitMat);
		}

		if (bAddFlowers)
		{
			UMaterialInstanceDynamic* FMat = (Seed % 3 == 0) ? FlowerGoldMat : ((Seed % 3 == 1) ? FlowerDaisyMat : FlowerLavenderMat);
			FGTAMeshHelper::AddWildflowerPatchMesh(this, WorldRoot, HalfX * 0.88f, HalfY * 0.88f, FMath::Max(10, Density / 2), 34.0f, 7.5f, Seed + 307, Center, FMat);
		}
	};

	// =========================================================================
	// 1. PAPPY'S 1910 BLUE RIDGE HOMESTEAD: LUSH PASTURES, WILDFLOWERS & PORCH SHRUBS
	// =========================================================================
	// Framing Pappy's farmhouse, driveway edges, barn pasture & cavern trail (keeping roads/driveway/buildings clear!)
	AddMeadowZone(FVector(-28800.0f, -1350.0f, 0.0f),  900.0f,  550.0f, 28, 1001, true);  // NW front lawn beside farmhouse
	AddMeadowZone(FVector(-26800.0f, -1100.0f, 0.0f),  700.0f,  360.0f, 24, 1002, true);  // Between farmhouse & Hollow Rd
	AddMeadowZone(FVector(-23200.0f, -1300.0f, 0.0f),  850.0f,  480.0f, 26, 1003, true);  // East pasture beside driveway
	AddMeadowZone(FVector(-21200.0f, -2600.0f, 0.0f), 1100.0f, 1100.0f, 32, 1004, true);  // Wide open meadow east of junk trailer
	AddMeadowZone(FVector(-23800.0f, -5200.0f, 0.0f), 1400.0f,  950.0f, 34, 1005, true);  // South pasture behind barn
	AddMeadowZone(FVector(-29600.0f, -3400.0f, 0.0f),  750.0f, 1100.0f, 26, 1006, false); // West woods beside garden
	AddMeadowZone(FVector(-27400.0f, -6100.0f, 0.0f),  900.0f,  600.0f, 24, 1007, true);  // Woodland glade near cavern trail
	AddMeadowZone(FVector(-26200.0f,  1550.0f, 0.0f), 2600.0f,  700.0f, 40, 1008, true);  // North meadow across Hollow Road!

	// Cozy foundation shrubs flanking Pappy's 1910 farmhouse porch, mailbox & barn corners
	const FLinearColor LaurelGreen(0.15f, 0.39f, 0.16f);
	const FLinearColor BoxwoodGreen(0.20f, 0.45f, 0.18f);
	const FLinearColor AzaleaRose(0.22f, 0.44f, 0.22f);
	AddShrubCluster(FVector(-26220.0f, -1820.0f, 0.0f), 1.05f, BoxwoodGreen, 11);
	AddShrubCluster(FVector(-26220.0f, -2980.0f, 0.0f), 1.05f, BoxwoodGreen, 12);
	AddShrubCluster(FVector(-26060.0f, -2660.0f, 0.0f), 0.85f, LaurelGreen,  13);
	AddShrubCluster(FVector(-24850.0f,  -880.0f, 0.0f), 0.78f, AzaleaRose,   14); // Beside roadside mailbox
	AddShrubCluster(FVector(-25020.0f, -3850.0f, 0.0f), 1.15f, LaurelGreen,  15); // Barn corner
	AddShrubCluster(FVector(-23380.0f, -3850.0f, 0.0f), 1.10f, LaurelGreen,  16);

	// Extra Blue Ridge trees filling out the scenic countryside around the Homestead & Hollow Road!
	const FLinearColor OakGreen(0.16f, 0.42f, 0.16f);
	const FLinearColor DeepOak(0.13f, 0.36f, 0.15f);
	const FLinearColor AutumnMaple(0.82f, 0.34f, 0.13f);
	const FLinearColor GoldenHickory(0.84f, 0.62f, 0.16f);

	AddDeciduousTree(FVector(-28400.0f,  -950.0f, 0.0f), 1.15f, OakGreen,      101);
	AddDeciduousTree(FVector(-24500.0f,  1550.0f, 0.0f), 1.35f, AutumnMaple,   102);
	AddDeciduousTree(FVector(-21800.0f,  1650.0f, 0.0f), 1.30f, GoldenHickory, 103);
	AddDeciduousTree(FVector(-19600.0f, -1750.0f, 0.0f), 1.40f, OakGreen,      104);
	AddDeciduousTree(FVector(-17400.0f,  1600.0f, 0.0f), 1.35f, DeepOak,       105);
	AddDeciduousTree(FVector(-15200.0f, -1650.0f, 0.0f), 1.25f, GoldenHickory, 106);
	AddDeciduousTree(FVector(-12800.0f,  1550.0f, 0.0f), 1.30f, AutumnMaple,   107);
	AddDeciduousTree(FVector(-10800.0f, -1550.0f, 0.0f), 1.25f, OakGreen,      108);

	AddPineTree(FVector(-29600.0f,  1950.0f, 0.0f), 1.45f);
	AddPineTree(FVector(-27400.0f,  2350.0f, 0.0f), 1.35f);
	AddPineTree(FVector(-20200.0f, -3800.0f, 0.0f), 1.40f);
	AddPineTree(FVector(-18400.0f, -1950.0f, 0.0f), 1.30f);
	AddPineTree(FVector(-16200.0f,  1900.0f, 0.0f), 1.45f);
	AddPineTree(FVector(-13800.0f, -1850.0f, 0.0f), 1.35f);
	AddPineTree(FVector(-11600.0f,  1950.0f, 0.0f), 1.30f);

	// =========================================================================
	// 2. HOLLOW ROAD & MAPLEWOOD BLVD SCENIC GRASSY VERGES & PARK LAWNS
	// =========================================================================
	for (int32 i = 0; i < 6; ++i)
	{
		const float RX = -20500.0f + i * 2100.0f;
		AddMeadowZone(FVector(RX,  1250.0f, 0.0f), 920.0f, 440.0f, 22, 1100 + i * 2,     (i % 2 == 0));
		AddMeadowZone(FVector(RX, -1250.0f, 0.0f), 920.0f, 440.0f, 22, 1101 + i * 2,     (i % 2 == 1));
	}
	// Scenic grass & shade trees along East Maplewood approach toward Gilded Hills & Bayside
	for (int32 i = 0; i < 5; ++i)
	{
		const float EX = 10400.0f + i * 3100.0f;
		AddMeadowZone(FVector(EX,  1350.0f, 0.0f), 1150.0f, 520.0f, 24, 1200 + i * 2, true);
		AddMeadowZone(FVector(EX, -1350.0f, 0.0f), 1150.0f, 520.0f, 24, 1201 + i * 2, false);
		AddDeciduousTree(FVector(EX + 400.0f, 1850.0f, 0.0f), 1.25f, (i % 2 == 0) ? OakGreen : GoldenHickory, 130 + i);
		if (FMath::Abs(EX - 15000.0f) > 1400.0f)
		{
			AddDeciduousTree(FVector(EX - 350.0f, -1850.0f, 0.0f), 1.20f, (i % 2 == 0) ? AutumnMaple : DeepOak, 140 + i);
		}
	}

	// Old Town Maplewood lush park greenery around Town Square & Pappy's Antiques
	AddMeadowZone(FVector( 3800.0f,  4600.0f, 0.0f), 1000.0f, 750.0f, 26, 1301, true);
	AddMeadowZone(FVector(-6600.0f,  3600.0f, 0.0f),  900.0f, 800.0f, 24, 1302, true);
	AddMeadowZone(FVector(-4200.0f, -3200.0f, 0.0f), 1200.0f, 700.0f, 26, 1303, false);
	AddDeciduousTree(FVector( 3600.0f,  4400.0f, 0.0f), 1.35f, OakGreen,      151);
	AddDeciduousTree(FVector(-6400.0f,  4200.0f, 0.0f), 1.30f, AutumnMaple,   152);
	AddDeciduousTree(FVector( -200.0f,  4800.0f, 0.0f), 1.25f, GoldenHickory, 153);
	AddShrubCluster(FVector(  250.0f,  2150.0f, 0.0f), 1.10f, BoxwoodGreen,   21);
	AddShrubCluster(FVector( 2950.0f,  2150.0f, 0.0f), 1.10f, BoxwoodGreen,   22);

	// =========================================================================
	// 3. GILDED HILLS MANICURED ESTATE LAWNS, SHRUB HEDGES & GRAND OAKS
	// =========================================================================
	AddMeadowZone(FVector(14200.0f, -15200.0f, 0.0f), 1400.0f, 1200.0f, 28, 1401, true);
	AddMeadowZone(FVector(20200.0f, -15200.0f, 0.0f), 1400.0f, 1200.0f, 28, 1402, true);
	AddMeadowZone(FVector(17200.0f, -12400.0f, 0.0f), 1500.0f,  850.0f, 26, 1403, false);
	AddDeciduousTree(FVector(12200.0f, -13800.0f, 0.0f), 1.35f, OakGreen,      161);
	AddDeciduousTree(FVector(22200.0f, -13800.0f, 0.0f), 1.40f, GoldenHickory, 162);
	AddDeciduousTree(FVector(12200.0f, -18600.0f, 0.0f), 1.30f, AutumnMaple,   163);
	AddDeciduousTree(FVector(22200.0f, -18600.0f, 0.0f), 1.35f, DeepOak,       164);
	for (int32 h = 0; h < 6; ++h)
	{
		AddShrubCluster(FVector(13200.0f + h * 1600.0f, -11200.0f, 0.0f), 1.20f, BoxwoodGreen, 30 + h);
	}

	// =========================================================================
	// 4. HIDDEN SANCTUARY OF THE WHISPERING VALLEY: LUSH HIGHLAND MEADOWS & WILDFLOWERS
	// =========================================================================
	const FVector SancOrigin(0.0f, -48000.0f, 0.0f);
	AddMeadowZone(SancOrigin + FVector(-2200.0f,  1200.0f, 0.0f), 1100.0f, 950.0f, 30, 1501, true);
	AddMeadowZone(SancOrigin + FVector( 2200.0f,  1200.0f, 0.0f), 1100.0f, 950.0f, 30, 1502, true);
	AddMeadowZone(SancOrigin + FVector(-2400.0f, -1900.0f, 0.0f), 1100.0f, 900.0f, 28, 1503, true);
	AddMeadowZone(SancOrigin + FVector( 2400.0f, -1900.0f, 0.0f), 1100.0f, 900.0f, 28, 1504, true);
	AddShrubCluster(SancOrigin + FVector(-1400.0f, -200.0f, 0.0f), 1.15f, LaurelGreen, 41);
	AddShrubCluster(SancOrigin + FVector( 1400.0f, -200.0f, 0.0f), 1.15f, LaurelGreen, 42);
}

void ASanPatinaWorldBuilder::AddDeciduousTree(const FVector& Location, float Scale, const FLinearColor& CanopyColor, int32 Seed)
{
	if (MegascansOakMeshes.Num() > 0)
	{
		FRandomStream Rng(Seed * 97 + 13);
		UStaticMesh* OakMesh = MegascansOakMeshes[FMath::Abs(Seed) % MegascansOakMeshes.Num()];
		const float Yaw = Rng.FRandRange(0.0f, 360.0f);
		FGTAMeshHelper::AddAutoFittedStaticMesh(this, WorldRoot, OakMesh, 690.0f * Scale, Location, FRotator(0.0f, Yaw, 0.0f), false, true);
		// Invisible core trunk collision cylinder so Pappy & VWs collide smoothly with the trunk
		if (UStaticMeshComponent* TrunkCol = FGTAMeshHelper::AddCylinder(this, WorldRoot, 28.0f * Scale, 280.0f * Scale, Location + FVector(0.0f, 0.0f, 140.0f * Scale), FRotator::ZeroRotator, nullptr, true))
		{
			TrunkCol->SetVisibility(false);
			TrunkCol->SetCastShadow(false);
		}
		return;
	}

	UMaterialInstanceDynamic* BarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.28f, 0.19f, 0.12f));
	UMaterialInstanceDynamic* BarkDarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.20f, 0.13f, 0.08f));

	// 3-tone sunlit-to-shaded leafy canopy palette for genuine UE5 Lumen depth!
	const FLinearColor DeepShadeColor(CanopyColor.R * 0.58f, CanopyColor.G * 0.62f, CanopyColor.B * 0.60f, 1.0f);
	const FLinearColor SunlitTipColor = FMath::Lerp(CanopyColor, FLinearColor(0.95f, 0.88f, 0.38f, 1.0f), 0.28f);
	UMaterialInstanceDynamic* LeafDeepMat = FGTAMeshHelper::CreateMaterial(this, DeepShadeColor);
	UMaterialInstanceDynamic* LeafMidMat = FGTAMeshHelper::CreateMaterial(this, CanopyColor);
	UMaterialInstanceDynamic* LeafSunMat = FGTAMeshHelper::CreateMaterial(this, SunlitTipColor);

	FRandomStream Rng(Seed * 97 + 13);
	const float LeanX = Rng.FRandRange(-24.0f, 24.0f) * Scale;
	const float LeanY = Rng.FRandRange(-24.0f, 24.0f) * Scale;

	// 1. Gnarled, root-flared, organically curving bark trunk (sculpted tube with bark ridge ripples!)
	const TArray<FSculptRing> TrunkRings = {
		{ FVector(0.0f,           0.0f,          -10.0f * Scale), 56.0f * Scale, 54.0f * Scale, 0.0f, 0.0f, 6.5f * Scale, 5.0f, 0.0f }, // Root buttress flare
		{ FVector(LeanX * 0.12f,  LeanY * 0.12f,  45.0f * Scale), 38.0f * Scale, 36.0f * Scale, 0.0f, 0.0f, 3.2f * Scale, 5.0f, 0.8f },
		{ FVector(LeanX * 0.35f,  LeanY * 0.35f, 130.0f * Scale), 31.0f * Scale, 30.0f * Scale, 0.0f, 0.0f, 2.2f * Scale, 6.0f, 1.7f },
		{ FVector(LeanX * 0.68f,  LeanY * 0.68f, 220.0f * Scale), 27.0f * Scale, 26.0f * Scale, 0.0f, 0.0f, 2.0f * Scale, 5.0f, 2.5f },
		{ FVector(LeanX,          LeanY,         300.0f * Scale), 23.0f * Scale, 22.0f * Scale, 0.0f, 0.0f, 1.5f * Scale, 5.0f, 3.2f }  // Main crown fork
	};
	FGTAMeshHelper::AddSculptedTube(this, WorldRoot, TrunkRings, 12, Location, BarkMat, true);
	// Simple core collision cylinder tucked inside trunk so Pappy/VWs collide cleanly
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 28.0f * Scale, 280.0f * Scale, Location + FVector(LeanX * 0.4f, LeanY * 0.4f, 140.0f * Scale), FRotator::ZeroRotator, BarkDarkMat, true);

	// 2. 5 diverging sculptural main limbs & secondary boughs reaching up into the foliage crown!
	const FVector ForkPt(LeanX, LeanY, 275.0f * Scale);
	TArray<FVector> DeepCenters;   TArray<float> DeepRadii;
	TArray<FVector> MidCenters;    TArray<float> MidRadii;
	TArray<FVector> SunCenters;    TArray<float> SunRadii;

	// Central interior shade & sunlit crown cap
	DeepCenters.Add(ForkPt + FVector(0.0f, 0.0f, 120.0f * Scale));
	DeepRadii.Add(150.0f * Scale);
	SunCenters.Add(ForkPt + FVector(Rng.FRandRange(-28.0f, 28.0f) * Scale, Rng.FRandRange(-28.0f, 28.0f) * Scale, 275.0f * Scale));
	SunRadii.Add(125.0f * Scale);

	const int32 NumLimbs = 5;
	for (int32 b = 0; b < NumLimbs; ++b)
	{
		const float Ang = (static_cast<float>(b) / static_cast<float>(NumLimbs)) * TWO_PI + Rng.FRandRange(-0.26f, 0.26f);
		const float Reach = Rng.FRandRange(155.0f, 225.0f) * Scale;
		const float Rise = Rng.FRandRange(125.0f, 190.0f) * Scale;
		const FVector Dir(FMath::Cos(Ang), FMath::Sin(Ang), 0.0f);

		const FVector MidLimb = ForkPt + Dir * (Reach * 0.52f) + FVector(0.0f, 0.0f, Rise * 0.58f);
		const FVector TipLimb = ForkPt + Dir * Reach + FVector(0.0f, 0.0f, Rise);

		const TArray<FSculptRing> LimbRings = {
			{ ForkPt + FVector(0.0f, 0.0f, -15.0f * Scale), 16.0f * Scale, 15.0f * Scale, 0.0f, 0.0f, 1.0f * Scale, 4.0f, 0.0f },
			{ MidLimb,                                      11.0f * Scale, 10.5f * Scale, 0.0f, 0.0f, 0.8f * Scale, 4.0f, 1.0f },
			{ TipLimb,                                       5.5f * Scale,  5.0f * Scale, 0.0f, 0.0f, 0.4f * Scale, 4.0f, 2.0f }
		};
		if (UProceduralMeshComponent* LimbPMC = FGTAMeshHelper::AddSculptedTube(this, WorldRoot, LimbRings, 8, Location, (b % 2 == 0) ? BarkMat : BarkDarkMat, true))
		{
			LimbPMC->SetCastShadow(false);
		}

		// Populate multi-layered ruffled leaf clusters along each branch!
		DeepCenters.Add(MidLimb + FVector(0.0f, 0.0f, 18.0f * Scale));
		DeepRadii.Add(Rng.FRandRange(95.0f, 125.0f) * Scale);

		MidCenters.Add(TipLimb + FVector(0.0f, 0.0f, 15.0f * Scale));
		MidRadii.Add(Rng.FRandRange(110.0f, 145.0f) * Scale);

		// Secondary outer foliage cluster for rich wide oak/maple silhouette
		const FVector Perp(-Dir.Y, Dir.X, 0.0f);
		MidCenters.Add(TipLimb + Perp * (70.0f * Scale) + FVector(0.0f, 0.0f, 35.0f * Scale));
		MidRadii.Add(Rng.FRandRange(88.0f, 118.0f) * Scale);

		// Warm sunlit upper foliage tuft catching golden sunbeams
		SunCenters.Add(TipLimb * 0.72f + ForkPt * 0.28f + FVector(0.0f, 0.0f, 115.0f * Scale));
		SunRadii.Add(Rng.FRandRange(90.0f, 118.0f) * Scale);
	}

	// 3. Batch all 22 ruffled leaf clusters into 3 super-fast Lumen-lit foliage meshes!
	FGTAMeshHelper::AddBatchedFoliageCanopy(this, WorldRoot, DeepCenters, DeepRadii, Seed + 11, Location, LeafDeepMat);
	FGTAMeshHelper::AddBatchedFoliageCanopy(this, WorldRoot, MidCenters,  MidRadii,  Seed + 37, Location, LeafMidMat);
	if (UProceduralMeshComponent* SunCanopy = FGTAMeshHelper::AddBatchedFoliageCanopy(this, WorldRoot, SunCenters, SunRadii, Seed + 73, Location, LeafSunMat))
	{
		SunCanopy->SetCastShadow(false);
	}
}

void ASanPatinaWorldBuilder::AddPineTree(const FVector& Location, float Scale)
{
	const int32 Seed = FMath::Abs(FMath::RoundToInt(Location.X * 0.07f + Location.Y * 0.13f));
	if (MegascansPineMeshes.Num() > 0)
	{
		FRandomStream Rng(Seed * 71 + 5);
		UStaticMesh* PineMesh = MegascansPineMeshes[Seed % MegascansPineMeshes.Num()];
		FGTAMeshHelper::AddAutoFittedStaticMesh(this, WorldRoot, PineMesh, 880.0f * Scale, Location, FRotator(0.0f, Rng.FRandRange(0.0f, 360.0f), 0.0f), false, true);
		if (UStaticMeshComponent* TrunkCol = FGTAMeshHelper::AddCylinder(this, WorldRoot, 24.0f * Scale, 260.0f * Scale, Location + FVector(0.0f, 0.0f, 130.0f * Scale), FRotator::ZeroRotator, nullptr, true))
		{
			TrunkCol->SetVisibility(false);
			TrunkCol->SetCastShadow(false);
		}
		return;
	}

	UMaterialInstanceDynamic* BarkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.26f, 0.16f, 0.10f));
	UMaterialInstanceDynamic* PineDeepMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.08f, 0.23f, 0.11f));
	UMaterialInstanceDynamic* PineSunMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.34f, 0.15f));

	// Tapered rough-bark evergreen trunk with root flare
	const TArray<FSculptRing> PineTrunk = {
		{ FVector(0.0f, 0.0f, -10.0f * Scale), 40.0f * Scale, 38.0f * Scale, 0.0f, 0.0f, 4.0f * Scale, 5.0f, 0.0f },
		{ FVector(0.0f, 0.0f,  55.0f * Scale), 28.0f * Scale, 27.0f * Scale, 0.0f, 0.0f, 2.2f * Scale, 6.0f, 1.0f },
		{ FVector(0.0f, 0.0f, 220.0f * Scale), 21.0f * Scale, 20.0f * Scale, 0.0f, 0.0f, 1.6f * Scale, 5.0f, 2.0f },
		{ FVector(0.0f, 0.0f, 520.0f * Scale), 11.0f * Scale, 11.0f * Scale, 0.0f, 0.0f, 0.8f * Scale, 4.0f, 3.0f },
		{ FVector(0.0f, 0.0f, 840.0f * Scale),  2.5f * Scale,  2.5f * Scale, 0.0f, 0.0f, 0.0f,         3.0f, 0.0f }
	};
	FGTAMeshHelper::AddSculptedTube(this, WorldRoot, PineTrunk, 10, Location, BarkMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 24.0f * Scale, 260.0f * Scale, Location + FVector(0.0f, 0.0f, 130.0f * Scale), FRotator::ZeroRotator, BarkMat, true);

	// 6 overlapping star-fluted, jagged, drooping evergreen bough tiers (replaces smooth traffic cones!)
	struct FPineTierDef { float BaseZ; float BotR; float TopR; float H; int32 Boughs; float Droop; bool bSunlit; };
	const TArray<FPineTierDef> Tiers = {
		{ 185.0f, 215.0f, 58.0f, 210.0f, 9, 44.0f, false },
		{ 310.0f, 185.0f, 48.0f, 195.0f, 9, 38.0f, true  },
		{ 430.0f, 152.0f, 40.0f, 180.0f, 8, 32.0f, false },
		{ 545.0f, 120.0f, 30.0f, 165.0f, 8, 26.0f, true  },
		{ 650.0f,  86.0f, 18.0f, 145.0f, 7, 20.0f, false },
		{ 745.0f,  52.0f,  4.0f, 135.0f, 6, 12.0f, true  }
	};
	for (int32 i = 0; i < Tiers.Num(); ++i)
	{
		const FPineTierDef& T = Tiers[i];
		if (UProceduralMeshComponent* TierPMC = FGTAMeshHelper::AddPineBoughTier(
			this, WorldRoot,
			T.BotR * Scale, T.TopR * Scale, T.H * Scale,
			T.Boughs, T.Droop * Scale, Seed + i * 19,
			Location + FVector(0.0f, 0.0f, T.BaseZ * Scale),
			T.bSunlit ? PineSunMat : PineDeepMat))
		{
			if (i % 2 == 1)
			{
				TierPMC->SetCastShadow(false);
			}
		}
	}
}

void ASanPatinaWorldBuilder::AddPalmTree(const FVector& Location, float HeightCm, float LeanYawDeg)
{
	if (MegascansPalmMeshes.Num() > 0)
	{
		const int32 Seed = FMath::Abs(FMath::RoundToInt(Location.X * 0.09f + Location.Y * 0.11f));
		UStaticMesh* PalmMesh = MegascansPalmMeshes[Seed % MegascansPalmMeshes.Num()];
		FGTAMeshHelper::AddAutoFittedStaticMesh(this, WorldRoot, PalmMesh, HeightCm + 160.0f, Location, FRotator(0.0f, LeanYawDeg, 0.0f), false, true);
		if (UStaticMeshComponent* TrunkCol = FGTAMeshHelper::AddCylinder(this, WorldRoot, 20.0f, 240.0f, Location + FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator, nullptr, true))
		{
			TrunkCol->SetVisibility(false);
			TrunkCol->SetCastShadow(false);
		}
		return;
	}

	UMaterialInstanceDynamic* TrunkMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.44f, 0.34f, 0.22f));
	UMaterialInstanceDynamic* CoconutMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.32f, 0.20f, 0.10f));
	UMaterialInstanceDynamic* FrondDeepMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.14f, 0.44f, 0.16f));
	UMaterialInstanceDynamic* FrondSunMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.24f, 0.56f, 0.20f));

	const float RadYaw = FMath::DegreesToRadians(LeanYawDeg);
	const FVector LeanDir(FMath::Cos(RadYaw), FMath::Sin(RadYaw), 0.0f);
	const float SweepDist = HeightCm * 0.15f;

	// Gracefully curving 9-ring ringed coconut-palm trunk with flared base
	TArray<FSculptRing> PalmRings;
	constexpr int32 NumSegs = 9;
	for (int32 i = 0; i <= NumSegs; ++i)
	{
		const float T = static_cast<float>(i) / static_cast<float>(NumSegs);
		const float Curve = T * T;
		const float BaseR = FMath::Lerp(28.0f, 14.5f, T) + ((i == 0) ? 10.0f : 0.0f) + ((i % 2 == 1) ? 1.8f : 0.0f);
		const FVector RingPos = LeanDir * (Curve * SweepDist) + FVector(0.0f, 0.0f, T * HeightCm);
		PalmRings.Add({ RingPos, BaseR, BaseR, 0.0f, 0.0f, 0.9f, 6.0f, static_cast<float>(i) });
	}
	FGTAMeshHelper::AddSculptedTube(this, WorldRoot, PalmRings, 10, Location, TrunkMat, true);
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 20.0f, 240.0f, Location + FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator, TrunkMat, true);

	const FVector CrownPos = Location + LeanDir * SweepDist + FVector(0.0f, 0.0f, HeightCm);

	// Cluster of 4 tropical coconuts tucked cleanly under the crown
	for (int32 c = 0; c < 4; ++c)
	{
		const float CAng = (static_cast<float>(c) / 4.0f) * TWO_PI + RadYaw;
		FGTAMeshHelper::AddSphere(this, WorldRoot, 14.5f, CrownPos + FVector(FMath::Cos(CAng) * 18.0f, FMath::Sin(CAng) * 18.0f, -16.0f), FVector(0.95f, 0.95f, 1.15f), CoconutMat);
	}

	// 12 real arched, drooping feathered palm fronds in 2 lush tiers (NO flat boards!)
	for (int32 i = 0; i < 6; ++i)
	{
		const float LowerYaw = (static_cast<float>(i) / 6.0f) * 360.0f + LeanYawDeg;
		FGTAMeshHelper::AddPalmFrond(this, WorldRoot, 310.0f, 82.0f, 75.0f, 155.0f, 10,
			CrownPos + FVector(0.0f, 0.0f, -8.0f), FRotator(0.0f, LowerYaw, 0.0f), FrondDeepMat);

		const float UpperYaw = LowerYaw + 30.0f;
		FGTAMeshHelper::AddPalmFrond(this, WorldRoot, 265.0f, 72.0f, 125.0f, 95.0f, 9,
			CrownPos + FVector(0.0f, 0.0f, 8.0f), FRotator(0.0f, UpperYaw, 0.0f), FrondSunMat);
	}
}

void ASanPatinaWorldBuilder::AddShrubCluster(const FVector& Location, float Scale, const FLinearColor& FoliageColor, int32 Seed)
{
	if (MegascansShrubMeshes.Num() > 0)
	{
		FRandomStream Rng(Seed * 53 + 7);
		UStaticMesh* ShrubMesh = MegascansShrubMeshes[FMath::Abs(Seed) % MegascansShrubMeshes.Num()];
		FGTAMeshHelper::AddAutoFittedStaticMesh(this, WorldRoot, ShrubMesh, 118.0f * Scale, Location, FRotator(0.0f, Rng.FRandRange(0.0f, 360.0f), 0.0f), false, true);
		return;
	}

	const FLinearColor DeepCol(FoliageColor.R * 0.65f, FoliageColor.G * 0.68f, FoliageColor.B * 0.65f, 1.0f);
	const FLinearColor SunCol = FMath::Lerp(FoliageColor, FLinearColor(0.88f, 0.84f, 0.36f, 1.0f), 0.22f);
	UMaterialInstanceDynamic* BaseMat = FGTAMeshHelper::CreateMaterial(this, DeepCol);
	UMaterialInstanceDynamic* TopMat = FGTAMeshHelper::CreateMaterial(this, SunCol);

	FRandomStream Rng(Seed * 53 + 7);
	TArray<FVector> BaseCenters; TArray<float> BaseRadii;
	TArray<FVector> TopCenters;  TArray<float> TopRadii;

	for (int32 i = 0; i < 4; ++i)
	{
		const float Ang = (static_cast<float>(i) / 4.0f) * TWO_PI + Rng.FRandRange(-0.4f, 0.4f);
		const float Dist = Rng.FRandRange(22.0f, 52.0f) * Scale;
		BaseCenters.Add(FVector(FMath::Cos(Ang) * Dist, FMath::Sin(Ang) * Dist, Rng.FRandRange(28.0f, 44.0f) * Scale));
		BaseRadii.Add(Rng.FRandRange(42.0f, 58.0f) * Scale);
	}
	for (int32 i = 0; i < 3; ++i)
	{
		const float Ang = (static_cast<float>(i) / 3.0f) * TWO_PI + 0.6f;
		const float Dist = Rng.FRandRange(10.0f, 32.0f) * Scale;
		TopCenters.Add(FVector(FMath::Cos(Ang) * Dist, FMath::Sin(Ang) * Dist, Rng.FRandRange(52.0f, 70.0f) * Scale));
		TopRadii.Add(Rng.FRandRange(34.0f, 48.0f) * Scale);
	}

	FGTAMeshHelper::AddBatchedFoliageCanopy(this, WorldRoot, BaseCenters, BaseRadii, Seed + 5,  Location, BaseMat);
	if (UProceduralMeshComponent* TopShrub = FGTAMeshHelper::AddBatchedFoliageCanopy(this, WorldRoot, TopCenters, TopRadii, Seed + 23, Location, TopMat))
	{
		TopShrub->SetCastShadow(false);
	}
}

void ASanPatinaWorldBuilder::AddNaturalRock(float RadiusCm, const FVector& ScaleVec, int32 Seed, const FVector& Location, UMaterialInterface* FallbackMat, bool bCollision)
{
	if (MegascansRockMeshes.Num() > 0)
	{
		FRandomStream Rng(Seed * 41 + 19);
		UStaticMesh* RockMesh = MegascansRockMeshes[FMath::Abs(Seed) % MegascansRockMeshes.Num()];
		const float TargetH = FMath::Max(40.0f, RadiusCm * 1.9f * static_cast<float>(ScaleVec.Z));
		const FVector GroundBase = Location - FVector(0.0f, 0.0f, RadiusCm * 0.55f * static_cast<float>(ScaleVec.Z));
		FGTAMeshHelper::AddAutoFittedStaticMesh(this, WorldRoot, RockMesh, TargetH, GroundBase, FRotator(0.0f, Rng.FRandRange(0.0f, 360.0f), 0.0f), bCollision, RadiusCm >= 120.0f);
		return;
	}

	FGTAMeshHelper::AddBoulder(this, WorldRoot, RadiusCm, ScaleVec, Seed, Location, FallbackMat, bCollision);
}

void ASanPatinaWorldBuilder::AddStreetLamp(const FVector& Location, float YawDeg, bool bWithPointLight)
{
	UMaterialInstanceDynamic* IronMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.15f, 0.17f, 0.19f));
	UMaterialInstanceDynamic* BulbMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.88f, 0.58f), 0.35f);
	NightLampMaterials.Add(BulbMat);

	const float Rad = FMath::DegreesToRadians(YawDeg);
	const FVector ArmDir(FMath::Cos(Rad), FMath::Sin(Rad), 0.0f);

	FGTAMeshHelper::AddCylinder(this, WorldRoot, 14.0f, 540.0f, Location + FVector(0.0f, 0.0f, 270.0f), FRotator::ZeroRotator, IronMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(120.0f, 12.0f, 12.0f), Location + ArmDir * 55.0f + FVector(0.0f, 0.0f, 535.0f), FRotator(0.0f, YawDeg, 0.0f), IronMat);
	const FVector GlobePos = Location + ArmDir * 108.0f + FVector(0.0f, 0.0f, 515.0f);
	FGTAMeshHelper::AddSphere(this, WorldRoot, 26.0f, GlobePos, FVector::OneVector, BulbMat);

	if (bWithPointLight)
	{
		if (UPointLightComponent* LampLight = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("StreetLampLight"))))
		{
			LampLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.50f));
			LampLight->SetIntensity(0.0f);
			LampLight->SetAttenuationRadius(2400.0f);
			LampLight->SetCastShadows(false);
			LampLight->SetRelativeLocation(GlobePos - FVector(0.0f, 0.0f, 35.0f));
			LampLight->SetupAttachment(WorldRoot);
			LampLight->RegisterComponent();
			NightPointLights.Add(LampLight);
		}
	}
}

void ASanPatinaWorldBuilder::AddEstateDisplayTable(
	const FVector& Location,
	const FString& AntiqueId,
	const FString& DisplayName,
	int32 BaseValue,
	int32 HeatStars,
	const FString& PappyNote,
	const FString& Shoutout)
{
	UMaterialInstanceDynamic* ClothMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.94f, 0.90f, 0.82f));
	UMaterialInstanceDynamic* TrimMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.76f, 0.18f, 0.22f));

	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(150.0f, 110.0f, 78.0f), Location + FVector(0.0f, 0.0f, 39.0f), FRotator::ZeroRotator, ClothMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(156.0f, 116.0f, 14.0f), Location + FVector(0.0f, 0.0f, 75.0f), FRotator::ZeroRotator, TrimMat);

	if (UWorld* World = GetWorld())
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		if (AAntiquePickup* Pickup = World->SpawnActor<AAntiquePickup>(AAntiquePickup::StaticClass(), Location + FVector(0.0f, 0.0f, 84.0f), FRotator::ZeroRotator, SpawnParams))
		{
			Pickup->InitAntique(AntiqueId, DisplayName, BaseValue, HeatStars, Shoutout, PappyNote);
		}
	}
}

void ASanPatinaWorldBuilder::AddSwapMeetTent(const FVector& Location, float YawDeg, const FLinearColor& CanopyColor, UMaterialInterface* PoleMat)
{
	UMaterialInstanceDynamic* CanopyMat = FGTAMeshHelper::CreateMaterial(this, CanopyColor);
	UMaterialInstanceDynamic* TableMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.86f, 0.84f, 0.78f));

	const float HalfW = 240.0f;
	for (float DX : { -HalfW, HalfW })
	{
		for (float DY : { -HalfW, HalfW })
		{
			FGTAMeshHelper::AddCylinder(this, WorldRoot, 7.0f, 250.0f, Location + FVector(DX, DY, 125.0f), FRotator::ZeroRotator, PoleMat);
		}
	}
	FGTAMeshHelper::AddCone(this, WorldRoot, 370.0f, 145.0f, Location + FVector(0.0f, 0.0f, 322.0f), FRotator(0.0f, 45.0f + YawDeg, 0.0f), CanopyMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(280.0f, 95.0f, 76.0f), Location + FVector(0.0f, 0.0f, 38.0f), FRotator(0.0f, YawDeg, 0.0f), TableMat, true);
}

void ASanPatinaWorldBuilder::AddCrystalCluster(const FVector& Location, const FLinearColor& GlowColor, float Scale, bool bAddLight)
{
	UMaterialInstanceDynamic* CrystalMat = FGTAMeshHelper::CreateMaterial(this, GlowColor, 2.6f);

	FGTAMeshHelper::AddCone(this, WorldRoot, 32.0f * Scale, 190.0f * Scale, Location + FVector(0.0f, 0.0f, 95.0f * Scale), FRotator(8.0f, 0.0f, -10.0f), CrystalMat);
	FGTAMeshHelper::AddCone(this, WorldRoot, 26.0f * Scale, 145.0f * Scale, Location + FVector(38.0f * Scale, -26.0f * Scale, 70.0f * Scale), FRotator(-18.0f, 35.0f, 16.0f), CrystalMat);
	FGTAMeshHelper::AddCone(this, WorldRoot, 24.0f * Scale, 130.0f * Scale, Location + FVector(-34.0f * Scale, 30.0f * Scale, 65.0f * Scale), FRotator(14.0f, -40.0f, -20.0f), CrystalMat);

	if (bAddLight)
	{
		if (UPointLightComponent* CrystalLight = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("CrystalLight"))))
		{
			CrystalLight->SetLightColor(GlowColor);
			CrystalLight->SetIntensity(14500.0f * Scale);
			CrystalLight->SetAttenuationRadius(2600.0f * Scale);
			CrystalLight->SetCastShadows(false);
			CrystalLight->SetRelativeLocation(Location + FVector(0.0f, 0.0f, 150.0f * Scale));
			CrystalLight->SetupAttachment(WorldRoot);
			CrystalLight->RegisterComponent();
		}
	}
}

void ASanPatinaWorldBuilder::AddTorchSconce(const FVector& Location, bool bAddLight)
{
	UMaterialInstanceDynamic* WoodMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.32f, 0.20f, 0.12f));
	UMaterialInstanceDynamic* FlameMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(1.0f, 0.68f, 0.18f), 3.5f);

	FGTAMeshHelper::AddCylinder(this, WorldRoot, 10.0f, 210.0f, Location + FVector(0.0f, 0.0f, 105.0f), FRotator::ZeroRotator, WoodMat, true);
	FGTAMeshHelper::AddCone(this, WorldRoot, 22.0f, 56.0f, Location + FVector(0.0f, 0.0f, 236.0f), FRotator::ZeroRotator, FlameMat);

	if (bAddLight)
	{
		if (UPointLightComponent* TorchLight = NewObject<UPointLightComponent>(this, MakeUniqueObjectName(this, UPointLightComponent::StaticClass(), TEXT("CavernTorchLight"))))
		{
			TorchLight->SetLightColor(FLinearColor(1.0f, 0.66f, 0.24f));
			TorchLight->SetIntensity(11000.0f);
			TorchLight->SetAttenuationRadius(2200.0f);
			TorchLight->SetCastShadows(false);
			TorchLight->SetRelativeLocation(Location + FVector(0.0f, 0.0f, 260.0f));
			TorchLight->SetupAttachment(WorldRoot);
			TorchLight->RegisterComponent();
		}
	}
}

void ASanPatinaWorldBuilder::AddCedarLonghouse(const FVector& Location, float YawDeg)
{
	UMaterialInstanceDynamic* CedarMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.46f, 0.28f, 0.16f));
	UMaterialInstanceDynamic* RoofMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.30f, 0.20f, 0.13f));
	UMaterialInstanceDynamic* TealPaintMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.16f, 0.72f, 0.74f), 0.35f);
	UMaterialInstanceDynamic* OchrePaintMat = FGTAMeshHelper::CreateMaterial(this, FLinearColor(0.88f, 0.56f, 0.16f), 0.25f);

	const FRotator Rot(0.0f, YawDeg, 0.0f);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1350.0f, 760.0f, 360.0f), Location + FVector(0.0f, 0.0f, 180.0f), Rot, CedarMat, true);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1420.0f, 520.0f, 24.0f), Location + Rot.RotateVector(FVector(0.0f, -210.0f, 445.0f)), FRotator(0.0f, YawDeg, -24.0f), RoofMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1420.0f, 520.0f, 24.0f), Location + Rot.RotateVector(FVector(0.0f,  210.0f, 445.0f)), FRotator(0.0f, YawDeg,  24.0f), RoofMat);
	// Painted Turquoise & Ochre Geometric Trim Bands
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1370.0f, 780.0f, 34.0f), Location + FVector(0.0f, 0.0f, 310.0f), Rot, TealPaintMat);
	FGTAMeshHelper::AddBox(this, WorldRoot, FVector(1370.0f, 780.0f, 24.0f), Location + FVector(0.0f, 0.0f, 270.0f), Rot, OchrePaintMat);
	// Carved Totem Entry Post
	FGTAMeshHelper::AddCylinder(this, WorldRoot, 26.0f, 460.0f, Location + Rot.RotateVector(FVector(740.0f, 0.0f, 230.0f)), FRotator::ZeroRotator, CedarMat, true);
	FGTAMeshHelper::AddSphere(this, WorldRoot, 34.0f, Location + Rot.RotateVector(FVector(740.0f, 0.0f, 470.0f)), FVector::OneVector, TealPaintMat);
}
