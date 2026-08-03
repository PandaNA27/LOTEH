// Fill out your copyright notice in the Description page of Project Settings.


#include "GrindingState.h"

void UGrindingState::EnterState()
{
	GrindingProgress = 0.0f;

	UE_LOG(LogTemp,	Warning, TEXT("Grinding Started"));
}



void UGrindingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished)
		return;

	GrindingProgress += FMath::Abs(DragDelta.Y);

	if (GrindingProgress >= RequiredProgress)
	{
		FinishState();
	}
}

ECraftingStage UGrindingState::GetStage() const
{
	return ECraftingStage::Grinding;
}