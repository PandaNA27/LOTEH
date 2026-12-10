// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "CraftingState.h"
#include "Engine/EngineTypes.h"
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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMixingArrowCompleted, int32, ArrowIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMixingProgressChanged, float, Progress);

UCLASS()
class LOTEH_API UMixingState : public UCraftingState
{
	GENERATED_BODY()
	
public:
	virtual void EnterState() override;
	virtual void UpdateInteraction(const FVector2D& DragDelta) override;
	virtual ECraftingStage GetStage() const override;
	virtual void ExitState() override;

	UFUNCTION(BlueprintPure)
	float GetMixingProgress() const;

	UFUNCTION(BlueprintPure)
	bool IsWaitingForNextArrow() const { return bWaitingForNextArrow; }

	UPROPERTY(BlueprintAssignable)
	FOnMixingArrowCompleted OnArrowCompleted;

	UPROPERTY(BlueprintAssignable)
	FOnMixingProgressChanged OnProgressChanged;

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

	void ResetStirTracking();
	void CompleteArrow();
	void AfterArrowDelay();

	float StirPos = 0.f;
	float StirExtreme = 0.f;
	float StirLastTurn = 0.f;
	float StirDir = 0.f;
	bool bLegCounted = false;
	int32 StrokesThisArrow = 0;
	bool bWaitingForNextArrow = false;
	FTimerHandle ArrowDelayHandle;

	EMixingPhase CurrentPhase = EMixingPhase::AddAgent;
	bool bHasPowder = false; //Whether ingredients' powder has been added into the mixing bowl
	bool bHasStickyAgent = false; //Whether sticky agent has been added
	
	int32 CurrentMatchIndex = 0;
	float LastMatchTime = -1.f;
	ECraftingDragDirection TargetDirection = ECraftingDragDirection::None;
};
