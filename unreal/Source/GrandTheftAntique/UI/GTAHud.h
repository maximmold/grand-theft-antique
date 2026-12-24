#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "GTAHud.generated.h"

class AGTAGameState;
class APappyCharacter;
class AVintageVWVehicle;
class UFont;

UCLASS()
class GRANDTHEFTANTIQUE_API AGTAHud : public AHUD
{
	GENERATED_BODY()

public:
	AGTAHud();

	UPROPERTY(BlueprintReadWrite, Category = "GTA|HUD")
	bool bTitleScreenVisible = true;

	UPROPERTY(BlueprintReadWrite, Category = "GTA|HUD")
	bool bShopMenuOpen = false;

	UFUNCTION(BlueprintCallable, Category = "GTA|HUD")
	void DismissTitleScreen();

	UFUNCTION(BlueprintCallable, Category = "GTA|HUD")
	void ToggleShopMenu();

	UFUNCTION(BlueprintCallable, Category = "GTA|HUD")
	void HandleMenuShortcut(int32 Digit);

	virtual void DrawHUD() override;

private:
	void DrawPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border, float BorderThickness = 2.0f);
	void DrawProgressBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& FillColor, const FLinearColor& BgColor, const FLinearColor& BorderColor);
	void DrawShadowText(const FString& Text, float X, float Y, UFont* Font, const FLinearColor& Color, float Scale, bool bCenterX = false);

	void DrawTitleScreen(float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont);
	void DrawTopLeftPanel(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont);
	void DrawTopRightPanel(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont);
	void DrawToastBanner(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont);
	void DrawBottomCenter(const AGTAGameState* GS, const APappyCharacter* Pappy, const AVintageVWVehicle* ActiveVW, float W, float H, float S, UFont* MedFont, UFont* SmallFont);
	void DrawVehicleSpeedometer(const AGTAGameState* GS, const AVintageVWVehicle* ActiveVW, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont);
	void DrawShopModal(const AGTAGameState* GS, float W, float H, float S, UFont* LargeFont, UFont* MedFont, UFont* SmallFont);
};
