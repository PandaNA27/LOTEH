// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingState.h"
#include "CraftingComponent.h"

void UCraftingState::EnterState()
{
	bFinished = false;
}

void UCraftingState::ExitState() {}
void UCraftingState::UpdateState(float DeltaTime) {}
void UCraftingState::StartInteraction() {}
void UCraftingState::StopInteraction() {}
void UCraftingState::UpdateInteraction(const FVector2D& DragDelta) {}
void UCraftingState::PerformPrimaryAction() {}

bool UCraftingState::IsFinished() const
{
	return bFinished;
}

ECraftingDragDirection UCraftingState::GetDominantDirection(const FVector2D& Delta)
{
	if (Delta.SizeSquared() < KINDA_SMALL_NUMBER)
		return ECraftingDragDirection::None;

	if (FMath::Abs(Delta.X) > FMath::Abs(Delta.Y))
		return Delta.X > 0 ? ECraftingDragDirection::Right : ECraftingDragDirection::Left;

	return Delta.Y > 0 ? ECraftingDragDirection::Down : ECraftingDragDirection::Up;
}

void UCraftingState::SetOwnerComponent(UCraftingComponent* Owner)
{
	CraftingOwner = Owner;
}

void UCraftingState::FinishState()
{
	if (bFinished)
		return;

	bFinished = true;
	OnStateFinished.Broadcast();
}