#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "VintageVWVehicle.generated.h"

class UBoxComponent;
class USceneComponent;
class USpringArmComponent;
class UCameraComponent;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class APappyCharacter;
class AGTAGameState;
class AGTAHud;

UCLASS()
class GRANDTHEFTANTIQUE_API AVintageVWVehicle : public APawn
{
	GENERATED_BODY()

public:
	AVintageVWVehicle();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	FString VehicleId = TEXT("vw_bus_1965");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	FString DisplayName = TEXT("1965 VW Type 2 Microbus");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	bool bIsBug = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	bool bIsBaja = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	bool bIsSamba = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	bool bIsWesty = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	FLinearColor BodyColor = FLinearColor(0.16f, 0.45f, 0.52f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Config")
	FLinearColor TopColor = FLinearColor(0.95f, 0.93f, 0.85f);

	/** Optional custom StaticMesh asset (e.g., from Hyper3D Rodin/Meshy/Fab). Auto-discovered from Content/CustomAssets/Vehicles/ if unset! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Custom 3D Assets")
	TObjectPtr<UStaticMesh> CustomVehicleMesh;

	/** Extra Yaw offset (e.g. 180.0 if an imported .fbx/.glb faces backward). Sideways 90-degree exports are auto-corrected! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Custom 3D Assets")
	float CustomMeshYawOffsetDeg = 0.0f;

	/** Hide procedural torus wheels when CustomVehicleMesh is active (recommended for complete Rodin/Meshy/Fab car models). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Custom 3D Assets")
	bool bHideProceduralWheelsWhenCustomMesh = true;

	/** Keep procedural seated driver visible inside a custom imported mesh (disable if imported windows are opaque). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "VW|Custom 3D Assets")
	bool bShowSeatedPappyWithCustomMesh = false;

	UPROPERTY(BlueprintReadOnly, Category = "VW|State")
	bool bIsPlayerDriving = false;

	UPROPERTY(BlueprintReadOnly, Category = "VW|State")
	float CurrentSpeedCm = 0.0f;

	void InitVehicle(
		const FString& InId,
		const FString& InName,
		bool bInBug,
		bool bInBaja,
		bool bInSamba,
		bool bInWesty,
		const FLinearColor& InBody,
		const FLinearColor& InTop);

	void EnterDriverSeat(APappyCharacter* Pappy);
	void ExitDriverSeat();
	void ApplyPayNPatinaRespray();
	int32 GetSpeedMPH() const;
	void SyncRoofRackCargo();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	// Root collision & chassis hierarchy
	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<UBoxComponent> CollisionBox;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<USceneComponent> ChassisRoot;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<USceneComponent> BodyPivot;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<USceneComponent> BodyMeshRoot;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<UStaticMeshComponent> CustomMeshComp;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<USceneComponent> DriverVisualPivot;

	UPROPERTY(VisibleAnywhere, Category = "VW|Components")
	TObjectPtr<USceneComponent> RoofCargoRoot;

	// Independent front steering & 4 wheel spin pivots
	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SteerPivotFL;

	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SteerPivotFR;

	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SpinPivotFL;

	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SpinPivotFR;

	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SpinPivotRL;

	UPROPERTY(VisibleAnywhere, Category = "VW|Wheels")
	TObjectPtr<USceneComponent> SpinPivotRR;

	// Headlights & Camera
	UPROPERTY(VisibleAnywhere, Category = "VW|Lights")
	TObjectPtr<USpotLightComponent> HeadlightLeft;

	UPROPERTY(VisibleAnywhere, Category = "VW|Lights")
	TObjectPtr<USpotLightComponent> HeadlightRight;

	UPROPERTY(VisibleAnywhere, Category = "VW|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "VW|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// Runtime dynamic materials for respray & brake lights
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BodyPaintMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> TopPaintMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BrakeLightMat;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> HeadlightLensMat;

	UPROPERTY()
	TObjectPtr<APappyCharacter> DriverPappy;

	// Driving & suspension physics state
	bool bVisualsBuilt = false;
	float CollisionHalfHeight = 96.0f;
	float WheelRadiusCm = 35.0f;
	float ThrottleInput = 0.0f;
	float SteerInput = 0.0f;
	float SteerAngleDeg = 0.0f;
	float WheelSpinDeg = 0.0f;

	float SuspOffsetZ = 0.0f;
	float SuspVelZ = 0.0f;
	float BodyRollDeg = 0.0f;
	float BodyPitchDeg = 0.0f;
	float CargoWobbleRoll = 0.0f;
	float CargoWobblePitch = 0.0f;
	float EngineTime = 0.0f;
	float RoofWearCooldown = 0.0f;
	float HornCooldown = 0.0f;
	float LastHeadlightNightFactor = -1.0f;
	int32 ResprayPaletteIndex = 0;

	// Camera state
	int32 CameraModeIndex = 0;
	float CameraZoomOffset = 0.0f;
	float TimeSinceMouseLook = 0.0f;

	// Roof cargo sync cache
	int32 CachedLootCount = -1;
	FString CachedLootSig;

	// Visual builders
	void BuildVisuals();
	void BuildBeetleBody();
	void BuildMicrobusBody();
	void BuildWheelMesh(USceneComponent* SpinPivot, bool bIsRightSide);
	void BuildSeatedPappyVisual(const FVector& SeatOffset);

	// Simulation & camera updates
	void UpdateDrivingAndSuspension(float DeltaSeconds);
	void UpdateCamera(float DeltaSeconds, bool bSnapPitch = false);
	void PollMenuShortcutKeys();

	// Input handlers
	void InputThrottle(float Value);
	void InputSteer(float Value);
	void InputTurnCamera(float Value);
	void InputLookUpCamera(float Value);
	void InputZoomCamera(float Value);
	void HandleExitVehicle();
	void HandleHorn();
	void HandleRadioNext();
	void HandleDeployDonuts();
	void HandleChillTea();
	void HandleToggleMenu();
	void HandleCycleCamera();
	void HandleSkipTime();
	void HandleAcceptTitle();

	AGTAGameState* GetGTAGameState() const;
	AGTAHud* GetGTAHud() const;
};
