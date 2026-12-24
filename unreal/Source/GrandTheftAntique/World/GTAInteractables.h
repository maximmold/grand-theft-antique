#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GTAInteractables.generated.h"

class AGTAGameState;
class APappyCharacter;
class AVintageVWVehicle;
class USceneComponent;
class UTextRenderComponent;
class UPointLightComponent;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UBoxComponent;

UENUM()
enum class EGTACropStage : uint8
{
	Empty,
	Seeded,
	Sprouting,
	Ready
};

/**
 * Base class for all world-interactable objects Pappy can inspect or activate with [E].
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AGTAInteractableBase : public AActor
{
	GENERATED_BODY()

public:
	AGTAInteractableBase();

	UPROPERTY(EditAnywhere, Category = "Interact")
	float InteractRadiusCm = 420.0f;

	virtual FString GetInteractPrompt(AGTAGameState* GS) const { return TEXT(""); }
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) {}

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> FloatingLabel;

protected:
	virtual void Tick(float DeltaSeconds) override;

	void ConfigureFloatingLabel(const FVector& RelLocation, const FString& Text, const FColor& Color, float WorldSize = 26.0f);
	void UpdateFloatingLabelBillboard();

	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;
};

/**
 * World-placed collectible antique at Estate Sales or Whispering Cavern.
 * Rotates and bobs above a glowing golden collector's beacon ring.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AAntiquePickup : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	AAntiquePickup();

	void InitAntique(
		const FString& InId,
		const FString& InName,
		int32 InValue,
		int32 InHeatStars,
		const FString& InReason,
		const FString& InNote);

	UPROPERTY(BlueprintReadOnly, Category = "Antique")
	bool bCollected = false;

	void RespawnAntique();

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void RebuildVisuals();

	UPROPERTY()
	TObjectPtr<USceneComponent> VisualRoot;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> BeaconRing;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> BeaconLight;

	FString AntiqueId = TEXT("atomic_starburst_clock_1958");
	FString DisplayName = TEXT("1958 Atomic Starburst Clock");
	int32 RestoredValue = 500;
	int32 PoliteHeatStars = 1;
	FString ViolationReason = TEXT("Snagged an estate sale treasure before opening bell!");
	FString PappyNote = TEXT("Look at that authentic mid-century brass patina!");

	float AnimTime = 0.0f;
	bool bVisualsBuilt = false;
};

/**
 * Interactive raised timber garden bed at Pappy's Homestead for heirloom produce
 * and state-licensed medicinal cannabis with full EMPTY -> SEEDED -> SPROUTING -> READY lifecycle.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API ACropPlot : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	ACropPlot();

	void InitPlot(const FString& InCropName, bool bInMedicinal, bool bStartReady, int32 InPoints, int32 InCashVal);
	void WaterPlot();
	void MatureOnNewDay();

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildRaisedBed();
	void RebuildPlantVisuals(bool bAnimatePop);
	void ClearPlantVisuals();
	void SpawnPlantRow(float HeightScale, bool bShowFruit);
	int32 GetSeedCost() const;

	UPROPERTY()
	TObjectPtr<USceneComponent> PlantsRoot;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> SoilMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SoilMat;

	UPROPERTY()
	TArray<TObjectPtr<USceneComponent>> PlantComponents;

	FString CropName = TEXT("Heirloom Tomatoes");
	bool bIsMedicinal = false;
	bool bStartReadyFlag = false;
	int32 RewardPoints = 25;
	int32 CashValue = 60;

	EGTACropStage Stage = EGTACropStage::Seeded;
	bool bWatered = false;
	float GrowthTimer = 0.0f;
	float GrowDuration = 24.0f;
	float AnimTime = 0.0f;
	float PopProgress = 1.0f;
	bool bBedBuilt = false;
};

/**
 * Interactive daily homestead chore station (or Farmhouse Porch rest spot to advance day).
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AChoreStation : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	AChoreStation();

	void InitChore(const FString& InId, const FString& InTitle, int32 InPoints, int32 InCash, bool bInWatersAll, bool bInRestSpot);

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildMarker();
	void RefreshVisualState(AGTAGameState* GS);

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> MarkerRing;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> MarkerMat;

	FString ChoreId = TEXT("chop_firewood");
	FString ChoreTitle = TEXT("Chop & Stack Firewood");
	int32 RewardPoints = 25;
	int32 RewardCash = 20;
	bool bWatersAllCrops = false;
	bool bIsRestSpot = false;

	float AnimTime = 0.0f;
	bool bMarkerBuilt = false;
	bool bCachedDoneToday = false;
};

/**
 * Pappy's long tandem-axle packed utility trailer parked by the barn,
 * overflowing with crates, tarp, torus tires, and peeking antiques for daily rummaging.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AJunkTrailer : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	AJunkTrailer();

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildTrailerVisuals();
	void RefreshLabelState(AGTAGameState* GS);

	int32 FindIndex = 0;
	bool bVisualsBuilt = false;
	bool bCachedRummagedToday = false;
};

/**
 * Ancient carved stone monolith inside Whispering Hollow Cavern featuring glowing HDR 3D reliefs
 * (three_peaks, water_serpent, starburst_bear, great_owl).
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AHieroglyphPanel : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	AHieroglyphPanel();

	void InitGlyph(const FString& InClueId, const FString& InSymbolType);

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void RebuildStoneAndGlyphs();
	bool IsClueDecoded(AGTAGameState* GS) const;
	FString GetClueTitle(AGTAGameState* GS) const;
	void RefreshVisualState(AGTAGameState* GS);

	UPROPERTY()
	TObjectPtr<USceneComponent> GlyphRoot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> GlowLight;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> GlyphMat;

	FString ClueId = TEXT("glyph_1_three_peaks");
	FString SymbolType = TEXT("three_peaks");
	float AnimTime = 0.0f;
	bool bStoneBuilt = false;
	bool bCachedDecoded = false;
};

/**
 * Sculpted megalithic boulder archway connecting Pappy's Homestead, Whispering Hollow Cavern,
 * and the hidden Sanctuary of the Whispering Valley.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API ACavePortal : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	ACavePortal();

	void InitPortal(const FString& InTitle, const FString& InVerb, const FVector& InDest, const FString& InZone, bool bInRequiresAllClues);

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildArchway();
	bool IsLocked(AGTAGameState* GS) const;
	void RefreshVisualState(AGTAGameState* GS);

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> VeilMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> VeilMat;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> PortalLight;

	FString PortalTitle = TEXT("WHISPERING HOLLOW CAVERN");
	FString PromptVerb = TEXT("Enter Cavern");
	FVector DestinationPos = FVector::ZeroVector;
	FString TargetZone = TEXT("CAVERN");
	bool bRequiresAllClues = false;

	float AnimTime = 0.0f;
	bool bArchBuilt = false;
	bool bCachedLocked = false;
	int32 CachedDecodedCount = -1;
};

/**
 * Sculpted Elder Tala of the Keepers of the Whispering Valley with animated breathing,
 * greeting wave, carved cedar turquoise-crystal staff, and gentle head tracking toward Pappy.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API ASanctuaryElder : public AGTAInteractableBase
{
	GENERATED_BODY()

public:
	ASanctuaryElder();

	virtual FString GetInteractPrompt(AGTAGameState* GS) const override;
	virtual void Interact(APappyCharacter* Pappy, AGTAGameState* GS) override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void BuildElderVisuals();
	void RefreshLabelState(AGTAGameState* GS);

	UPROPERTY()
	TObjectPtr<USceneComponent> BodyRoot;

	UPROPERTY()
	TObjectPtr<USceneComponent> HeadPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> LeftArmPivot;

	UPROPERTY()
	TObjectPtr<USceneComponent> RightArmPivot;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> StaffCrystalLight;

	float AnimTime = 0.0f;
	float GreetTimer = 0.0f;
	bool bVisualsBuilt = false;
	bool bCachedBlessingClaimed = false;
};

/**
 * Non-violent estate sale gadget: pink bakery box filled with glazed torus donuts
 * that irresistibly lures nearby HOA patrol carts before vanishing after 10.5s.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API ADonutBoxActor : public AActor
{
	GENERATED_BODY()

public:
	ADonutBoxActor();

	UPROPERTY(EditAnywhere, Category = "Donut")
	float LifetimeSeconds = 10.5f;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	float ElapsedTime = 0.0f;
	bool bVisualsBuilt = false;
};

/**
 * Glowing golden torus dropoff zone outside Pappy's Antiques Shop that automatically
 * banks GS->UnbankedLoot whenever the active player pawn enters within 520cm.
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AShopDropoffZone : public AActor
{
	GENERATED_BODY()

public:
	AShopDropoffZone();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> DropoffRing;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> RingLight;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> ZoneLabel;

	float AnimTime = 0.0f;
	bool bVisualsBuilt = false;
};

/**
 * Pay 'N' Patina vintage respray bay trigger: when Pappy drives a vintage VW within 460cm,
 * applies a fresh two-tone respray and clears all Polite Heat (6s cooldown).
 */
UCLASS()
class GRANDTHEFTANTIQUE_API APayNPatinaTrigger : public AActor
{
	GENERATED_BODY()

public:
	APayNPatinaTrigger();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> TriggerRing;

	UPROPERTY()
	TObjectPtr<UTextRenderComponent> GarageLabel;

	float CooldownTimer = 0.0f;
	float AnimTime = 0.0f;
	bool bVisualsBuilt = false;
};

/**
 * Invisible HOA landscaped lawn bounds: driving a vintage VW across the begonias inside
 * these bounds incurs a Polite Heat etiquette violation (12s cooldown).
 */
UCLASS()
class GRANDTHEFTANTIQUE_API AHOALawnViolationZone : public AActor
{
	GENERATED_BODY()

public:
	AHOALawnViolationZone();

	void InitZone(const FVector& BoxExtentCm);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UBoxComponent> BoundsBox;

	FVector ZoneExtentCm = FVector(600.0f, 600.0f, 300.0f);
	float CooldownTimer = 0.0f;
};
