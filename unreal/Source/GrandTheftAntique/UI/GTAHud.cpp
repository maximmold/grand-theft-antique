#include "UI/GTAHud.h"
#include "Core/GTAGameState.h"
#include "Characters/PappyCharacter.h"
#include "Vehicles/VintageVWVehicle.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FLinearColor PanelBg(0.055f, 0.062f, 0.088f, 0.87f);
	const FLinearColor PanelBgDeep(0.035f, 0.042f, 0.062f, 0.94f);
	const FLinearColor GoldBorder(0.92f, 0.74f, 0.28f, 0.94f);
	const FLinearColor SubtleBorder(0.42f, 0.45f, 0.52f, 0.65f);
	const FLinearColor CreamText(0.97f, 0.95f, 0.89f, 1.0f);
	const FLinearColor MutedText(0.78f, 0.75f, 0.66f, 1.0f);
	const FLinearColor GoldText(0.98f, 0.82f, 0.34f, 1.0f);
	const FLinearColor TurquoiseText(0.26f, 0.90f, 0.88f, 1.0f);
	const FLinearColor EmeraldText(0.38f, 0.92f, 0.50f, 1.0f);
	const FLinearColor AmberAlert(0.98f, 0.56f, 0.20f, 1.0f);
	const FLinearColor CoralAlert(0.96f, 0.26f, 0.24f, 1.0f);
}

AGTAHud::AGTAHud()
{
	bTitleScreenVisible = true;
	bShopMenuOpen = false;
}

void AGTAHud::DismissTitleScreen()
{
	if (!bTitleScreenVisible)
	{
		return;
	}
	bTitleScreenVisible = false;
	if (UWorld* World = GetWorld())
	{
		if (AGTAGameState* GS = World->GetGameState<AGTAGameState>())
		{
			GS->ShowToast(
				TEXT("WELCOME HOME, PAPPY!"),
				TEXT("Hop in your '65 VW Bus, tend the 1910 Homestead, or explore the Blue Ridge Cavern!"),
				5.5f);
		}
	}
}

void AGTAHud::ToggleShopMenu()
{
	if (bTitleScreenVisible)
	{
		return;
	}
	bShopMenuOpen = !bShopMenuOpen;
}

void AGTAHud::HandleMenuShortcut(int32 Digit)
{
	if (!bShopMenuOpen)
	{
		return;
	}
	UWorld* World = GetWorld();
	AGTAGameState* GS = World ? World->GetGameState<AGTAGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	switch (Digit)
	{
	case 1:
		GS->RestoreFirstShopItem();
		break;
	case 2:
		GS->SellFirstShopItem();
		break;
	case 3:
		GS->CurateFirstShopItem();
		break;
	case 4:
		GS->SellAllFarmStandProduce();
		break;
	case 5:
		GS->BrewChillTea();
		break;
	case 6:
		GS->UpgradeStat(0);
		break;
	case 7:
		GS->UpgradeStat(1);
		break;
	case 8:
		GS->UpgradeStat(2);
		break;
	case 9:
		GS->UpgradeStat(3);
		break;
	default:
		break;
	}
}

void AGTAHud::DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border, float BorderThickness)
{
	DrawRect(Fill, X, Y, W, H);
	if (BorderThickness > 0.0f && Border.A > 0.01f)
	{
		DrawRect(Border, X, Y, W, BorderThickness);
		DrawRect(Border, X, Y + H - BorderThickness, W, BorderThickness);
		DrawRect(Border, X, Y, BorderThickness, H);
		DrawRect(Border, X + W - BorderThickness, Y, BorderThickness, H);
	}
}

void AGTAHud::DrawProgressBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& FillColor, const FLinearColor& BgColor, const FLinearColor& BorderColor)
{
	const float Clamped = FMath::Clamp(Fraction, 0.0f, 1.0f);
	DrawPanel(X, Y, W, H, BgColor, BorderColor, 1.5f);
	if (Clamped > 0.005f)
	{
		const float Pad = 2.0f;
		DrawRect(FillColor, X + Pad, Y + Pad, FMath::Max(0.0f, (W - Pad * 2.0f) * Clamped), FMath::Max(1.0f, H - Pad * 2.0f));
	}
}

void AGTAHud::DrawShadowText(const FString& Text, float X, float Y, UFont* Font, const FLinearColor& Color, float Scale, bool bCenterX)
{
	if (!Canvas || !Font || Text.IsEmpty())
	{
		return;
	}

	float DrawX = X;
	if (bCenterX)
	{
		float TextW = 0.0f;
		float TextH = 0.0f;
		Canvas->TextSize(Font, Text, TextW, TextH, Scale, Scale);
		DrawX = X - TextW * 0.5f;
	}

	const float ShadowOff = FMath::Max(1.0f, 1.4f * Scale);
	FCanvasTextItem ShadowItem(FVector2D(DrawX + ShadowOff, Y + ShadowOff), FText::FromString(Text), Font, FLinearColor(0.0f, 0.0f, 0.0f, 0.80f * Color.A));
	ShadowItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(ShadowItem);

	FCanvasTextItem MainItem(FVector2D(DrawX, Y), FText::FromString(Text), Font, Color);
	MainItem.Scale = FVector2D(Scale, Scale);
	Canvas->DrawItem(MainItem);
}

void AGTAHud::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GEngine)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	if (W < 100.0f || H < 100.0f)
	{
		return;
	}

	const float S = FMath::Clamp(H / 1080.0f, 0.68f, 2.25f);

	UFont* LargeFont = GEngine->GetLargeFont();
	UFont* MedFont = GEngine->GetMediumFont();
	UFont* SmallFont = GEngine->GetSmallFont();
	if (!LargeFont) LargeFont = MedFont;
	if (!SmallFont) SmallFont = MedFont;
	if (!MedFont) return;

	if (bTitleScreenVisible)
	{
		DrawTitleScreen(W, H, S, LargeFont, MedFont, SmallFont);
		return;
	}

	UWorld* World = GetWorld();
	const AGTAGameState* GS = World ? World->GetGameState<AGTAGameState>() : nullptr;
	const APappyCharacter* Pappy = nullptr;
	const AVintageVWVehicle* ActiveVW = nullptr;
	if (APlayerController* PC = GetOwningPlayerController())
	{
		APawn* ControlledPawn = PC->GetPawn();
		Pappy = Cast<APappyCharacter>(ControlledPawn);
		ActiveVW = Cast<AVintageVWVehicle>(ControlledPawn);
		if (Pappy && Pappy->ActiveVehicle)
		{
			ActiveVW = Pappy->ActiveVehicle;
		}
	}

	if (GS)
	{
		DrawTopLeftPanel(GS, W, H, S, LargeFont, MedFont, SmallFont);
		DrawTopRightPanel(GS, W, H, S, LargeFont, MedFont, SmallFont);
		DrawToastBanner(GS, W, H, S, LargeFont, MedFont);
		DrawBottomCenter(GS, Pappy, ActiveVW, W, H, S, MedFont, SmallFont);

		if (ActiveVW)
		{
			DrawVehicleSpeedometer(GS, ActiveVW, W, H, S, LargeFont, MedFont, SmallFont);
		}

		if (bShopMenuOpen)
		{
			DrawShopModal(GS, W, H, S, LargeFont, MedFont, SmallFont);
		}
	}
}

void AGTAHud::DrawTitleScreen(float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont)
{
	DrawRect(FLinearColor(0.025f, 0.030f, 0.045f, 0.78f), 0.0f, 0.0f, W, H);

	const float CardW = FMath::Min(W * 0.84f, 1080.0f * S);
	const float CardH = FMath::Min(H * 0.82f, 700.0f * S);
	const float CardX = (W - CardW) * 0.5f;
	const float CardY = (H - CardH) * 0.5f;

	DrawPanel(CardX, CardY, CardW, CardH, PanelBgDeep, GoldBorder, 3.0f * S);
	DrawRect(FLinearColor(0.92f, 0.74f, 0.28f, 0.14f), CardX + 4.0f * S, CardY + 4.0f * S, CardW - 8.0f * S, 136.0f * S);

	const float CenterX = W * 0.5f;
	DrawShadowText(TEXT("GRAND THEFT ANTIQUE"), CenterX, CardY + 26.0f * S, LargeFont, GoldText, 2.35f * S, true);
	DrawShadowText(TEXT("SAN PATINA COUNTY  •  UNREAL ENGINE 5 LUMEN OPEN WORLD"), CenterX, CardY + 86.0f * S, MedFont, TurquoiseText, 1.15f * S, true);
	DrawShadowText(TEXT("Play as Pappy: Tend the 1910 Blue Ridge Homestead, Cruise 10 Vintage Volkswagens, Outsmart Polite HOA Patrols & Uncover the Hidden Sanctuary!"),
		CenterX, CardY + 120.0f * S, SmallFont, CreamText, 1.02f * S, true);

	// Controls box inside title card
	const float BoxX = CardX + 44.0f * S;
	const float BoxY = CardY + 168.0f * S;
	const float BoxW = CardW - 88.0f * S;
	const float BoxH = CardH - 285.0f * S;
	DrawPanel(BoxX, BoxY, BoxW, BoxH, FLinearColor(0.07f, 0.08f, 0.11f, 0.90f), SubtleBorder, 1.5f * S);

	DrawShadowText(TEXT("CONTROLS & PAPPY'S PLAYBOOK"), BoxX + 24.0f * S, BoxY + 16.0f * S, MedFont, GoldText, 1.18f * S, false);

	const float Col1X = BoxX + 26.0f * S;
	const float Col2X = BoxX + BoxW * 0.52f;
	float RowY = BoxY + 56.0f * S;
	const float StepY = 34.0f * S;

	const TArray<TPair<FString, FString>> LeftControls = {
		{ TEXT("[W A S D] / Arrows"), TEXT("Walk / Drive Air-Cooled VW") },
		{ TEXT("[Mouse] + [Scroll]"), TEXT("Free-Look Orbit & Smooth Zoom") },
		{ TEXT("[V] Camera Mode"), TEXT("Cycle Chase / Close / Wide Views") },
		{ TEXT("[E] Interact"), TEXT("Pick Up, Enter VW, Farm, Portals") },
		{ TEXT("[Shift] / [C]"), TEXT("Sprint or Turbo / Polite Sneak") },
		{ TEXT("[H] or [Space]"), TEXT("Friendly Vintage VW Horn") }
	};

	const TArray<TPair<FString, FString>> RightControls = {
		{ TEXT("[Q] Glazed Donuts"), TEXT("Distract HOA Golf Cart Patrols") },
		{ TEXT("[R] Dad Charm"), TEXT("Talk Down 1 Polite Heat Star") },
		{ TEXT("[T] Chill Tea"), TEXT("Sip Licensed Herb Tea (-2 Stars)") },
		{ TEXT("[Tab] Brit-Rock Radio"), TEXT("Cycle 1960s Stations / Mute") },
		{ TEXT("[N] Time of Day"), TEXT("Skip Ahead 3 Hours (Day/Night)") },
		{ TEXT("[M] Pappy's Menu"), TEXT("Shop, Farm Stand, Journal & Stats") }
	};

	for (int32 i = 0; i < LeftControls.Num(); ++i)
	{
		DrawShadowText(LeftControls[i].Key, Col1X, RowY, SmallFont, GoldText, 1.05f * S, false);
		DrawShadowText(LeftControls[i].Value, Col1X + 185.0f * S, RowY, SmallFont, CreamText, 1.02f * S, false);

		DrawShadowText(RightControls[i].Key, Col2X, RowY, SmallFont, TurquoiseText, 1.05f * S, false);
		DrawShadowText(RightControls[i].Value, Col2X + 175.0f * S, RowY, SmallFont, CreamText, 1.02f * S, false);

		RowY += StepY;
	}

	// Highlighted 5-district teaser row
	DrawShadowText(
		TEXT("5 DISTRICTS: 1910 Blue Ridge Homestead  |  Old Town Maplewood  |  Gilded Hills Mansions  |  Bayside Boardwalk & Lighthouse  |  Whispering Hollow Cavern & Sanctuary"),
		CenterX, BoxY + BoxH - 36.0f * S, SmallFont, EmeraldText, 0.94f * S, true);

	// Pulsing golden CTA button
	const float Pulse = 0.78f + 0.22f * FMath::Sin(GetWorld() ? GetWorld()->GetTimeSeconds() * 4.2f : 0.0f);
	const float BtnW = 540.0f * S;
	const float BtnH = 62.0f * S;
	const float BtnX = CenterX - BtnW * 0.5f;
	const float BtnY = CardY + CardH - 92.0f * S;

	DrawPanel(BtnX, BtnY, BtnW, BtnH,
		FLinearColor(0.84f * Pulse, 0.62f * Pulse, 0.16f * Pulse, 0.92f),
		FLinearColor(1.0f, 0.92f, 0.55f, 1.0f),
		2.5f * S);
	DrawShadowText(TEXT("PRESS [ENTER] OR [E] TO PLAY AS PAPPY"), CenterX, BtnY + 17.0f * S, LargeFont, FLinearColor(0.06f, 0.05f, 0.03f, 1.0f), 1.18f * S, true);
}

void AGTAHud::DrawTopLeftPanel(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont)
{
	const float Pad = 22.0f * S;
	const float PanelW = 540.0f * S;
	const float PanelH = 182.0f * S;
	DrawPanel(Pad, Pad, PanelW, PanelH, PanelBg, GoldBorder, 2.0f * S);

	float Y = Pad + 12.0f * S;
	const float X = Pad + 16.0f * S;

	DrawShadowText(TEXT("GRAND THEFT ANTIQUE — PAPPY"), X, Y, LargeFont, GoldText, 1.12f * S, false);
	const FString ClockStr = FString::Printf(TEXT("Day %d  •  %s (%s)"), GS->HomesteadDay, *GS->GetFormattedTimeOfDay(), *GS->GetTimePeriodLabel());
	DrawShadowText(ClockStr, X + 286.0f * S, Y + 5.0f * S, SmallFont, GS->IsNightTime() ? TurquoiseText : GoldText, 0.92f * S, false);
	Y += 32.0f * S;

	const FString DistrictLine = FString::Printf(TEXT("%s  •  [%s]  •  [N] Time"),
		*GS->CurrentDistrictName, *GS->CurrentZone);
	DrawShadowText(DistrictLine, X, Y, MedFont, TurquoiseText, 0.94f * S, false);
	Y += 28.0f * S;

	// Dynamic mission text
	FString MissionText;
	if (GS->UnbankedLoot.Num() > 0)
	{
		MissionText = FString::Printf(TEXT("Haul: %d antique(s) strapped (%d%% mint) — Bank at Pappy's Shop!"),
			GS->UnbankedLoot.Num(), FMath::RoundToInt(GS->GetAverageLootCondition() * 100.0f));
	}
	else if (!GS->bSanctuaryUnlocked)
	{
		MissionText = GS->GetLatestClueHint();
	}
	else if (!GS->bElderBlessingClaimed)
	{
		MissionText = TEXT("Step through the Cavern Sun-Stone Archway to meet Elder Tala!");
	}
	else
	{
		MissionText = TEXT("Explore San Patina, restore estate antiques & grow Pappy's Museum!");
	}
	DrawShadowText(FString::Printf(TEXT("Mission: %s"), *MissionText), X, Y, SmallFont, CreamText, 0.95f * S, false);
	Y += 26.0f * S;

	// Cavern Hieroglyphics progress + 4 pips
	const int32 Decoded = GS->GetDecodedClueCount();
	const FString GlyphLabel = FString::Printf(TEXT("Cavern Hieroglyphics: %d / 4  %s"),
		Decoded, GS->bSanctuaryUnlocked ? TEXT("[SANCTUARY OPEN!]") : TEXT(""));
	DrawShadowText(GlyphLabel, X, Y, SmallFont, Decoded >= 4 ? EmeraldText : GoldText, 0.98f * S, false);
	Y += 26.0f * S;

	const float PipW = 42.0f * S;
	const float PipH = 12.0f * S;
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bFilled = (i < Decoded);
		DrawPanel(X + i * (PipW + 8.0f * S), Y, PipW, PipH,
			bFilled ? TurquoiseText : FLinearColor(0.14f, 0.16f, 0.20f, 0.9f),
			bFilled ? GoldBorder : SubtleBorder, 1.2f * S);
	}

	const FString ShopCounts = FString::Printf(TEXT("Shop: %d  |  Museum: %d  |  Farm: %dP / %dM"),
		GS->ShopInventory.Num(), GS->MuseumExhibits.Num(), GS->HarvestedProduceCount, GS->HarvestedMedicinalCount);
	DrawShadowText(ShopCounts, X + 206.0f * S, Y - 4.0f * S, SmallFont, MutedText, 0.90f * S, false);
}

void AGTAHud::DrawTopRightPanel(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont)
{
	const float Pad = 22.0f * S;
	const float PanelW = 390.0f * S;
	const float PanelH = (GS->PoliteHeatStars > 0 || GS->CitationPressure > 0.01f) ? (196.0f * S) : (164.0f * S);
	const float PanelX = W - Pad - PanelW;
	const float PanelY = Pad;

	DrawPanel(PanelX, PanelY, PanelW, PanelH, PanelBg, GS->PoliteHeatStars >= 3 ? AmberAlert : GoldBorder, 2.0f * S);

	const float X = PanelX + 16.0f * S;
	float Y = PanelY + 12.0f * S;

	DrawShadowText(FString::Printf(TEXT("$ %d"), GS->CashBalance), X, Y, LargeFont, EmeraldText, 1.35f * S, false);
	DrawShadowText(FString::Printf(TEXT("Museum: +$%d/day"), GS->MuseumDailyIncome), X + 160.0f * S, Y + 8.0f * S, SmallFont, GoldText, 0.98f * S, false);
	Y += 38.0f * S;

	DrawShadowText(FString::Printf(TEXT("Homestead Pts: %d"), GS->HomesteadPoints), X, Y, SmallFont, CreamText, 0.98f * S, false);
	DrawShadowText(FString::Printf(TEXT("Chill Tea [T]: %d"), GS->ChillTeaCharges), X + 188.0f * S, Y, SmallFont, TurquoiseText, 0.98f * S, false);
	Y += 28.0f * S;

	// 5-Star Polite Heat Display
	DrawShadowText(TEXT("POLITE HEAT:"), X, Y + 2.0f * S, SmallFont, MutedText, 0.92f * S, false);
	const float StarStartX = X + 114.0f * S;
	for (int32 i = 0; i < 5; ++i)
	{
		const bool bLit = (i < GS->PoliteHeatStars);
		const FLinearColor StarCol = bLit
			? (GS->PoliteHeatStars >= 4 ? CoralAlert : (GS->PoliteHeatStars >= 2 ? AmberAlert : GoldText))
			: FLinearColor(0.32f, 0.34f, 0.38f, 0.65f);
		DrawShadowText(bLit ? TEXT("★") : TEXT("☆"), StarStartX + i * 32.0f * S, Y - 5.0f * S, LargeFont, StarCol, 1.25f * S, false);
	}
	Y += 32.0f * S;

	DrawShadowText(GS->GetHeatResponderLabel(), X, Y, SmallFont,
		GS->PoliteHeatStars > 0 ? AmberAlert : EmeraldText, 0.94f * S, false);
	Y += 26.0f * S;

	// HOA Citation Pressure bar
	if (GS->PoliteHeatStars > 0 || GS->CitationPressure > 0.01f)
	{
		DrawShadowText(FString::Printf(TEXT("HOA Citation Pressure: %d%%"), FMath::RoundToInt(GS->CitationPressure * 100.0f)),
			X, Y, SmallFont, GS->CitationPressure > 0.6f ? CoralAlert : CreamText, 0.90f * S, false);
		Y += 20.0f * S;
		const FLinearColor BarCol = FLinearColor::LerpUsingHSV(AmberAlert, CoralAlert, GS->CitationPressure);
		DrawProgressBar(X, Y, PanelW - 32.0f * S, 16.0f * S, GS->CitationPressure, BarCol, FLinearColor(0.10f, 0.11f, 0.14f, 0.95f), SubtleBorder);
	}
}

void AGTAHud::DrawToastBanner(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont)
{
	if (GS->ToastTimeRemaining <= 0.0f || GS->ActiveToastTitle.IsEmpty())
	{
		return;
	}

	const float Alpha = FMath::Clamp(GS->ToastTimeRemaining / 0.6f, 0.0f, 1.0f);
	const float BannerW = FMath::Min(W * 0.56f, 700.0f * S);
	const float BannerH = 82.0f * S;
	const float BannerX = (W - BannerW) * 0.5f;
	const float BannerY = 24.0f * S;

	FLinearColor Fill(0.08f, 0.07f, 0.04f, 0.92f * Alpha);
	FLinearColor Border(0.96f, 0.78f, 0.28f, 0.98f * Alpha);
	DrawPanel(BannerX, BannerY, BannerW, BannerH, Fill, Border, 2.5f * S);

	FLinearColor TitleCol = GoldText;
	TitleCol.A = Alpha;
	FLinearColor BodyCol = CreamText;
	BodyCol.A = Alpha;

	DrawShadowText(GS->ActiveToastTitle, W * 0.5f, BannerY + 11.0f * S, LargeFont, TitleCol, 1.12f * S, true);
	DrawShadowText(GS->ActiveToastBody, W * 0.5f, BannerY + 46.0f * S, MedFont, BodyCol, 0.92f * S, true);
}

void AGTAHud::DrawBottomCenter(const AGTAGameState* GS, const APappyCharacter* Pappy, const AVintageVWVehicle* ActiveVW, float W, float H, float S, UFont* MedFont, UFont* SmallFont)
{
	const float CenterX = W * 0.5f;

	// Bottom controls + camera bar
	const float BarW = FMath::Min(W * 0.74f, 940.0f * S);
	const float BarH = 38.0f * S;
	const float BarX = CenterX - BarW * 0.5f;
	const float BarY = H - 50.0f * S;

	DrawPanel(BarX, BarY, BarW, BarH, FLinearColor(0.045f, 0.052f, 0.072f, 0.84f), SubtleBorder, 1.5f * S);

	const FString CamMode = Pappy ? Pappy->GetCameraModeName() : (ActiveVW ? TEXT("VW Chase") : TEXT("Chase"));
	const FString BarText = ActiveVW
		? FString::Printf(TEXT("[V] Cam: %s   |   [E] Exit VW   |   [Shift] Turbo   |   [H/Space] Horn   |   [Tab] Radio   |   [Q] Donuts   |   [T] Chill Tea   |   [M] Menu"), *CamMode)
		: FString::Printf(TEXT("[V] Cam: %s   |   [E] Interact   |   [Q] Donuts   |   [R] Dad Charm   |   [T] Chill Tea   |   [M] Shop & Upgrades   |   [Tab] Radio"), *CamMode);
	DrawShadowText(BarText, CenterX, BarY + 10.0f * S, SmallFont, CreamText, 0.90f * S, true);

	float NextY = BarY - 10.0f * S;

	// Comedic Pappy / HOA Subtitle Bar
	if (GS->SubtitleTimeRemaining > 0.0f && !GS->ActiveSubtitle.IsEmpty())
	{
		const float SubAlpha = FMath::Clamp(GS->SubtitleTimeRemaining / 0.5f, 0.0f, 1.0f);
		const float SubW = FMath::Min(W * 0.68f, 840.0f * S);
		const float SubH = 42.0f * S;
		const float SubY = NextY - SubH;

		DrawPanel(CenterX - SubW * 0.5f, SubY, SubW, SubH,
			FLinearColor(0.04f, 0.05f, 0.07f, 0.88f * SubAlpha),
			FLinearColor(0.26f, 0.86f, 0.84f, 0.85f * SubAlpha), 1.5f * S);

		FLinearColor SubCol = CreamText;
		SubCol.A = SubAlpha;
		DrawShadowText(GS->ActiveSubtitle, CenterX, SubY + 11.0f * S, MedFont, SubCol, 0.92f * S, true);
		NextY = SubY - 10.0f * S;
	}

	// Context Interact Prompt
	if (!bShopMenuOpen && Pappy)
	{
		const FString Prompt = Pappy->GetNearbyInteractPrompt();
		if (!Prompt.IsEmpty())
		{
			const float PromptW = FMath::Clamp(Prompt.Len() * 11.5f * S + 70.0f * S, 320.0f * S, 760.0f * S);
			const float PromptH = 46.0f * S;
			const float PromptY = NextY - PromptH;
			DrawPanel(CenterX - PromptW * 0.5f, PromptY, PromptW, PromptH,
				FLinearColor(0.09f, 0.08f, 0.04f, 0.92f), GoldBorder, 2.0f * S);
			DrawShadowText(Prompt, CenterX, PromptY + 12.0f * S, MedFont, GoldText, 1.02f * S, true);
		}
	}
}

void AGTAHud::DrawVehicleSpeedometer(const AGTAGameState* GS, const AVintageVWVehicle* ActiveVW, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont)
{
	if (!ActiveVW)
	{
		return;
	}

	const AVintageVWVehicle* VW = ActiveVW;
	const float Pad = 22.0f * S;
	const float PanelW = 390.0f * S;
	const float PanelH = 166.0f * S;
	const float PanelX = W - Pad - PanelW;
	const float PanelY = H - Pad - PanelH - 44.0f * S;

	DrawPanel(PanelX, PanelY, PanelW, PanelH, PanelBg, TurquoiseText, 2.0f * S);

	const float X = PanelX + 16.0f * S;
	float Y = PanelY + 12.0f * S;

	DrawShadowText(VW->DisplayName, X, Y, MedFont, GoldText, 1.02f * S, false);
	Y += 30.0f * S;

	const int32 SpeedMPH = VW->GetSpeedMPH();
	DrawShadowText(FString::Printf(TEXT("%d MPH"), SpeedMPH), X, Y, LargeFont, CreamText, 1.55f * S, false);

	const int32 MintPct = FMath::RoundToInt(GS->GetAverageLootCondition() * 100.0f);
	const FString RackText = GS->UnbankedLoot.Num() > 0
		? FString::Printf(TEXT("Roof Rack: %d item(s) • %d%% Mint"), GS->UnbankedLoot.Num(), MintPct)
		: TEXT("Roof Rack: Ready (100% Mint)");
	DrawShadowText(RackText, X + 150.0f * S, Y + 12.0f * S, SmallFont, MintPct >= 80 ? EmeraldText : AmberAlert, 0.90f * S, false);
	Y += 44.0f * S;

	// Speed bar
	const float SpeedFrac = FMath::Clamp(static_cast<float>(SpeedMPH) / 72.0f, 0.0f, 1.0f);
	const FLinearColor SpeedCol = FLinearColor::LerpUsingHSV(TurquoiseText, GoldText, SpeedFrac);
	DrawProgressBar(X, Y, PanelW - 32.0f * S, 14.0f * S, SpeedFrac, SpeedCol, FLinearColor(0.10f, 0.12f, 0.15f, 0.95f), SubtleBorder);
	Y += 24.0f * S;

	// Radio station banner
	DrawShadowText(FString::Printf(TEXT("[Tab] %s"), *GS->GetCurrentRadioLabel()), X, Y, SmallFont, TurquoiseText, 0.84f * S, false);
}

void AGTAHud::DrawShopModal(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont)
{
	DrawRect(FLinearColor(0.02f, 0.025f, 0.04f, 0.65f), 0.0f, 0.0f, W, H);

	const float ModalW = FMath::Min(W * 0.88f, 1220.0f * S);
	const float ModalH = FMath::Min(H * 0.82f, 760.0f * S);
	const float ModalX = (W - ModalW) * 0.5f;
	const float ModalY = (H - ModalH) * 0.5f;

	DrawPanel(ModalX, ModalY, ModalW, ModalH, PanelBgDeep, GoldBorder, 3.0f * S);

	// Header
	DrawRect(FLinearColor(0.92f, 0.74f, 0.28f, 0.14f), ModalX + 4.0f * S, ModalY + 4.0f * S, ModalW - 8.0f * S, 76.0f * S);
	DrawShadowText(TEXT("PAPPY'S ANTIQUES, FARM STAND, CLUE JOURNAL & UPGRADES"), ModalX + 26.0f * S, ModalY + 14.0f * S, LargeFont, GoldText, 1.25f * S, false);
	DrawShadowText(
		FString::Printf(TEXT("Cash: $%d   |   Homestead Pts: %d   |   Museum Income: +$%d/day (%d Exhibits)   |   Chill Tea: %d"),
			GS->CashBalance, GS->HomesteadPoints, GS->MuseumDailyIncome, GS->MuseumExhibits.Num(), GS->ChillTeaCharges),
		ModalX + 26.0f * S, ModalY + 50.0f * S, SmallFont, EmeraldText, 0.98f * S, false);

	const float ColPad = 24.0f * S;
	const float ColW = (ModalW - ColPad * 3.0f) * 0.5f;
	const float ColH = ModalH - 148.0f * S;
	const float ColY = ModalY + 96.0f * S;
	const float LeftX = ModalX + ColPad;
	const float RightX = LeftX + ColW + ColPad;

	// --- LEFT COLUMN: SHOP & FARM STAND ---
	DrawPanel(LeftX, ColY, ColW, ColH, PanelBg, SubtleBorder, 1.5f * S);
	float LY = ColY + 14.0f * S;
	const float LX = LeftX + 18.0f * S;

	DrawShadowText(FString::Printf(TEXT("PAPPY'S SHOP INVENTORY (%d)"), GS->ShopInventory.Num()), LX, LY, MedFont, GoldText, 1.05f * S, false);
	LY += 30.0f * S;

	if (GS->ShopInventory.Num() == 0)
	{
		DrawShadowText(TEXT("Shelves are clear! Grab antiques at Gilded Hills or Whispering Cavern & bank at Pappy's Shop."),
			LX, LY, SmallFont, MutedText, 0.90f * S, false);
		LY += 32.0f * S;
	}
	else
	{
		const int32 MaxShow = FMath::Min(GS->ShopInventory.Num(), 5);
		for (int32 i = 0; i < MaxShow; ++i)
		{
			const FAntiqueItemData& Item = GS->ShopInventory[i];
			const FString Row = FString::Printf(TEXT("• %s  [%s]  ~$%d (%d%%)"),
				*Item.DisplayName,
				Item.bIsRestored ? TEXT("MINT RESTORED") : TEXT("DUSTY"),
				Item.RestoredValue,
				FMath::RoundToInt(Item.Condition * 100.0f));
			DrawShadowText(Row, LX, LY, SmallFont, Item.bIsRestored ? EmeraldText : CreamText, 0.92f * S, false);
			LY += 24.0f * S;
		}
		if (GS->ShopInventory.Num() > MaxShow)
		{
			DrawShadowText(FString::Printf(TEXT("  ...and %d more antique(s) in back storage."), GS->ShopInventory.Num() - MaxShow),
				LX, LY, SmallFont, MutedText, 0.88f * S, false);
			LY += 24.0f * S;
		}
	}

	LY = FMath::Max(LY + 10.0f * S, ColY + 186.0f * S);
	DrawShadowText(TEXT("WORKBENCH & SHOP ACTIONS"), LX, LY, MedFont, TurquoiseText, 1.0f * S, false);
	LY += 28.0f * S;
	DrawShadowText(TEXT("[1] Restore First Dusty Antique ($80 -> 1.55x Mint Payout)"), LX, LY, SmallFont, CreamText, 0.96f * S, false);
	LY += 28.0f * S;
	DrawShadowText(TEXT("[2] Sell First Antique (Boosted by Dad Charm Level)"), LX, LY, SmallFont, CreamText, 0.96f * S, false);
	LY += 28.0f * S;
	DrawShadowText(TEXT("[3] Curate First Antique in Museum (+$60-$120/day Passive)"), LX, LY, SmallFont, CreamText, 0.96f * S, false);
	LY += 40.0f * S;

	DrawShadowText(TEXT("HOMESTEAD FARM STAND & LICENSED APOTHECARY"), LX, LY, MedFont, EmeraldText, 1.0f * S, false);
	LY += 28.0f * S;
	DrawShadowText(
		FString::Printf(TEXT("Basket: %d Heirloom Produce ($55 ea)  •  %d Licensed Medicinal Herb ($135 ea)"),
			GS->HarvestedProduceCount, GS->HarvestedMedicinalCount),
		LX, LY, SmallFont, MutedText, 0.92f * S, false);
	LY += 28.0f * S;
	DrawShadowText(TEXT("[4] Sell All Farm Stand Produce & Licensed Herb"), LX, LY, SmallFont, CreamText, 0.96f * S, false);
	LY += 28.0f * S;
	DrawShadowText(TEXT("[5] Brew Pappy's Chill Tea (1 Medicinal Herb -> +1 [T] Charge)"), LX, LY, SmallFont, TurquoiseText, 0.96f * S, false);

	// --- RIGHT COLUMN: RPG STATS & CAVERN CLUE JOURNAL ---
	DrawPanel(RightX, ColY, ColW, ColH, PanelBg, SubtleBorder, 1.5f * S);
	float RY = ColY + 14.0f * S;
	const float RX = RightX + 18.0f * S;

	DrawShadowText(TEXT("PAPPY'S RPG UPGRADES (40 Homestead Pts or $220)"), RX, RY, MedFont, GoldText, 1.02f * S, false);
	RY += 32.0f * S;

	struct FStatRow
	{
		FString Key;
		FString Label;
		int32 Level;
	};
	const TArray<FStatRow> Stats = {
		{ TEXT("[6]"), TEXT("Appraisal Eye (Bonus antique spotting & value)"), GS->StatAppraisalEye },
		{ TEXT("[7]"), TEXT("Dad Charm (+14% sale payout & HOA talkdown)"), GS->StatDadCharm },
		{ TEXT("[8]"), TEXT("Air-Cooled Wrenching (Faster VW acceleration)"), GS->StatAirCooledWrenching },
		{ TEXT("[9]"), TEXT("Lift & Roof-Strap (Tougher haul condition)"), GS->StatLiftAndStrap }
	};

	for (const FStatRow& St : Stats)
	{
		DrawShadowText(FString::Printf(TEXT("%s %s  (Lv %d/5)"), *St.Key, *St.Label, St.Level), RX, RY, SmallFont, CreamText, 0.92f * S, false);
		RY += 20.0f * S;
		DrawProgressBar(RX, RY, ColW - 36.0f * S, 12.0f * S, static_cast<float>(St.Level) / 5.0f, GoldText, FLinearColor(0.11f, 0.12f, 0.16f, 0.95f), SubtleBorder);
		RY += 24.0f * S;
	}

	RY += 12.0f * S;
	DrawShadowText(FString::Printf(TEXT("WHISPERING HOLLOW CLUE JOURNAL (%d / 4)"), GS->GetDecodedClueCount()), RX, RY, MedFont, TurquoiseText, 1.02f * S, false);
	RY += 30.0f * S;

	for (const FHieroglyphClueData& Clue : GS->CavernClues)
	{
		const FLinearColor TitleCol = Clue.bDecoded ? EmeraldText : MutedText;
		DrawShadowText(FString::Printf(TEXT("%s %s"), Clue.bDecoded ? TEXT("[DECODED]") : TEXT("[LOCKED] "), *Clue.Title),
			RX, RY, SmallFont, TitleCol, 0.92f * S, false);
		RY += 20.0f * S;
		DrawShadowText(Clue.bDecoded ? Clue.DecodedHint : TEXT("Explore Whispering Hollow Cavern south of the Homestead to decode..."),
			RX + 14.0f * S, RY, SmallFont, Clue.bDecoded ? CreamText : FLinearColor(0.55f, 0.56f, 0.60f, 1.0f), 0.84f * S, false);
		RY += 28.0f * S;
	}

	// Footer
	DrawShadowText(TEXT("PRESS [1] - [9] TO EXECUTE ACTION   •   PRESS [M] TO CLOSE MENU"),
		W * 0.5f, ModalY + ModalH - 36.0f * S, MedFont, GoldText, 0.98f * S, true);
}
