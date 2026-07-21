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
	GrindProgress = FMath::Clamp(GrindProgress, 0.f, RequiredProgress);
	UE_LOG(LogTemp, Warning, TEXT("Grinding: %.2f / %.2f"), GrindProgress, RequiredProgress);

	if (IsFinished())
	{
		FinishState();
	}
}



bool UGrindingState::IsFinished() const
{
	return GrindProgress >= RequiredProgress;
}