// Fill out your copyright notice in the Description page of Project Settings.


#include "MixingState.h"
#include "CraftingComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

void UMixingState::EnterState()
{
	Super::EnterState();

	CurrentPhase = EMixingPhase::AddAgent;
	bHasPowder = CraftingOwner ? CraftingOwner->IsPowderReady() : false;
	bHasStickyAgent = false;
	CurrentMatchIndex = 0;
	LastMatchTime = -1.f;
	TargetDirection = ECraftingDragDirection::None;
	ResetStirTracking();
	bWaitingForNextArrow = false;
}

//void UMixingState::UpdateInteraction(const FVector2D& DragDelta)
//{
//
//	if (bFinished || CurrentPhase != EMixingPhase::DirectionMatch || bWaitingForNextArrow)
//		return;
//	const float MinMag = (CraftingOwner && CraftingOwner->GetTuningData())? CraftingOwner->GetTuningData()->MixingMinDragMagnitude : 0.5f;
//
//	if (DragDelta.Size() < MinMag)
//		return;
//
//	const ECraftingDragDirection Input = GetDominantDirection(DragDelta);
//
//	//Invalid move
//	if (Input == ECraftingDragDirection::None || Input != TargetDirection) 
//		return;
//
//	const int32 Required = GetRequiredDirectionMatches();
//	const UWorld* World = CraftingOwner ? CraftingOwner->GetWorld() : nullptr;
//	const float Now = World ? World->GetTimeSeconds() : 0.f;
//	const float Cooldown = (CraftingOwner && CraftingOwner->GetTuningData())
//		? CraftingOwner->GetTuningData()->MixingStirCooldown : 0.4f;
//
//	if (LastMatchTime >= 0.f && (Now - LastMatchTime) < Cooldown)
//		return;
//	LastMatchTime = Now;
//	++CurrentMatchIndex;
//
//	UE_LOG(LogTemp, Warning, TEXT("Correct stir! Index=%d / %d"), CurrentMatchIndex, Required);
//	OnDirectionMatched.Broadcast(CurrentMatchIndex);
//
//	if (CurrentMatchIndex >= Required)
//	{
//		CurrentPhase = EMixingPhase::Completed;
//		FinishState();
//	}
//	else
//	{
//		GenerateNextDirection();
//	}
//	/*if (++CurrentMatchIndex >= Required)
//	{
//		CurrentPhase = EMixingPhase::Completed;
//		FinishState();
//	}
//	else
//	{
//		GenerateNextDirection();
//	}*/
//}

void UMixingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished || CurrentPhase != EMixingPhase::DirectionMatch || bWaitingForNextArrow)
		return;

	const UCraftingTuningData* Tuning = CraftingOwner ? CraftingOwner->GetTuningData() : nullptr;
	const float MinStroke = Tuning ? Tuning->MixingMinStrokeDistance : 8.f;
	const float TurnTolerance = Tuning ? Tuning->MixingTurnTolerance : 2.f;
	const int32 Cycles = Tuning ? Tuning->MixingCyclesPerArrow : 3;

	// Only movement along the target axis counts
	const bool bVertical = (TargetDirection == ECraftingDragDirection::Up || TargetDirection == ECraftingDragDirection::Down);
	const float AxisDelta = bVertical ? DragDelta.Y : DragDelta.X;
	const float CrossDelta = bVertical ? DragDelta.X : DragDelta.Y;

	if (FMath::IsNearlyZero(AxisDelta) || FMath::Abs(AxisDelta) <= FMath::Abs(CrossDelta))
		return;

	StirPos += AxisDelta;

	if (StirDir == 0.f)
	{
		StirDir = FMath::Sign(AxisDelta);
		StirExtreme = StirPos;
		StirLastTurn = StirPos - AxisDelta;
		bLegCounted = false;
	}
	else
	{
		const bool bFurther = (StirDir > 0.f) ? (StirPos > StirExtreme) : (StirPos < StirExtreme);
		if (bFurther)
		{
			StirExtreme = StirPos;
		}
		else if (FMath::Abs(StirExtreme - StirPos) > TurnTolerance)
		{
			// Turned around: a new leg starts from the old extreme
			StirLastTurn = StirExtreme;
			StirExtreme = StirPos;
			StirDir = -StirDir;
			bLegCounted = false;
		}
	}

	// One leg counts as soon as it is long enough (there = 1 leg, back = 1 leg)
	if (!bLegCounted && FMath::Abs(StirExtreme - StirLastTurn) >= MinStroke)
	{
		bLegCounted = true;
		++StrokesThisArrow;
		UE_LOG(LogTemp, Warning, TEXT("Stir leg %d / %d"), StrokesThisArrow, Cycles * 2); // TEMP, remove later
		OnProgressChanged.Broadcast(GetMixingProgress());

		if (StrokesThisArrow >= Cycles * 2)
		{
			CompleteArrow();
		}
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
	/*static const ECraftingDragDirection Choices[] =
	{
		ECraftingDragDirection::Up, 
		ECraftingDragDirection::Down,
		ECraftingDragDirection::Left, 
		ECraftingDragDirection::Right
	};
	TargetDirection = Choices[FMath::RandRange(0, 3)];*/

	// Two arrows only: vertical or horizontal
	TargetDirection = FMath::RandBool() ? ECraftingDragDirection::Up : ECraftingDragDirection::Right;
	ResetStirTracking();
	UE_LOG(LogTemp, Warning, TEXT("New target direction = %d"), (int32)TargetDirection);
	OnDirectionChanged.Broadcast(TargetDirection);
}

ECraftingStage UMixingState::GetStage() const
{
	return ECraftingStage::Mixing;
}

void UMixingState::ExitState()
{
	Super::ExitState();
	bWaitingForNextArrow = false;
	if (CraftingOwner && CraftingOwner->GetWorld())
	{
		CraftingOwner->GetWorld()->GetTimerManager().ClearTimer(ArrowDelayHandle);
	}
}

void UMixingState::ResetStirTracking()
{
	StirPos = 0.f;
	StirExtreme = 0.f;
	StirLastTurn = 0.f;
	StirDir = 0.f;
	bLegCounted = false;
	StrokesThisArrow = 0;
}

void UMixingState::CompleteArrow()
{
	++CurrentMatchIndex;
	bWaitingForNextArrow = true;

	OnDirectionMatched.Broadcast(CurrentMatchIndex);
	OnArrowCompleted.Broadcast(CurrentMatchIndex);

	ResetStirTracking();
	OnProgressChanged.Broadcast(GetMixingProgress());

	const UCraftingTuningData* Tuning = CraftingOwner ? CraftingOwner->GetTuningData() : nullptr;
	const bool bLast = CurrentMatchIndex >= GetRequiredDirectionMatches();
	const float Delay = Tuning ? (bLast ? Tuning->MixingFinishDelay : Tuning->MixingArrowDelay) : 1.5f;

	UWorld* World = CraftingOwner ? CraftingOwner->GetWorld() : nullptr;
	if (World && Delay > 0.f)
	{
		World->GetTimerManager().SetTimer(ArrowDelayHandle, this, &UMixingState::AfterArrowDelay, Delay, false);
	}
	else
	{
		AfterArrowDelay();
	}
}

void UMixingState::AfterArrowDelay()
{
	bWaitingForNextArrow = false;

	if (CurrentMatchIndex >= GetRequiredDirectionMatches())
	{
		CurrentPhase = EMixingPhase::Completed;
		FinishState();
	}
	else
	{
		GenerateNextDirection();
	}
}

float UMixingState::GetMixingProgress() const
{
	if (CurrentPhase == EMixingPhase::AddAgent)
		return 0.f;

	const UCraftingTuningData* Tuning = CraftingOwner ? CraftingOwner->GetTuningData() : nullptr;
	const int32 Legs = FMath::Max(1, 2 * (Tuning ? Tuning->MixingCyclesPerArrow : 3));
	const int32 Required = FMath::Max(1, GetRequiredDirectionMatches());
	const float Within = bWaitingForNextArrow ? 0.f : (float)StrokesThisArrow / (float)Legs;

	return FMath::Clamp(((float)CurrentMatchIndex + Within) / (float)Required, 0.f, 1.f);
}