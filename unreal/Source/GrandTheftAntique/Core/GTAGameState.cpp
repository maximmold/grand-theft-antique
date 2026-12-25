#include "Core/GTAGameState.h"
#include "Audio/GTAMusicRadioManager.h"

AGTAGameState::AGTAGameState()
{
	CavernClues = {
		{ TEXT("glyph_1_three_peaks"), TEXT("Glyph I: The Three Blue Peaks"),
		  TEXT("Follow the glowing turquoise river east to the Water Serpent carving."), false },
		{ TEXT("glyph_2_water_serpent"), TEXT("Glyph II: The River Serpent"),
		  TEXT("Cross the timber footbridge toward the Twin Stalagmites and Starburst Bear."), false },
		{ TEXT("glyph_3_starburst_bear"), TEXT("Glyph III: The Starburst Bear"),
		  TEXT("Seek the Great Owl near the north Sun-Stone Archway—beside a dusty '55 VW Bug!"), false },
		{ TEXT("glyph_4_great_owl"), TEXT("Glyph IV: The Great Owl's Hearth"),
		  TEXT("All 4 clues decoded! The Sun-Stone Archway to the Sanctuary of the Whispering Valley is OPEN!"), false }
	};
}

void AGTAGameState::TickSystems(float DeltaSeconds)
{
	if (ToastTimeRemaining > 0.0f)
	{
		ToastTimeRemaining = FMath::Max(0.0f, ToastTimeRemaining - DeltaSeconds);
	}
	if (SubtitleTimeRemaining > 0.0f)
	{
		SubtitleTimeRemaining = FMath::Max(0.0f, SubtitleTimeRemaining - DeltaSeconds);
	}
	if (CitationPressure > 0.0f)
	{
		CitationPressure = FMath::Max(0.0f, CitationPressure - DeltaSeconds * 0.14f);
	}
	if (PoliteHeatStars > 0)
	{
		HeatDecayTimer += DeltaSeconds;
		if (HeatDecayTimer >= 26.0f)
		{
			HeatDecayTimer = 0.0f;
			PoliteHeatStars = FMath::Max(0, PoliteHeatStars - 1);
			if (PoliteHeatStars == 0)
			{
				BroadcastShoutout(TEXT("HOA Dispatch"), TEXT("Visual lost on the vintage Volkswagen. Returning to lawn duty."));
			}
		}
	}

	// Dynamic 24-hour San Patina Day/Night Clock
	if (!bTimeOfDayPaused && DayLengthRealSeconds > 1.0f)
	{
		const float HoursPerSecond = 24.0f / DayLengthRealSeconds;
		TimeOfDayHours += DeltaSeconds * HoursPerSecond;
		if (TimeOfDayHours >= 24.0f)
		{
			TimeOfDayHours = FMath::Fmod(TimeOfDayHours, 24.0f);
			AdvanceNewDay(false);
		}
	}
}

void AGTAGameState::ShowToast(const FString& Title, const FString& Body, float Duration)
{
	ActiveToastTitle = Title;
	ActiveToastBody = Body;
	ToastTimeRemaining = Duration;
}

void AGTAGameState::BroadcastShoutout(const FString& Speaker, const FString& Line, float Duration)
{
	ActiveSubtitle = FString::Printf(TEXT("%s: \"%s\""), *Speaker, *Line);
	SubtitleTimeRemaining = Duration;
}

void AGTAGameState::AddUnbankedAntique(const FString& AntiqueId, const FString& DisplayName, int32 Value, const FString& Note)
{
	FAntiqueItemData Item;
	Item.AntiqueId = AntiqueId;
	Item.DisplayName = DisplayName;
	Item.RestoredValue = Value;
	Item.Condition = 1.0f;
	Item.bIsRestored = false;
	Item.PappyNote = Note;
	UnbankedLoot.Add(Item);

	if (AGTAMusicRadioManager* Audio = AGTAMusicRadioManager::Get(GetWorld()))
	{
		Audio->PlayPickupChime();
	}
}

int32 AGTAGameState::BankAllUnbankedLoot()
{
	const int32 Count = UnbankedLoot.Num();
	if (Count <= 0)
	{
		return 0;
	}
	for (const FAntiqueItemData& Item : UnbankedLoot)
	{
		ShopInventory.Add(Item);
	}
	UnbankedLoot.Empty();
	if (AGTAMusicRadioManager* Audio = AGTAMusicRadioManager::Get(GetWorld()))
	{
		Audio->PlayPickupChime();
	}
	ShowToast(TEXT("HEIST HAUL BANKED!"),
		FString::Printf(TEXT("Secured %d antique(s) in Pappy's Shop! Press [M] to Restore, Sell, or Curate."), Count));
	return Count;
}

void AGTAGameState::ApplyRoofRackWear(float WearAmount)
{
	for (FAntiqueItemData& Item : UnbankedLoot)
	{
		Item.Condition = FMath::Clamp(Item.Condition - WearAmount, 0.35f, 1.0f);
	}
}

float AGTAGameState::GetAverageLootCondition() const
{
	if (UnbankedLoot.Num() == 0)
	{
		return 1.0f;
	}
	float Total = 0.0f;
	for (const FAntiqueItemData& Item : UnbankedLoot)
	{
		Total += Item.Condition;
	}
	return Total / static_cast<float>(UnbankedLoot.Num());
}

bool AGTAGameState::RestoreFirstShopItem()
{
	for (FAntiqueItemData& Item : ShopInventory)
	{
		if (!Item.bIsRestored)
		{
			const int32 Cost = 80;
			if (CashBalance < Cost)
			{
				ShowToast(TEXT("Need $80 for Restoration Supplies"), TEXT("Sell a crop or antique first!"));
				return false;
			}
			CashBalance -= Cost;
			Item.bIsRestored = true;
			Item.Condition = 1.0f;
			ShowToast(TEXT("WORKBENCH RESTORED!"),
				FString::Printf(TEXT("%s polished to gleaming museum mint quality!"), *Item.DisplayName));
			return true;
		}
	}
	ShowToast(TEXT("Nothing Needs Polishing"), TEXT("All shop antiques are already mint restored!"));
	return false;
}

bool AGTAGameState::SellFirstShopItem()
{
	if (ShopInventory.Num() == 0)
	{
		ShowToast(TEXT("Shop Shelves Empty"), TEXT("Hit the Gilded Hills Estate Sales or Whispering Cavern!"));
		return false;
	}
	const FAntiqueItemData Item = ShopInventory[0];
	ShopInventory.RemoveAt(0);
	const float CharmMult = 1.0f + (StatDadCharm - 1) * 0.14f;
	const float RestoredMult = Item.bIsRestored ? 1.55f : 0.72f;
	const int32 Payout = FMath::RoundToInt(Item.RestoredValue * Item.Condition * RestoredMult * CharmMult);
	CashBalance += Payout;
	ShowToast(TEXT("SOLD AT PAPPY'S ANTIQUES!"),
		FString::Printf(TEXT("Sold %s for $%d!"), *Item.DisplayName, Payout));
	return true;
}

bool AGTAGameState::CurateFirstShopItem()
{
	if (ShopInventory.Num() == 0)
	{
		ShowToast(TEXT("No Antique to Curate"), TEXT("Bank a haul from the Estate Sales first!"));
		return false;
	}
	const FAntiqueItemData Item = ShopInventory[0];
	ShopInventory.RemoveAt(0);
	MuseumExhibits.Add(Item);
	MuseumDailyIncome += Item.bIsRestored ? 120 : 60;
	ShowToast(TEXT("CURATED IN PAPPY'S MUSEUM!"),
		FString::Printf(TEXT("%s now draws $%d/day in tourist donations!"), *Item.DisplayName, MuseumDailyIncome));
	return true;
}

bool AGTAGameState::CompleteChore(const FString& ChoreId, const FString& Title, int32 Points, int32 CashBonus)
{
	if (CompletedChoresToday.Contains(ChoreId))
	{
		ShowToast(TEXT("Chore Done Today"), TEXT("Rest on the Farmhouse Porch to start a fresh morning!"));
		return false;
	}
	CompletedChoresToday.Add(ChoreId);
	HomesteadPoints += Points;
	CashBalance += CashBonus;
	ShowToast(TEXT("HOMESTEAD CHORE COMPLETE!"),
		FString::Printf(TEXT("%s: +%d Homestead Pts & +$%d!"), *Title, Points, CashBonus));
	return true;
}

void AGTAGameState::RecordCropHarvest(const FString& CropName, bool bIsMedicinal, int32 Points, int32 CashValue)
{
	HomesteadPoints += Points;
	if (bIsMedicinal)
	{
		HarvestedMedicinalCount++;
		ShowToast(TEXT("LICENSED MEDICINAL HARVEST!"),
			FString::Printf(TEXT("Harvested %s (+%d Homestead Pts). Press [M] to brew Chill Tea or sell!"), *CropName, Points));
	}
	else
	{
		HarvestedProduceCount++;
		CashBalance += CashValue;
		ShowToast(TEXT("HEIRLOOM PRODUCE HARVESTED!"),
			FString::Printf(TEXT("Harvested %s (+$%d & +%d Homestead Pts)!"), *CropName, CashValue, Points));
	}
}

bool AGTAGameState::SellAllFarmStandProduce()
{
	if (HarvestedProduceCount <= 0 && HarvestedMedicinalCount <= 0)
	{
		ShowToast(TEXT("Farm Stand Basket Empty"), TEXT("Harvest produce or licensed medicinal beds at Pappy's Homestead!"));
		return false;
	}
	const int32 Payout = HarvestedProduceCount * 55 + HarvestedMedicinalCount * 135;
	CashBalance += Payout;
	HarvestedProduceCount = 0;
	HarvestedMedicinalCount = 0;
	ShowToast(TEXT("FARM STAND SOLD OUT!"), FString::Printf(TEXT("Earned $%d from San Patina neighbors!"), Payout));
	return true;
}

bool AGTAGameState::BrewChillTea()
{
	if (HarvestedMedicinalCount <= 0)
	{
		ShowToast(TEXT("Need Medicinal Herb"), TEXT("Harvest a state-licensed medicinal bed in Pappy's garden first!"));
		return false;
	}
	HarvestedMedicinalCount--;
	ChillTeaCharges++;
	ShowToast(TEXT("BREWED PAPPY'S CHILL TEA!"),
		FString::Printf(TEXT("Press [T] anytime during an HOA chase to cool 2 stars! (%d charges)"), ChillTeaCharges));
	return true;
}

bool AGTAGameState::DrinkChillTea()
{
	if (ChillTeaCharges <= 0)
	{
		ShowToast(TEXT("Out of Chill Tea"), TEXT("Harvest medicinal beds at the Homestead and brew more in [M]!"));
		return false;
	}
	ChillTeaCharges--;
	PoliteHeatStars = FMath::Max(0, PoliteHeatStars - 2);
	CitationPressure = 0.0f;
	BroadcastShoutout(TEXT("Pappy"), TEXT("Ahhh... smooth Blue Ridge medicinal tea. Everybody just take a deep breath!"));
	ShowToast(TEXT("CHILL TEA SIPPED!"),
		FString::Printf(TEXT("Polite Heat cooled by 2 stars! (%d Chill Tea left)"), ChillTeaCharges));
	return true;
}

void AGTAGameState::AdvanceNewDay(bool bResetToMorning)
{
	HomesteadDay++;
	CompletedChoresToday.Empty();
	bTrailerRummagedToday = false;
	if (bResetToMorning)
	{
		TimeOfDayHours = 7.5f;
	}
	if (MuseumDailyIncome > 0)
	{
		CashBalance += MuseumDailyIncome;
	}
	ShowToast(FString::Printf(TEXT("DAY %d IN SAN PATINA!"), HomesteadDay),
		FString::Printf(TEXT("Chores & Trailer restocked, watered crops matured, Museum paid +$%d!"), MuseumDailyIncome));
}

void AGTAGameState::SkipTimeOfDay(float HoursToAdd)
{
	TimeOfDayHours += HoursToAdd;
	if (TimeOfDayHours >= 24.0f)
	{
		TimeOfDayHours = FMath::Fmod(TimeOfDayHours, 24.0f);
		AdvanceNewDay(false);
	}
	ShowToast(
		FString::Printf(TEXT("TIME OF DAY — %s"), *GetFormattedTimeOfDay()),
		FString::Printf(TEXT("Day %d (%s) — Press [N] anytime to jump ahead 3 hours."), HomesteadDay, *GetTimePeriodLabel()),
		3.0f);
}

FString AGTAGameState::GetFormattedTimeOfDay() const
{
	const float Wrapped = FMath::Fmod(FMath::Max(0.0f, TimeOfDayHours), 24.0f);
	const int32 Hour24 = FMath::FloorToInt(Wrapped);
	const int32 Minute = FMath::FloorToInt((Wrapped - static_cast<float>(Hour24)) * 60.0f);
	const bool bIsPM = (Hour24 >= 12);
	int32 Hour12 = Hour24 % 12;
	if (Hour12 == 0)
	{
		Hour12 = 12;
	}
	return FString::Printf(TEXT("%d:%02d %s"), Hour12, Minute, bIsPM ? TEXT("PM") : TEXT("AM"));
}

FString AGTAGameState::GetTimePeriodLabel() const
{
	const float H = FMath::Fmod(FMath::Max(0.0f, TimeOfDayHours), 24.0f);
	if (H >= 5.5f && H < 7.5f) return TEXT("Dawn");
	if (H >= 7.5f && H < 11.5f) return TEXT("Morning");
	if (H >= 11.5f && H < 16.0f) return TEXT("Afternoon");
	if (H >= 16.0f && H < 18.2f) return TEXT("Golden Hour");
	if (H >= 18.2f && H < 20.0f) return TEXT("Sunset Twilight");
	return TEXT("Starry Night");
}

float AGTAGameState::GetNightBlendAlpha() const
{
	const float H = FMath::Fmod(FMath::Max(0.0f, TimeOfDayHours), 24.0f);
	// Smooth dusk ramp 18:00 -> 19:45, full night 19:45 -> 05:15, smooth dawn ramp 05:15 -> 07:00
	if (H >= 19.75f || H <= 5.25f)
	{
		return 1.0f;
	}
	if (H > 18.0f)
	{
		return FMath::SmoothStep(18.0f, 19.75f, H);
	}
	if (H < 7.0f)
	{
		return 1.0f - FMath::SmoothStep(5.25f, 7.0f, H);
	}
	return 0.0f;
}

bool AGTAGameState::IsNightTime() const
{
	return GetNightBlendAlpha() > 0.35f;
}

bool AGTAGameState::UpgradeStat(int32 StatIndex)
{
	int32* Target = nullptr;
	FString Name;
	switch (StatIndex)
	{
		case 0: Target = &StatAppraisalEye; Name = TEXT("Appraisal Eye"); break;
		case 1: Target = &StatDadCharm; Name = TEXT("Dad Charm"); break;
		case 2: Target = &StatAirCooledWrenching; Name = TEXT("Air-Cooled Wrenching"); break;
		default: Target = &StatLiftAndStrap; Name = TEXT("Lift & Roof-Strap"); break;
	}
	if (*Target >= 5)
	{
		ShowToast(TEXT("STAT MAXED!"), FString::Printf(TEXT("%s is already Level 5!"), *Name));
		return false;
	}
	const int32 PtCost = 40;
	const int32 CashCost = 220;
	if (HomesteadPoints >= PtCost)
	{
		HomesteadPoints -= PtCost;
	}
	else if (CashBalance >= CashCost)
	{
		CashBalance -= CashCost;
	}
	else
	{
		ShowToast(TEXT("Need 40 Homestead Pts or $220"), TEXT("Do Homestead chores or sell antiques to upgrade Pappy!"));
		return false;
	}
	(*Target)++;
	ShowToast(TEXT("PAPPY LEVELED UP!"), FString::Printf(TEXT("%s is now Level %d!"), *Name, *Target));
	return true;
}

void AGTAGameState::AddEtiquetteViolation(int32 StarsToAdd, const FString& Reason)
{
	PoliteHeatStars = FMath::Clamp(PoliteHeatStars + StarsToAdd, 0, 5);
	HeatDecayTimer = 0.0f;
	BroadcastShoutout(TEXT("San Patina HOA"), Reason);
}

void AGTAGameState::ClearAllPoliteHeat(const FString& Reason)
{
	PoliteHeatStars = 0;
	CitationPressure = 0.0f;
	HeatDecayTimer = 0.0f;
	ShowToast(TEXT("POLITE HEAT CLEARED!"), Reason);
}

void AGTAGameState::AddCitationPressure(float Amount)
{
	CitationPressure = FMath::Clamp(CitationPressure + Amount, 0.0f, 1.0f);
	if (CitationPressure >= 1.0f)
	{
		const int32 Fine = FMath::Min(CashBalance, 150);
		CashBalance -= Fine;
		UnbankedLoot.Empty();
		PoliteHeatStars = 0;
		CitationPressure = 0.0f;
		ShowToast(TEXT("CITED BY SAN PATINA HOA!"),
			FString::Printf(TEXT("Polite stern lecture + $%d etiquette fine paid. Unbanked loot returned to Estate Sale!"), Fine), 6.0f);
	}
}

bool AGTAGameState::AttemptDadCharmTalkdown()
{
	if (PoliteHeatStars <= 0)
	{
		return false;
	}
	PoliteHeatStars = FMath::Max(0, PoliteHeatStars - 1);
	CitationPressure = FMath::Max(0.0f, CitationPressure - 0.5f);
	BroadcastShoutout(TEXT("Pappy"), TEXT("Now officer, you remind me of my nephew—have you checked the oil in this golf cart?"));
	ShowToast(TEXT("DAD CHARM WORKED!"), TEXT("Talked the HOA guard down by 1 Polite Heat star!"));
	return true;
}

bool AGTAGameState::DecodeClue(const FString& ClueId)
{
	for (FHieroglyphClueData& Clue : CavernClues)
	{
		if (Clue.ClueId == ClueId)
		{
			const bool bWasDecoded = Clue.bDecoded;
			Clue.bDecoded = true;
			if (!bWasDecoded)
			{
				HomesteadPoints += 35;
			}
			const int32 Count = GetDecodedClueCount();
			if (Count >= CavernClues.Num())
			{
				bSanctuaryUnlocked = true;
			}
			if (AGTAMusicRadioManager* Audio = AGTAMusicRadioManager::Get(GetWorld()))
			{
				Audio->PlayClueChime();
			}
			ShowToast(FString::Printf(TEXT("DECODED (%d/4): %s"), Count, *Clue.Title), Clue.DecodedHint, 6.0f);
			return true;
		}
	}
	return false;
}

int32 AGTAGameState::GetDecodedClueCount() const
{
	int32 Count = 0;
	for (const FHieroglyphClueData& Clue : CavernClues)
	{
		if (Clue.bDecoded) Count++;
	}
	return Count;
}

FString AGTAGameState::GetLatestClueHint() const
{
	for (const FHieroglyphClueData& Clue : CavernClues)
	{
		if (!Clue.bDecoded)
		{
			return FString::Printf(TEXT("Seek %s inside Whispering Hollow Cavern!"), *Clue.Title);
		}
	}
	return TEXT("All 4 Ancient Hieroglyphics decoded! Step through the North Sun-Stone Archway!");
}

void AGTAGameState::ClaimElderBlessing()
{
	if (bElderBlessingClaimed)
	{
		BroadcastShoutout(TEXT("Elder Tala"), TEXT("Welcome back, Pappy. May the Blue Ridge winds carry your old Volkswagen safely!"));
		return;
	}
	bElderBlessingClaimed = true;
	HomesteadPoints += 120;
	CashBalance += 600;
	AddUnbankedAntique(TEXT("ceremonial_star_tapestry"), TEXT("Ceremonial Star Tapestry"), 1850,
		TEXT("Gifted in friendship by Elder Tala of the Keepers of the Whispering Valley!"));
	ShowToast(TEXT("BLESSING OF THE WHISPERING VALLEY!"),
		TEXT("Elder Tala gifted the Ceremonial Star Tapestry (+120 Homestead Pts, +$600)!"), 6.5f);
}

void AGTAGameState::CycleRadioStation()
{
	RadioStationIndex = (RadioStationIndex + 1) % 4;
	BroadcastShoutout(TEXT("VW Dash Radio"), GetCurrentRadioLabel());
}

FString AGTAGameState::GetCurrentRadioLabel() const
{
	switch (RadioStationIndex)
	{
		case 0: return TEXT("FM 64.5 MERSEYBEAT GOLD — 1964 Liverpool Brit-Rock (\"Yeah, yeah, yeah—air-cooled style!\")");
		case 1: return TEXT("FM 67.0 PEPPER LANE PSYCH-POP — 1967 Abbey Road Brit-Rock (\"Penny Lane to Maplewood!\")");
		case 2: return TEXT("FM 101.3 BLUE RIDGE MERSEY FOLK — 1965 Acoustic Folk-Rock (\"Easy cruising down Hollow Road...\")");
		default: return TEXT("RADIO OFF — Quiet Blue Ridge Countryside (Press [Tab] to tune back in)");
	}
}

FString AGTAGameState::GetHeatResponderLabel() const
{
	switch (PoliteHeatStars)
	{
		case 0: return TEXT("Calm Neighborhood Cruising");
		case 1: return TEXT("1★ Nosy Estate Sale Volunteer");
		case 2: return TEXT("2★ HOA Security Golf Cart Patrol");
		case 3: return TEXT("3★ Municipal Parking Enforcement");
		case 4: return TEXT("4★ Vintage Appraisal Task Force");
		default: return TEXT("5★ Antique Roadshow TV Helicopter!");
	}
}
