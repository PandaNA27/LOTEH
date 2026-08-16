// Fill out your copyright notice in the Description page of Project Settings.


#include "MixingState.h"
#include "CraftingComponent.h"

void UMixingState::EnterState()
{
	Super::EnterState();

	CurrentPhase = EMixingPhase::AddAgent;
	bHasPowder = CraftingOwner ? CraftingOwner->IsPowderReady() : false;
	bHasStickyAgent = false;
	CurrentMatchIndex = 0;
	TargetDirection = ECraftingDragDirection::None;
}

void UMixingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished || CurrentPhase != EMixingPhase::DirectionMatch)
		return;

	const ECraftingDragDirection Input = GetDominantDirection(DragDelta);

	//Invalid move
	if (Input == ECraftingDragDirection::None || Input != TargetDirection) 
		return;

	const int32 Required = GetRequiredDirectionMatches();

	if (++CurrentMatchIndex >= Required)
	{
		CurrentPhase = EMixingPhase::Completed;
		FinishState();
	}
	else
	{
		GenerateNextDirection();
	}
}

void UMixingState::AddStickyAgent()
{
	if (CurrentPhase != EMixingPhase::AddAgent)
		return;

	bHasStickyAgent = true;

	CurrentPhase = EMixingPhase::DirectionMatch;
	GenerateNextDirection();
}

int32 UMixingState::GetRequiredDirectionMatches() const
{
	return (CraftingOwner && CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->MixingRequiredDirectionMatches : 3;
}

void UMixingState::GenerateNextDirection()
{
	static const ECraftingDragDirection Choices[] =
	{
		ECraftingDragDirection::Up, 
		ECraftingDragDirection::Down,
		ECraftingDragDirection::Left, 
		ECraftingDragDirection::Right
	};
	TargetDirection = Choices[FMath::RandRange(0, 3)];
	OnDirectionChanged.Broadcast(TargetDirection);
}

ECraftingStage UMixingState::GetStage() const
{
	return ECraftingStage::Mixing;
}
