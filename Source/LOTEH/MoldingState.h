// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "MoldingState.generated.h"

UENUM(BlueprintType)
enum class EMoldingPhase : uint8
{
	RollDough,
	PlaceInMold,
	CloseLid,
	Pressing,
	Completed
};

UCLASS()
class LOTEH_API UMoldingState : public UCraftingState
{
	GENERATED_BODY()
	
public:
	virtual void EnterState() override;
	virtual void UpdateInteraction(const FVector2D& DragDelta) override;
	virtual ECraftingStage GetStage() const override;

	UFUNCTION(BlueprintCallable) 
	void RollDough();

	UFUNCTION(BlueprintCallable) 
	void PlaceInMold();

	UFUNCTION(BlueprintCallable) 
	void CloseLid();

	UFUNCTION(BlueprintPure)
	EMoldingPhase GetCurrentPhase() const 
	{ 
		return CurrentPhase; 
	}

private:
	EMoldingPhase CurrentPhase = EMoldingPhase::RollDough;
	float PressingProgress = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Molding")
	float RequiredProgress = 100.0f;
};
