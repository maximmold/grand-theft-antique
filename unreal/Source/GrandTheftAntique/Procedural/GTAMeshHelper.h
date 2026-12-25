#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"

class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMesh;

struct FSculptRing
{
	FVector Center = FVector::ZeroVector;
	float RadiusX = 5.0f;
	float RadiusY = 5.0f;
	float TiltPitchDeg = 0.0f;
	float TiltRollDeg = 0.0f;
	float WrinkleAmp = 0.0f;
	float WrinkleFreq = 4.0f;
	float WrinklePhase = 0.0f;
};

/**
 * Procedural 3D sculpting & Lumen-HDR material helper for UE5 Grand Theft Antique.
 * Uses smooth lofted car silhouettes, lathed characters/antiques, torus tires,
 * displaced organic cliffs/boulders, sculpted anatomical character meshes,
 * and undulating terrain heightfields.
 */
class GRANDTHEFTANTIQUE_API FGTAMeshHelper
{
public:
	static UMaterialInstanceDynamic* CreateMaterial(UObject* Outer, const FLinearColor& Color, float EmissiveBoost = 0.0f);

	static UStaticMesh* GetCubeMesh();
	static UStaticMesh* GetSphereMesh();
	static UStaticMesh* GetCylinderMesh();
	static UStaticMesh* GetConeMesh();

	static UStaticMeshComponent* AddShape(
		AActor* Owner,
		USceneComponent* Parent,
		UStaticMesh* Mesh,
		const FVector& RelLocation,
		const FRotator& RelRotation,
		const FVector& RelScale,
		UMaterialInterface* Material,
		bool bCollision = false,
		const FName& Name = NAME_None);

	static UStaticMeshComponent* AddBox(
		AActor* Owner, USceneComponent* Parent,
		const FVector& SizeCm, const FVector& RelLocation, const FRotator& RelRotation,
		UMaterialInterface* Material, bool bCollision = false, const FName& Name = NAME_None);

	static UStaticMeshComponent* AddSphere(
		AActor* Owner, USceneComponent* Parent,
		float RadiusCm, const FVector& RelLocation, const FVector& ScaleMult,
		UMaterialInterface* Material, bool bCollision = false, const FName& Name = NAME_None);

	static UStaticMeshComponent* AddCylinder(
		AActor* Owner, USceneComponent* Parent,
		float RadiusCm, float HeightCm, const FVector& RelLocation, const FRotator& RelRotation,
		UMaterialInterface* Material, bool bCollision = false, const FName& Name = NAME_None);

	static UStaticMeshComponent* AddCone(
		AActor* Owner, USceneComponent* Parent,
		float RadiusCm, float HeightCm, const FVector& RelLocation, const FRotator& RelRotation,
		UMaterialInterface* Material, bool bCollision = false, const FName& Name = NAME_None);

	/** Lofts a curved 2D side profile (X=Forward cm, Y=Up cm) along left-to-right width Y with rounded chamfered shoulders. */
	static UProceduralMeshComponent* AddLoftedProfile(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FVector2D>& ProfileXZ,
		float HalfWidthYCm, float BevelCm,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		bool bCollision = false,
		const FName& Name = NAME_None);

	/** Revolves a 2D (Radius, Z) profile around +Z for smooth sculpted heads, torsos, lamps, lanterns, and trunks. */
	static UProceduralMeshComponent* AddLathe(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FVector2D>& ProfileRZ,
		int32 Segments,
		const FVector& RelLocation,
		const FVector& ScaleVec,
		UMaterialInterface* Material,
		bool bCollision = false,
		const FName& Name = NAME_None);

	/** Smooth 3D Torus around local Z axis (rotate Pitch/Roll 90 deg for tires or headlights). */
	static UProceduralMeshComponent* AddTorus(
		AActor* Owner, USceneComponent* Parent,
		float MajorRadiusCm, float MinorRadiusCm,
		int32 MajorSegs, int32 MinorSegs,
		const FVector& RelLocation, const FRotator& RelRotation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Organic displaced mountain boulder / cliff rock with collision option. */
	static UProceduralMeshComponent* AddBoulder(
		AActor* Owner, USceneComponent* Parent,
		float RadiusCm, const FVector& ScaleVec, int32 Seed,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		bool bCollision = false,
		const FName& Name = NAME_None);

	/** High-resolution curved multi-ring anatomical limb, draped garment, hair lock, or Santa hat cloth mesh. */
	static UProceduralMeshComponent* AddSculptedTube(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FSculptRing>& Rings,
		int32 Segments,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		bool bCapEnds = true,
		const FName& Name = NAME_None);

	/** High-resolution (~2,000 tri) anatomically sculpted mid-70s male head facing +X (eye sockets, brow ridge, nose, cheekbones, smile, jaw). */
	static UProceduralMeshComponent* AddSculptedHeadMesh(
		AActor* Owner, USceneComponent* Parent,
		const FVector& RelLocation,
		float ScaleMult,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Longitudinal cross-section station for true 3D variable-width sculpted vehicle hulls (tapered VW Beetle hoods, domed roofs, bowed Bus noses). */
	struct FCarHullStation
	{
		float X = 0.0f;
		float BottomZ = 24.0f;
		float TopZ = 84.0f;
		float BottomHalfY = 58.0f;
		float MidHalfY = 66.0f;
		float TopHalfY = 48.0f;
		float CrownLiftZ = 6.0f;
		float BowX = 0.0f;
	};

	/** Lofts a variable-width 3D sculpted vehicle body shell across longitudinal stations with curved crown, horizontal bow, and smooth normals. */
	static UProceduralMeshComponent* AddVariableWidthHull(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FCarHullStation>& Stations,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		bool bCapEnds = true,
		const FName& Name = NAME_None);

	/** Sculpted domed VW wheel-arch fender with a true open circular wheel-well cutout curving over the tire. */
	static UProceduralMeshComponent* AddWheelArchFender(
		AActor* Owner, USceneComponent* Parent,
		float WheelCenterX, float WheelCenterZ,
		float ArchRadiusCm,
		float OuterFrontCm, float OuterTopCm, float OuterRearCm,
		float InnerYCm, float OuterYCm,
		float SideSign,
		int32 ArchSegs,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Batches multiple ruffled, multi-lobed leaf clusters into a single high-performance ProceduralMeshComponent for lush deciduous trees & shrubs. */
	static UProceduralMeshComponent* AddBatchedFoliageCanopy(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FVector>& ClusterCenters,
		const TArray<float>& ClusterRadii,
		int32 Seed,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Scalloped, star-fluted evergreen pine bough tier with drooping jagged needle tips (replaces smooth cones). */
	static UProceduralMeshComponent* AddPineBoughTier(
		AActor* Owner, USceneComponent* Parent,
		float BottomRadiusCm, float TopRadiusCm, float HeightCm,
		int32 BoughCount, float DroopCm, int32 Seed,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Arched, drooping feathered palm frond with curved central spine and V-folded tapered leaflets. */
	static UProceduralMeshComponent* AddPalmFrond(
		AActor* Owner, USceneComponent* Parent,
		float LengthCm, float MaxWidthCm, float ArchHeightCm, float TipDroopCm,
		int32 LeafletPairs,
		const FVector& RelLocation, const FRotator& RelRotation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Batches hundreds of curved, tapered 3D meadow grass blades into a single fast ProceduralMeshComponent (no collision). */
	static UProceduralMeshComponent* AddGrassPatchMesh(
		AActor* Owner, USceneComponent* Parent,
		float HalfExtentX, float HalfExtentY,
		int32 TuftCount, int32 BladesPerTuft,
		float MinHeightCm, float MaxHeightCm,
		int32 Seed,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Batches clusters of tiny 3D wildflower blooms across a meadow patch in a single ProceduralMeshComponent. */
	static UProceduralMeshComponent* AddWildflowerPatchMesh(
		AActor* Owner, USceneComponent* Parent,
		float HalfExtentX, float HalfExtentY,
		int32 FlowerCount, float StemHeightCm, float BloomRadiusCm,
		int32 Seed,
		const FVector& RelLocation,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Builds a rolling hillside / valley terrain heightfield patch with smooth normals and physics collision. */
	static UProceduralMeshComponent* AddRollingHillRing(
		AActor* Owner, USceneComponent* Parent,
		float InnerClearX, float InnerClearY,
		float ExtentX, float ExtentY,
		int32 GridX, int32 GridY,
		float MaxHillHeightCm,
		const FVector& RelLocation,
		UMaterialInterface* Material);

	/** Batches sky star octahedrons into a single shadow-free ProceduralMeshComponent draw call. */
	static UProceduralMeshComponent* AddStarfieldMesh(
		AActor* Owner, USceneComponent* Parent,
		const TArray<FVector>& StarPositions,
		const TArray<float>& StarRadii,
		UMaterialInterface* Material,
		const FName& Name = NAME_None);

	/** Places any external Fab/Quixel Megascans UStaticMesh auto-scaled to TargetHeightCm and grounded flush at GroundLocation.Z. */
	static UStaticMeshComponent* AddAutoFittedStaticMesh(
		AActor* Owner, USceneComponent* Parent,
		UStaticMesh* Mesh,
		float TargetHeightCm,
		const FVector& GroundLocation,
		const FRotator& Rotation,
		bool bCollision = false,
		bool bCastShadow = true,
		const FName& Name = NAME_None);

	/** GPU-instances an external Quixel Megascans grass/wildflower UStaticMesh across a meadow zone in a single fast draw call. */
	static class UInstancedStaticMeshComponent* AddInstancedFoliagePatch(
		AActor* Owner, USceneComponent* Parent,
		UStaticMesh* Mesh,
		float TargetHeightCm,
		float HalfExtentX, float HalfExtentY,
		int32 InstanceCount,
		int32 Seed,
		const FVector& CenterLocation,
		const FName& Name = NAME_None);

	/** Builds a complete stylized antique prop on Parent (used for world pickups, carrying, and VW roof racks). */
	static void BuildAntiqueVisual(AActor* Owner, USceneComponent* Parent, const FString& AntiqueId, float UniformScale = 1.0f);
};
