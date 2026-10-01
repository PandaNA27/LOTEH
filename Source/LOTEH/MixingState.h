// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "MixingState.generated.h"

UENUM()
enum class EMixingPhase : uint8
{
	AddAgent,
	DirectionMatch,
	Completed
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMixingDirectionChanged, ECraftingDragDirection, TargetDirection);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMixingDirectionMatched, int32, MatchIndex);

UCLASS()
class LOTEH_API UMixingState : public UCraftingState
{
	GENERATED_BODY()
	
public:
	virtual void EnterState() override;
	virtual void UpdateInteraction(const FVector2D& DragDelta) override;
	virtual ECraftingStage GetStage() const override;

	UFUNCTION(BlueprintCallable)
	void AddStickyAgent();

	UFUNCTION(BlueprintPure)
	EMixingPhase GetCurrentPhase() const { return CurrentPhase; }

	UFUNCTION(BlueprintPure)
	ECraftingDragDirection GetTargetDirection() const { return TargetDirection; }

	UFUNCTION(BlueprintPure)
	int32 GetCurrentMatchIndex() const { return CurrentMatchIndex; }

	UFUNCTION(BlueprintPure)
	int32 GetRequiredDirectionMatches() const;

	UPROPERTY(BlueprintAssignable)
	FOnMixingDirectionChanged OnDirectionChanged;

	UPROPERTY(BlueprintAssignable)
	FOnMixingDirectionMatched OnDirectionMatched;

private:
	void GenerateNextDirection();

	EMixingPhase CurrentPhase = EMixingPhase::AddAgent;
	bool bHasPowder = false; //Whether ingredients' powder has been added into the mixing bowl
	bool bHasStickyAgent = false; //Whether sticky agent has been added
	
	int32 CurrentMatchIndex = 0;
	float LastMatchTime = -1.f;
	ECraftingDragDirection TargetDirection = ECraftingDragDirection::None;
};
