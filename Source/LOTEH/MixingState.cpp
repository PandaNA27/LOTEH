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
	LastMatchTime = -1.f;
	TargetDirection = ECraftingDragDirection::None;
}

void UMixingState::UpdateInteraction(const FVector2D& DragDelta)
{
	//UE_LOG(LogTemp, Warning, TEXT("Stir: Phase=%d  Delta=%s"), (int32)CurrentPhase, *DragDelta.ToString());

	if (bFinished || CurrentPhase != EMixingPhase::DirectionMatch)
		return;
	const float MinMag = (CraftingOwner && CraftingOwner->GetTuningData())? CraftingOwner->GetTuningData()->MixingMinDragMagnitude : 0.5f;

	if (DragDelta.Size() < MinMag)
		return;

	const ECraftingDragDirection Input = GetDominantDirection(DragDelta);

	//Invalid move
	if (Input == ECraftingDragDirection::None || Input != TargetDirection) 
		return;

	const int32 Required = GetRequiredDirectionMatches();
	const UWorld* World = CraftingOwner ? CraftingOwner->GetWorld() : nullptr;
	const float Now = World ? World->GetTimeSeconds() : 0.f;
	const float Cooldown = (CraftingOwner && CraftingOwner->GetTuningData())
		? CraftingOwner->GetTuningData()->MixingStirCooldown : 0.4f;

	if (LastMatchTime >= 0.f && (Now - LastMatchTime) < Cooldown)
		return;
	LastMatchTime = Now;
	++CurrentMatchIndex;

	UE_LOG(LogTemp, Warning, TEXT("Correct stir! Index=%d / %d"), CurrentMatchIndex, Required);
	OnDirectionMatched.Broadcast(CurrentMatchIndex);

	if (CurrentMatchIndex >= Required)
	{
		CurrentPhase = EMixingPhase::Completed;
		FinishState();
	}
	else
	{
		GenerateNextDirection();
	}
	/*if (++CurrentMatchIndex >= Required)
	{
		CurrentPhase = EMixingPhase::Completed;
		FinishState();
	}
	else
	{
		GenerateNextDirection();
	}*/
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
	UE_LOG(LogTemp, Warning, TEXT("New target direction = %d"), (int32)TargetDirection);
	OnDirectionChanged.Broadcast(TargetDirection);
}

ECraftingStage UMixingState::GetStage() const
{
	return ECraftingStage::Mixing;
}
