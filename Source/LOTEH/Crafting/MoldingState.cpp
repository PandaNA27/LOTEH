// Fill out your copyright notice in the Description page of Project Settings.


#include "MoldingState.h"
#include "CraftingComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"

void UMoldingState::EnterState()
{
	Super::EnterState();

	CurrentPhase = EMoldingPhase::PlaceInMold;
	MoldingProgress = 0.0f;
}


void UMoldingState::PlaceInMold()
{
	if (CurrentPhase == EMoldingPhase::PlaceInMold)
		CurrentPhase = EMoldingPhase::CloseLid;
}

void UMoldingState::CloseLid()
{
	if (CurrentPhase == EMoldingPhase::CloseLid)
		CurrentPhase = EMoldingPhase::MoldDough;

}

void UMoldingState::UpdateInteraction(const FVector2D& DragDelta)
{
	/*if (bFinished || CurrentPhase != EMoldingPhase::MoldDough)
		return;

	MoldingProgress += FMath::Abs(DragDelta.Y);

	const float Required = (CraftingOwner && CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->MoldingRequiredProgress : 100.f;

	if (MoldingProgress >= Required)
	{
		CurrentPhase = EMoldingPhase::Completed;
		OnMoldingRolled.Broadcast();

		const float Delay = (CraftingOwner && CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->MoldingFinishDelay : 3.f;
		UWorld* World = CraftingOwner ? CraftingOwner->GetWorld() : nullptr;
		if (World && Delay > 0.f)
		{
			World->GetTimerManager().SetTimer(FinishDelayHandle, this, &UMoldingState::AfterRollDelay, Delay, false);
		}
		else
		{
			FinishState();
		}
	}*/
}

ECraftingStage UMoldingState::GetStage() const
{
	return ECraftingStage::Molding;
}

float UMoldingState::GetMoldingProgressPercent() const
{
	const float Required = (CraftingOwner && CraftingOwner->GetTuningData())
		? CraftingOwner->GetTuningData()->MoldingRequiredProgress : 100.f;
	return Required > 0.f ? FMath::Clamp(MoldingProgress / Required, 0.f, 1.f) : 0.f;
}

void UMoldingState::AfterRollDelay()
{
	FinishState();
}

void UMoldingState::ExitState()
{
	Super::ExitState();
	if (CraftingOwner && CraftingOwner->GetWorld())
	{
		CraftingOwner->GetWorld()->GetTimerManager().ClearTimer(FinishDelayHandle);
	}
}

void UMoldingState::AddRollProgress(float Amount)
{
	if (bFinished || CurrentPhase != EMoldingPhase::MoldDough || Amount <= 0.f)
		return;

	MoldingProgress += Amount;

	const float Required = (CraftingOwner && CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->MoldingRequiredProgress : 100.f;

	if (MoldingProgress >= Required)
	{
		CurrentPhase = EMoldingPhase::Completed;
		OnMoldingRolled.Broadcast();

		const float Delay = (CraftingOwner && CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->MoldingFinishDelay : 3.f;
		UWorld* World = CraftingOwner ? CraftingOwner->GetWorld() : nullptr;
		if (World && Delay > 0.f)
		{
			World->GetTimerManager().SetTimer(FinishDelayHandle, this, &UMoldingState::AfterRollDelay, Delay, false);
		}
		else
		{
			FinishState();
		}
	}
}