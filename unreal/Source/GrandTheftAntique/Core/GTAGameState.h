#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "GTAGameState.generated.h"

USTRUCT(BlueprintType)
struct FAntiqueItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString AntiqueId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 RestoredValue = 500;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Condition = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsRestored = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString PappyNote;
};

USTRUCT(BlueprintType)
struct FHieroglyphClueData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString ClueId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString DecodedHint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bDecoded = false;
};

UCLASS()
class GRANDTHEFTANTIQUE_API AGTAGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AGTAGameState();

	// Economy & Empire
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Economy")
	int32 CashBalance = 450;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Economy")
	int32 MuseumDailyIncome = 0;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Economy")
	TArray<FAntiqueItemData> UnbankedLoot;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Economy")
	TArray<FAntiqueItemData> ShopInventory;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Economy")
	TArray<FAntiqueItemData> MuseumExhibits;

	// Homestead, Produce & Legal Medicinal Marijuana
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	int32 HomesteadDay = 1;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	int32 HomesteadPoints = 40;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	int32 HarvestedProduceCount = 0;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	int32 HarvestedMedicinalCount = 0;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	int32 ChillTeaCharges = 1;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	TSet<FString> CompletedChoresToday;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Homestead")
	bool bTrailerRummagedToday = false;

	// RPG Stats (1 - 5)
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Stats")
	int32 StatAppraisalEye = 1;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Stats")
	int32 StatDadCharm = 1;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Stats")
	int32 StatAirCooledWrenching = 1;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Stats")
	int32 StatLiftAndStrap = 1;

	// Zero-Violence Polite Heat (0 - 5 Stars)
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Heat")
	int32 PoliteHeatStars = 0;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Heat")
	float CitationPressure = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Heat")
	float HeatDecayTimer = 0.0f;

	// Whispering Cavern & Hidden Civilization Mystery
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Cavern")
	TArray<FHieroglyphClueData> CavernClues;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Cavern")
	bool bSanctuaryUnlocked = false;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|Cavern")
	bool bElderBlessingClaimed = false;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|World")
	FString CurrentZone = TEXT("OVERWORLD");

	UPROPERTY(BlueprintReadWrite, Category = "GTA|World")
	FString CurrentDistrictName = TEXT("Pappy's 1910 Blue Ridge Homestead");

	// Dynamic 24-Hour Day/Night Cycle (starts at bright 9:30 AM Blue Ridge morning; 8 real minutes = 1 full day)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GTA|Time")
	float TimeOfDayHours = 9.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GTA|Time")
	float DayLengthRealSeconds = 480.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GTA|Time")
	bool bTimeOfDayPaused = false;

	// Radio & Notifications
	UPROPERTY(BlueprintReadWrite, Category = "GTA|Radio")
	int32 RadioStationIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|UI")
	FString ActiveToastTitle;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|UI")
	FString ActiveToastBody;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|UI")
	float ToastTimeRemaining = 0.0f;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|UI")
	FString ActiveSubtitle;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|UI")
	float SubtitleTimeRemaining = 0.0f;

	// Core Gameplay API
	void TickSystems(float DeltaSeconds);
	void ShowToast(const FString& Title, const FString& Body, float Duration = 4.5f);
	void BroadcastShoutout(const FString& Speaker, const FString& Line, float Duration = 4.2f);

	void AddUnbankedAntique(const FString& AntiqueId, const FString& DisplayName, int32 Value, const FString& Note);
	int32 BankAllUnbankedLoot();
	void ApplyRoofRackWear(float WearAmount);
	float GetAverageLootCondition() const;

	bool RestoreFirstShopItem();
	bool SellFirstShopItem();
	bool CurateFirstShopItem();

	bool CompleteChore(const FString& ChoreId, const FString& Title, int32 Points, int32 CashBonus);
	void RecordCropHarvest(const FString& CropName, bool bIsMedicinal, int32 Points, int32 CashValue);
	bool SellAllFarmStandProduce();
	bool BrewChillTea();
	bool DrinkChillTea();
	void AdvanceNewDay(bool bResetToMorning = true);

	void SkipTimeOfDay(float HoursToAdd = 3.0f);
	FString GetFormattedTimeOfDay() const;
	FString GetTimePeriodLabel() const;
	float GetNightBlendAlpha() const;
	bool IsNightTime() const;

	bool UpgradeStat(int32 StatIndex);
	void AddEtiquetteViolation(int32 StarsToAdd, const FString& Reason);
	void ClearAllPoliteHeat(const FString& Reason);
	void AddCitationPressure(float Amount);
	bool AttemptDadCharmTalkdown();

	bool DecodeClue(const FString& ClueId);
	int32 GetDecodedClueCount() const;
	FString GetLatestClueHint() const;
	void ClaimElderBlessing();

	void CycleRadioStation();
	FString GetCurrentRadioLabel() const;
	FString GetHeatResponderLabel() const;
};
