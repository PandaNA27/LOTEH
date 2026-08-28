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
	// --- Mixing ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	int32 MixingRequiredDirectionMatches = 3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingMinDragMagnitude = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mixing")
	float MixingStirCooldown = 0.4f;   // seconds between counted stirs

	// --- Molding ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Molding")
	float MoldingRequiredProgress = 100.f;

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
};