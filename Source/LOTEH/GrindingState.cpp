// Fill out your copyright notice in the Description page of Project Settings.


#include "GrindingState.h"

void UGrindingState::EnterState()
{
	GrindProgress = 0.0f;

	UE_LOG(LogTemp,	Warning, TEXT("Grinding Started"));
}



void UGrindingState::UpdateState(float DeltaTime)
{
}



void UGrindingState::AddGrindingProgress(float Amount)
{
	GrindProgress += Amount;

	if (GrindProgress > 100.f)
	{
		GrindProgress = 100.f;
	}

	UE_LOG(LogTemp,	Warning, TEXT("Grinding %f"), GrindProgress);
}



bool UGrindingState::IsFinished() const
{
	return GrindProgress >= 100.f;
}