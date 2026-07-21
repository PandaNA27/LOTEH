// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingState.h"

void UCraftingState::EnterState()
{
}


void UCraftingState::ExitState()
{
}



void UCraftingState::UpdateState(float DeltaTime)
{
}

bool UCraftingState::IsFinished() const
{
	return false;
}

void UCraftingState::FinishState()
{
}

void UCraftingState::SetOwnerComponent(UCraftingComponent* Owner)
{
	CraftingOwner = Owner;
}