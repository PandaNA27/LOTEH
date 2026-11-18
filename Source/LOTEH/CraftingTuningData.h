// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CraftingTuningData.generated.h"

UCLASS(BlueprintType)
class LOTEH_API UCraftingTuningData : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Grinding ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grinding")
	float GrindingRequiredProgressPerUnit = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grinding")
	int32 GrindingRequiredStrokesPerUnit = 3;
	// Minimum distance the mouse must travel one way before turning around counts as a stroke.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grinding")
	float GrindingMinStrokeDistance = 120.f;

	// How far the mouse may drift backwards before it counts as turning around (ignores hand jitter).
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Grinding")
	float GrindingTurnTolerance = 20.f;

	// --- Mixing ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	int32 MixingRequiredDirectionMatches = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingMinDragMagnitude = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingStirCooldown = 0.4f;   // seconds between counted stirs

	// Full back-and-forth cycles one arrow needs (1 cycle = there and back)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	int32 MixingCyclesPerArrow = 3;

	// Same idea as grinding: how far the mouse must travel one way for it to count
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingMinStrokeDistance = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingTurnTolerance = 2.f;

	// Seconds between one arrow finishing and the next one appearing
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingArrowDelay = 1.5f;

	// Seconds after the last arrow before moving on to molding
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingFinishDelay = 2.0f;

	// --- Molding ---
	//Total roller travel needed to finish molding. Formula: 2 x RollHalfLength x number of passes. One pass = the roller travels the full roll length once in one direction (up + down = 2 passes). Example: RollHalfLength 15, 6 passes = 180.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Molding")
	float MoldingRequiredProgress = 100.f;

	// Seconds to wait after rolling finishes (balls roll out) before leaving the crafting process
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Molding")
	float MoldingFinishDelay = 3.0f;

	// --- Furnace ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceRiseSpeed = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceFallSpeed = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceTopMarginPercent = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceBottomMarginPercent = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	FVector2D FurnaceSmallZoneWidthRange = FVector2D(8.f, 14.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	FVector2D FurnaceMediumZoneWidthRange = FVector2D(8.f, 14.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	FVector2D FurnaceLargeZoneWidthRange = FVector2D(8.f, 14.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceRequiredCraftDuration = 15.f;
	// Total seconds the fire may spend outside every zone before the run fails. 0 = never fail early.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceMaxOutOfZoneSeconds = 8.f;
	// How many furnace attempts the player gets before the run is lost. 0 = unlimited.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	int32 FurnaceMaxAttempts = 3;
	// Seconds the fire must spend inside a heat zone to complete the run.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceRequiredTimeInZone = 10.f;

	// Drain speed while OUTSIDE every zone, as a fraction of the fill speed. 0 = never drains, 1 = same speed.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceProgressDrainMultiplier = 0.5f;

	// Progress the run starts with (0 to 1). The run fails when it reaches 0.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Furnace")
	float FurnaceStartProgress = 0.25f;
};