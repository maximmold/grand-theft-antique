#include "Procedural/GTACustomAssetResolver.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Modules/ModuleManager.h"

namespace
{
	IAssetRegistry* GetAssetRegistrySafe()
	{
		if (!FModuleManager::Get().IsModuleLoaded(TEXT("AssetRegistry")))
		{
			FModuleManager::Get().LoadModule(TEXT("AssetRegistry"));
		}
		if (FAssetRegistryModule* Module = FModuleManager::GetModulePtr<FAssetRegistryModule>(TEXT("AssetRegistry")))
		{
			return &Module->Get();
		}
		return nullptr;
	}

	bool ContainsAnyKeyword(const FString& Text, const TArray<FString>& Keywords)
	{
		for (const FString& Key : Keywords)
		{
			if (!Key.IsEmpty() && Text.Contains(Key, ESearchCase::IgnoreCase))
			{
				return true;
			}
		}
		return false;
	}

	UStaticMesh* FindFirstStaticMeshInPath(const FString& PackagePath)
	{
		TArray<UStaticMesh*> Found;
		FGTACustomAssetResolver::FindStaticMeshesInPath(PackagePath, Found);
		return Found.Num() > 0 ? Found[0] : nullptr;
	}
}

void FGTACustomAssetResolver::FindStaticMeshesInPath(const FString& PackagePath, TArray<UStaticMesh*>& OutMeshes)
{
	OutMeshes.Reset();
	IAssetRegistry* Registry = GetAssetRegistrySafe();
	if (!Registry)
	{
		return;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName(*PackagePath));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UStaticMesh::StaticClass()->GetClassPathName());

	TArray<FAssetData> Assets;
	Registry->GetAssets(Filter, Assets);

	// Sort deterministically by asset name so procedural seeds map consistently across runs
	Assets.Sort([](const FAssetData& A, const FAssetData& B)
	{
		return A.AssetName.LexicalLess(B.AssetName);
	});

	for (const FAssetData& Data : Assets)
	{
		if (UStaticMesh* Mesh = Cast<UStaticMesh>(Data.GetAsset()))
		{
			OutMeshes.AddUnique(Mesh);
		}
	}
}

UMaterialInterface* FGTACustomAssetResolver::FindMaterialInPath(const FString& PackagePath, const FString& NameKeyword)
{
	IAssetRegistry* Registry = GetAssetRegistrySafe();
	if (!Registry)
	{
		return nullptr;
	}

	FARFilter Filter;
	Filter.PackagePaths.Add(FName(*PackagePath));
	Filter.bRecursivePaths = true;
	Filter.ClassPaths.Add(UMaterialInterface::StaticClass()->GetClassPathName());
	Filter.bRecursiveClasses = true;

	TArray<FAssetData> Assets;
	Registry->GetAssets(Filter, Assets);

	Assets.Sort([](const FAssetData& A, const FAssetData& B)
	{
		return A.AssetName.LexicalLess(B.AssetName);
	});

	for (const FAssetData& Data : Assets)
	{
		const FString AssetStr = Data.AssetName.ToString();
		if (NameKeyword.IsEmpty() || AssetStr.Contains(NameKeyword, ESearchCase::IgnoreCase))
		{
			if (UMaterialInterface* Mat = Cast<UMaterialInterface>(Data.GetAsset()))
			{
				return Mat;
			}
		}
	}
	return nullptr;
}

UStaticMesh* FGTACustomAssetResolver::FindVehicleMesh(
	const FString& VehicleId,
	bool bIsBug,
	bool bIsBaja,
	bool bIsSamba,
	bool bIsWesty)
{
	// 1. Check exact VehicleId subfolder (e.g. /Game/CustomAssets/Vehicles/vw_bug_67_chrome)
	if (!VehicleId.IsEmpty())
	{
		if (UStaticMesh* Exact = FindFirstStaticMeshInPath(FString::Printf(TEXT("/Game/CustomAssets/Vehicles/%s"), *VehicleId)))
		{
			return Exact;
		}
	}

	// 2. Check specific VW subtype folders first (Baja, Samba, Westy, Pickup)
	if (bIsBaja)
	{
		if (UStaticMesh* BajaMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Baja")))
		{
			return BajaMesh;
		}
	}
	if (bIsSamba)
	{
		if (UStaticMesh* SambaMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Samba")))
		{
			return SambaMesh;
		}
	}
	if (bIsWesty)
	{
		if (UStaticMesh* WestyMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Westy")))
		{
			return WestyMesh;
		}
	}
	if (VehicleId.Contains(TEXT("singlecab"), ESearchCase::IgnoreCase))
	{
		if (UStaticMesh* PickupMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Pickup")))
		{
			return PickupMesh;
		}
	}

	// 3. Check primary Beetle vs Bus drop-in folders (/Game/CustomAssets/Vehicles/Beetle & /Bus)
	if (bIsBug)
	{
		if (UStaticMesh* BugMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Beetle")))
		{
			return BugMesh;
		}
	}
	else
	{
		if (UStaticMesh* BusMesh = FindFirstStaticMeshInPath(TEXT("/Game/CustomAssets/Vehicles/Bus")))
		{
			return BusMesh;
		}
	}

	// 4. Fallback: scan root /Game/CustomAssets/Vehicles for meshes named Beetle/Bug vs Bus/Kombi/Samba/Westy
	TArray<UStaticMesh*> RootMeshes;
	FindStaticMeshesInPath(TEXT("/Game/CustomAssets/Vehicles"), RootMeshes);
	const TArray<FString> BugKeys = { TEXT("beetle"), TEXT("bug"), TEXT("baja") };
	const TArray<FString> BusKeys = { TEXT("bus"), TEXT("kombi"), TEXT("samba"), TEXT("westy"), TEXT("microbus"), TEXT("transporter") };

	for (UStaticMesh* Mesh : RootMeshes)
	{
		if (!Mesh)
		{
			continue;
		}
		const FString Name = Mesh->GetName();
		if (bIsBug && ContainsAnyKeyword(Name, BugKeys))
		{
			return Mesh;
		}
		if (!bIsBug && ContainsAnyKeyword(Name, BusKeys))
		{
			return Mesh;
		}
	}

	return nullptr;
}

FPappyCustomAssets FGTACustomAssetResolver::ResolvePappyAssets()
{
	FPappyCustomAssets Result;
	IAssetRegistry* Registry = GetAssetRegistrySafe();
	if (!Registry)
	{
		return Result;
	}

	// 1. Look for a MetaHuman Actor Blueprint in /Game/CustomAssets/Pappy or /Game/MetaHumans/Pappy (or any BP_Pappy*)
	const TArray<FString> MetaHumanSearchPaths = {
		TEXT("/Game/CustomAssets/Pappy"),
		TEXT("/Game/MetaHumans/Pappy"),
		TEXT("/Game/MetaHumans")
	};
	for (const FString& Path : MetaHumanSearchPaths)
	{
		FARFilter BPFilter;
		BPFilter.PackagePaths.Add(FName(*Path));
		BPFilter.bRecursivePaths = true;
		BPFilter.ClassPaths.Add(UBlueprint::StaticClass()->GetClassPathName());
		BPFilter.ClassPaths.Add(UBlueprintGeneratedClass::StaticClass()->GetClassPathName());

		TArray<FAssetData> BPAssets;
		Registry->GetAssets(BPFilter, BPAssets);
		for (const FAssetData& Data : BPAssets)
		{
			const FString Name = Data.AssetName.ToString();
			const bool bInPappyFolder = Path.Contains(TEXT("Pappy"), ESearchCase::IgnoreCase);
			if (!bInPappyFolder && !Name.Contains(TEXT("Pappy"), ESearchCase::IgnoreCase))
			{
				continue;
			}
			// Skip AnimBlueprints here; we only want Actor Blueprints (e.g. MetaHuman BP_Pappy)
			if (Name.StartsWith(TEXT("ABP_"), ESearchCase::IgnoreCase))
			{
				continue;
			}
			UObject* Loaded = Data.GetAsset();
			UClass* CandidateClass = nullptr;
			if (UBlueprint* BP = Cast<UBlueprint>(Loaded))
			{
				CandidateClass = BP->GeneratedClass;
			}
			else if (UBlueprintGeneratedClass* BPGC = Cast<UBlueprintGeneratedClass>(Loaded))
			{
				CandidateClass = BPGC;
			}
			if (CandidateClass && CandidateClass->IsChildOf(AActor::StaticClass()))
			{
				Result.MetaHumanActorClass = CandidateClass;
				break;
			}
		}
		if (Result.MetaHumanActorClass)
		{
			break;
		}
	}

	// 2. Look for a Meshy + Mixamo (or custom) USkeletalMesh inside /Game/CustomAssets/Pappy
	{
		FARFilter SkelFilter;
		SkelFilter.PackagePaths.Add(FName(TEXT("/Game/CustomAssets/Pappy")));
		SkelFilter.bRecursivePaths = true;
		SkelFilter.ClassPaths.Add(USkeletalMesh::StaticClass()->GetClassPathName());

		TArray<FAssetData> SkelAssets;
		Registry->GetAssets(SkelFilter, SkelAssets);
		if (SkelAssets.Num() > 0)
		{
			Result.SkeletalMesh = Cast<USkeletalMesh>(SkelAssets[0].GetAsset());
		}
	}

	// 3. Look for an optional Animation Blueprint (UAnimBlueprint / UAnimBlueprintGeneratedClass) inside /Game/CustomAssets/Pappy
	{
		FARFilter AnimBPFilter;
		AnimBPFilter.PackagePaths.Add(FName(TEXT("/Game/CustomAssets/Pappy")));
		AnimBPFilter.bRecursivePaths = true;
		AnimBPFilter.ClassPaths.Add(UAnimBlueprint::StaticClass()->GetClassPathName());
		AnimBPFilter.ClassPaths.Add(UAnimBlueprintGeneratedClass::StaticClass()->GetClassPathName());

		TArray<FAssetData> AnimBPAssets;
		Registry->GetAssets(AnimBPFilter, AnimBPAssets);
		for (const FAssetData& Data : AnimBPAssets)
		{
			UObject* Loaded = Data.GetAsset();
			UClass* AnimClass = nullptr;
			if (UAnimBlueprint* AnimBP = Cast<UAnimBlueprint>(Loaded))
			{
				AnimClass = AnimBP->GeneratedClass;
			}
			else if (UAnimBlueprintGeneratedClass* AnimBPGC = Cast<UAnimBlueprintGeneratedClass>(Loaded))
			{
				AnimClass = AnimBPGC;
			}
			if (AnimClass && AnimClass->IsChildOf(UAnimInstance::StaticClass()))
			{
				Result.AnimBlueprintClass = AnimClass;
				break;
			}
		}
	}

	// 4. Look for Mixamo / custom UAnimSequence loops (Idle, Walk, Run, Crouch) inside /Game/CustomAssets/Pappy
	{
		FARFilter SeqFilter;
		SeqFilter.PackagePaths.Add(FName(TEXT("/Game/CustomAssets/Pappy")));
		SeqFilter.bRecursivePaths = true;
		SeqFilter.ClassPaths.Add(UAnimSequence::StaticClass()->GetClassPathName());

		TArray<FAssetData> SeqAssets;
		Registry->GetAssets(SeqFilter, SeqAssets);
		for (const FAssetData& Data : SeqAssets)
		{
			const FString Name = Data.AssetName.ToString();
			UAnimSequence* Seq = Cast<UAnimSequence>(Data.GetAsset());
			if (!Seq)
			{
				continue;
			}
			if (!Result.IdleAnim && ContainsAnyKeyword(Name, { TEXT("idle"), TEXT("breath"), TEXT("stand") }))
			{
				Result.IdleAnim = Seq;
			}
			else if (!Result.WalkAnim && ContainsAnyKeyword(Name, { TEXT("walk"), TEXT("stroll") }))
			{
				Result.WalkAnim = Seq;
			}
			else if (!Result.RunAnim && ContainsAnyKeyword(Name, { TEXT("run"), TEXT("jog"), TEXT("sprint") }))
			{
				Result.RunAnim = Seq;
			}
			else if (!Result.CrouchAnim && ContainsAnyKeyword(Name, { TEXT("crouch"), TEXT("sneak") }))
			{
				Result.CrouchAnim = Seq;
			}
		}
	}

	return Result;
}
