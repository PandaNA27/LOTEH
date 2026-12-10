// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "GrindingState.generated.h"

UCLASS()
class LOTEH_API UGrindingState : public UCraftingState
{
	GENERATED_BODY()

public:
	virtual void EnterState() override;
	virtual void UpdateInteraction(const FVector2D& DragDelta) override;
	virtual ECraftingStage GetStage() const override;

private:
	//float GrindingProgress = 0.0f;
	float HandlePos = 0.0f;      // running total of vertical mouse movement
	float ExtremePos = 0.0f;     // furthest point reached in the current direction
	float LastTurnPos = 0.0f;    // where the last turn-around happened
	float LastDirection = 0.0f;  // 0 = not started yet
	int32 StrokeCount = 0;
	void ResetStrokeTracking();
public:
	UFUNCTION(BlueprintPure)
	float GetGrindProgressFraction() const;
};
