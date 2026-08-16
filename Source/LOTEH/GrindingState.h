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
	float GrindingProgress = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Grinding")
	float RequiredProgressPerUnit = 100.f;

public:
	UFUNCTION(BlueprintPure)
	float GetGrindProgressFraction() const;
};
