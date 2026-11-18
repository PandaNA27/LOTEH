// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "Engine/EngineTypes.h"
#include "MoldingState.generated.h"


UENUM(BlueprintType)
enum class EMoldingPhase : uint8
{
	PlaceInMold,
	CloseLid,
	MoldDough,
	Completed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMoldingRolled);
UCLASS()
class LOTEH_API UMoldingState : public UCraftingState
{
	GENERATED_BODY()

public:
	virtual void EnterState() override;
	virtual void UpdateInteraction(const FVector2D& DragDelta) override;
	virtual ECraftingStage GetStage() const override;
	virtual void ExitState() override;

	UPROPERTY(BlueprintAssignable)
	FOnMoldingRolled OnMoldingRolled;

	UFUNCTION(BlueprintCallable)
	void PlaceInMold();

	UFUNCTION(BlueprintCallable)
	void CloseLid();

	UFUNCTION(BlueprintCallable)
	void AddRollProgress(float Amount);

	UFUNCTION(BlueprintPure)
	EMoldingPhase GetCurrentPhase() const
	{
		return CurrentPhase;
	}
	UFUNCTION(BlueprintPure)
	float GetMoldingProgress() const { return MoldingProgress; }

	UFUNCTION(BlueprintPure)
	float GetMoldingProgressPercent() const;

private:
	EMoldingPhase CurrentPhase = EMoldingPhase::PlaceInMold;
	float MoldingProgress = 0.0f;
	void AfterRollDelay();
	FTimerHandle FinishDelayHandle;
};