#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PappyCharacter.generated.h"

class UAnimInstance;
class UAnimSequence;
class USpringArmComponent;
class UCameraComponent;
class USceneComponent;
class UPointLightComponent;
class USkeletalMesh;
class AVintageVWVehicle;
class AGTAGameState;
class AGTAHud;

UCLASS()
class GRANDTHEFTANTIQUE_API APappyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APappyCharacter();

	/** Optional MetaHuman Actor Blueprint (auto-discovered from Content/CustomAssets/Pappy/ or Content/MetaHumans/Pappy/). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TSubclassOf<AActor> CustomMetaHumanActorClass;

	/** Optional custom SkeletalMesh asset (e.g., from Meshy + Mixamo). Auto-discovered from Content/CustomAssets/Pappy/ if unset! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TObjectPtr<USkeletalMesh> CustomPappyMesh;

	/** Optional Animation Blueprint for CustomPappyMesh (auto-discovered from Content/CustomAssets/Pappy/ if unset). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TSubclassOf<UAnimInstance> CustomAnimBlueprintClass;

	/** Optional Mixamo/custom Idle, Walk, Run, and Crouch AnimSequences (auto-played without needing an AnimBlueprint!). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TObjectPtr<UAnimSequence> CustomIdleAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TObjectPtr<UAnimSequence> CustomWalkAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TObjectPtr<UAnimSequence> CustomRunAnim;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pappy|Custom 3D Assets")
	TObjectPtr<UAnimSequence> CustomCrouchAnim;

	UPROPERTY(BlueprintReadOnly, Category = "Pappy|Cooldowns")
	float DonutCooldown = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Pappy|Cooldowns")
	float FilibusterCooldown = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Pappy|State")
	bool bIsSneaking = false;

	UPROPERTY(BlueprintReadOnly, Category = "Pappy|Vehicle")
	TObjectPtr<AVintageVWVehicle> ActiveVehicle;

	void SetCavernLanternEnabled(bool bEnabled);
	void TriggerInteractGesture();
	void EnterVehicle(AVintageVWVehicle* Vehicle);
	void ReturnToOnFoot(const FVector& SpawnLoc);
	FString GetNearbyInteractPrompt() const;
	FString GetCameraModeName() const;
	void CycleCameraMode();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	// Camera
	UPROPERTY(VisibleAnywhere, Category = "Pappy|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// Articulated Procedural Rig Hierarchy
	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> ProceduralRigRoot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> HipsPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> SpinePivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> HeadPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftUpperEyelidPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightUpperEyelidPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> SantaHatPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> PomPomPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> CarryAnchor;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftShoulderPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftElbowPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftHandPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightShoulderPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightElbowPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightHandPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> CaveLanternProp;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<UPointLightComponent> CaveLanternLight;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftHipPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftKneePivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> LeftFootPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightHipPivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightKneePivot;

	UPROPERTY(VisibleAnywhere, Category = "Pappy|Rig")
	TObjectPtr<USceneComponent> RightFootPivot;

	// Camera state
	int32 CameraModeIndex = 0;
	float CameraZoomOffset = 0.0f;

	// Movement & animation state
	bool bIsSprinting = false;
	bool bCavernLanternEnabled = false;
	float WalkCyclePhase = 0.0f;
	float IdleTime = 0.0f;
	float SneakBlend = 0.0f;
	float InteractGestureTimer = 0.0f;
	float DadStoryAnimTimer = 0.0f;

	// Natural eye blink & curious head look-at state
	float NextBlinkCountdown = 3.2f;
	float BlinkProgress = -1.0f;
	float CurrentHeadLookYaw = 0.0f;
	float CurrentHeadLookPitch = 0.0f;
	float LookAtScanTimer = 0.0f;
	FVector CachedLookTarget = FVector::ZeroVector;
	bool bHasLookTarget = false;

	// Santa hat & pom-pom inertia state
	FVector PrevVelocity = FVector::ZeroVector;
	float HatSwayPitch = 0.0f;
	float HatSwayPitchVel = 0.0f;
	float HatSwayRoll = 0.0f;
	float HatSwayRollVel = 0.0f;

	// Carried antique sync cache
	int32 CachedUnbankedCount = -1;
	FString CachedTopAntiqueId;

	// Spawned MetaHuman visual child actor & zero-AnimBP Mixamo animation state
	UPROPERTY()
	TObjectPtr<AActor> SpawnedMetaHumanActor;

	UPROPERTY()
	TObjectPtr<UAnimSequence> LastPlayedCustomAnim;

	// Input handlers
	void MoveForward(float Value);
	void MoveRight(float Value);
	void TurnCamera(float Value);
	void LookUpCamera(float Value);
	void ZoomCamera(float Value);
	void StartSprint();
	void StopSprint();
	void ToggleSneak();
	void HandleInteract();
	void HandleDeployDonuts();
	void HandleDadStory();
	void HandleChillTea();
	void HandleToggleMenu();
	void HandleCycleCamera();
	void HandleRadioNext();
	void HandleSkipTime();
	void HandleAcceptTitle();

	// Rig construction & runtime helpers
	void BuildProceduralPappyRig();
	void UpdateProceduralAnimations(float DeltaSeconds);
	void UpdateCustomPappyAnimation();
	void UpdateCameraSettings(float DeltaSeconds, bool bSnapPitch = false);
	void SyncCarriedAntiqueVisual();
	void PollMenuShortcutKeys();

	AGTAGameState* GetGTAGameState() const;
	AGTAHud* GetGTAHud() const;
};
