#pragma once

#include "CoreMinimal.h"

class AActor;
class UAnimInstance;
class UAnimSequence;
class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;

/** Resolved custom visual assets for Pappy (supports both UE5 MetaHuman Blueprints and Meshy+Mixamo SkeletalMeshes). */
struct FPappyCustomAssets
{
	UClass* MetaHumanActorClass = nullptr;
	USkeletalMesh* SkeletalMesh = nullptr;
	UClass* AnimBlueprintClass = nullptr;
	UAnimSequence* IdleAnim = nullptr;
	UAnimSequence* WalkAnim = nullptr;
	UAnimSequence* RunAnim = nullptr;
	UAnimSequence* CrouchAnim = nullptr;
};

/**
 * Zero-wiring custom 3D asset auto-discovery helper for UE 5.9 Grand Theft Antique.
 * Scans Content/CustomAssets/ (and Content/MetaHumans/) via UE5 AssetRegistry so dropping in:
 *   1. Quixel Megascans (Fab) oaks, pines, palms, shrubs, grass, rocks & PBR materials
 *   2. Hyper3D Rodin / Meshy / Fab .fbx vintage VW Beetle & VW Bus static meshes
 *   3. MetaHuman Creator Blueprints OR Meshy + Mixamo rigged Pappy + animations
 * automatically upgrades the game at BeginPlay with zero manual Blueprint wiring!
 */
class GRANDTHEFTANTIQUE_API FGTACustomAssetResolver
{
public:
	/** Finds all UStaticMesh assets under a /Game/... package path (recursive). */
	static void FindStaticMeshesInPath(const FString& PackagePath, TArray<UStaticMesh*>& OutMeshes);

	/** Finds the first UMaterialInterface under a /Game/... path, optionally matching a case-insensitive name substring. */
	static UMaterialInterface* FindMaterialInPath(const FString& PackagePath, const FString& NameKeyword = TEXT(""));

	/** Resolves the best custom StaticMesh for a given VW vehicle from /Game/CustomAssets/Vehicles/. */
	static UStaticMesh* FindVehicleMesh(
		const FString& VehicleId,
		bool bIsBug,
		bool bIsBaja,
		bool bIsSamba,
		bool bIsWesty);

	/** Resolves MetaHuman BP or Meshy+Mixamo SkeletalMesh + AnimBP / Idle-Walk-Run sequences from /Game/CustomAssets/Pappy/ and /Game/MetaHumans/. */
	static FPappyCustomAssets ResolvePappyAssets();
};
