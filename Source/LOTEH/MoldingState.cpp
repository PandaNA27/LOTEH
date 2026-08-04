// Fill out your copyright notice in the Description page of Project Settings.


#include "MoldingState.h"

void UMoldingState::EnterState()
{
	Super::EnterState();
	CurrentPhase = EMoldingPhase::RollDough;
	PressingProgress = 0.0f;
}

void UMoldingState::RollDough() 
{ 
	if (CurrentPhase == EMoldingPhase::RollDough)   
		CurrentPhase = EMoldingPhase::PlaceInMold; 
}

void UMoldingState::PlaceInMold() 
{ 
	if (CurrentPhase == EMoldingPhase::PlaceInMold) 
		CurrentPhase = EMoldingPhase::CloseLid; 
}

void UMoldingState::CloseLid() 
{ 
	if (CurrentPhase == EMoldingPhase::CloseLid)   
		CurrentPhase = EMoldingPhase::Pressing; 
}

void UMoldingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished || CurrentPhase != EMoldingPhase::Pressing)
		return;

	PressingProgress += FMath::Abs(DragDelta.Y);
	if (PressingProgress >= RequiredProgress)
	{
		CurrentPhase = EMoldingPhase::Completed;
		FinishState();
	}
}

ECraftingStage UMoldingState::GetStage() const
{
	return ECraftingStage::Molding;
}
