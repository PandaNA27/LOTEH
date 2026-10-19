// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "CraftingTuningData.h"
#include "FurnaceState.generated.h"

UENUM(BlueprintType)
enum class EFireLevel : uint8
{
	Invalid,
	Small,
	Mid,
	High
};

USTRUCT(BlueprintType)
struct FFireZoneRange
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	float Start = 0.0f;

	UPROPERTY(BlueprintReadOnly)
	float End = 0.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFireHeightChanged, float, HeightPercent);

UCLASS()
class LOTEH_API UFurnaceState : public UCraftingState
{
	GENERATED_BODY()

public:
	virtual void EnterState() override;
	virtual void UpdateState(float DeltaTime) override;
	virtual void StartInteraction() override;
	virtual void StopInteraction() override;
	virtual ECraftingStage GetStage() const override;

	UFUNCTION(BlueprintPure)
	float GetFireHeightPercent() const
	{
		return FireHeight;
	}

	UFUNCTION(BlueprintPure)
	FFireZoneRange GetZoneRange(EFireLevel Level) const;

	UFUNCTION(BlueprintPure)
	EFireLevel GetDominantFireLevel() const;

	UFUNCTION(BlueprintPure)
	bool DidFail() const { return bFailed; }

	UFUNCTION(BlueprintPure)
	float GetOutOfZoneTime() const { return TimeOutOfZone; }

	UFUNCTION(BlueprintPure)
	float GetOutOfZoneLimit() const;

	UFUNCTION(BlueprintPure)
	float GetProgress() const { return Progress; }

	UFUNCTION(BlueprintCallable)
	void SetExternalDrainMultiplier(float Multiplier) { ExternalDrainMultiplier = FMath::Max(Multiplier, 0.f); }

	// Bind in the Furnace fixture's UMG widget to drive the heat bar without polling every tick.
	UPROPERTY(BlueprintAssignable)
	FOnFireHeightChanged OnFireHeightChanged;

private:
	void GenerateZones();
	EFireLevel EvaluateZoneAt(float HeightPercent) const;

	FFireZoneRange SmallZone, MidZone, HighZone;
	float FireHeight = 0.0f;
	bool bIsHolding = false;
	float ElapsedTime = 0.0f;
	float ExternalDrainMultiplier = 1.0f;
	bool bFailed = false;
	float TimeOutOfZone = 0.f;
	float Progress = 0.25f;

	TMap<EFireLevel, float> TimeInZone;

	UCraftingTuningData* GetTuning() const;
};