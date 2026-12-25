#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SanPatinaWorldBuilder.generated.h"

class ADirectionalLight;
class AExponentialHeightFog;
class APostProcessVolume;
class ASkyAtmosphere;
class ASkyLight;
class AVolumetricCloud;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class USceneComponent;
class UStaticMesh;

/**
 * Procedural 5-District San Patina County Open World Builder with full UE5 Lumen,
 * SkyAtmosphere, VolumetricCloud, ExponentialHeightFog, PostProcess, and dynamic 24-hour Day/Night cycle.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API ASanPatinaWorldBuilder : public AActor
{
	GENERATED_BODY()

public:
	ASanPatinaWorldBuilder();

	UFUNCTION(BlueprintCallable, Category = "GTA|World")
	void ApplyZoneAtmosphere(const FString& ZoneName);

	UFUNCTION(BlueprintCallable, Category = "GTA|World")
	void UpdateDayNightCycle(float TimeOfDayHours, float NightAlpha, const FString& ZoneName);

	UFUNCTION(BlueprintCallable, Category = "GTA|World")
	FString ResolveDistrictName(const FVector& WorldLoc, const FString& ZoneName) const;

protected:
	virtual void BeginPlay() override;

private:
	void LoadCustomMegascansAssets();
	void BuildLumenAtmosphere();
	void BuildBaseLandscapeAndRoads();
	void BuildDistrict1_Homestead();
	void BuildDistrict2_OldTownMaplewood();
	void BuildDistrict3_GildedHills();
	void BuildDistrict4_BaysideBoardwalk();
	void BuildDistrict5_CavernAndSanctuary();
	void BuildLushMeadowGrassAndGroves();
	void SpawnVintageVWFleet();

	// Procedural foliage & architectural decoration helpers (auto-swap to Quixel Megascans when imported!)
	void AddDeciduousTree(const FVector& Location, float Scale, const FLinearColor& CanopyColor, int32 Seed);
	void AddPineTree(const FVector& Location, float Scale);
	void AddPalmTree(const FVector& Location, float HeightCm, float LeanYawDeg);
	void AddShrubCluster(const FVector& Location, float Scale, const FLinearColor& FoliageColor, int32 Seed);
	void AddNaturalRock(float RadiusCm, const FVector& ScaleVec, int32 Seed, const FVector& Location, UMaterialInterface* FallbackMat, bool bCollision = false);
	void AddStreetLamp(const FVector& Location, float YawDeg, bool bWithPointLight = false);
	void AddEstateDisplayTable(const FVector& Location, const FString& AntiqueId, const FString& DisplayName, int32 BaseValue, int32 HeatStars, const FString& PappyNote, const FString& Shoutout);
	void AddSwapMeetTent(const FVector& Location, float YawDeg, const FLinearColor& CanopyColor, UMaterialInterface* PoleMat);
	void AddCrystalCluster(const FVector& Location, const FLinearColor& GlowColor, float Scale, bool bAddLight);
	void AddTorchSconce(const FVector& Location, bool bAddLight);
	void AddCedarLonghouse(const FVector& Location, float YawDeg);

	UPROPERTY()
	TObjectPtr<USceneComponent> WorldRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> NightSkyRoot;

	UPROPERTY()
	TObjectPtr<ADirectionalLight> SunLight;

	UPROPERTY()
	TObjectPtr<ADirectionalLight> MoonLight;

	UPROPERTY()
	TObjectPtr<ASkyLight> SkyLight;

	UPROPERTY()
	TObjectPtr<ASkyAtmosphere> SkyAtmosphere;

	UPROPERTY()
	TObjectPtr<AVolumetricCloud> VolumetricCloud;

	UPROPERTY()
	TObjectPtr<AExponentialHeightFog> HeightFog;

	UPROPERTY()
	TObjectPtr<APostProcessVolume> PostProcessVolume;

	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> NightPointLights;

	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> NightLampMaterials;

	// Auto-discovered Quixel Megascans (Fab) asset pools from Content/CustomAssets/Megascans/
	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansOakMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansPineMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansPalmMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansShrubMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansGrassMeshes;

	UPROPERTY()
	TArray<TObjectPtr<UStaticMesh>> MegascansRockMeshes;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MegascansGroundMat;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MegascansRoadMat;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> MegascansGravelMat;

	// Hard CDO references ensure UE5's Cooker always bundles Engine BasicShapes into standalone Shipping .exe builds
	UPROPERTY()
	TObjectPtr<UStaticMesh> CookedCubeMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CookedSphereMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CookedCylinderMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> CookedConeMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> CookedBasicShapeMaterial;

	bool bNightSkyVisible = false;
	float LastAppliedNightAlpha = -1.0f;
	float LastSunUpdateHour = -999.0f;
	float LastSkyRecaptureHour = -999.0f;
};
