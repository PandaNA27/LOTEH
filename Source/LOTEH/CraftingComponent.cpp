// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingComponent.h"
#include "GrindingState.h"

UCraftingComponent::UCraftingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	CurrentStage = ECraftingStage::None;
}

void UCraftingComponent::BeginPlay()
{
	Super::BeginPlay();
	
}

void UCraftingComponent::StartCrafting(TArray<FName> Ingredients)
{
	CurrentIngredients = Ingredients;

	ChangeStage(ECraftingStage::Grinding);
}

void UCraftingComponent::ChangeStage(ECraftingStage NewStage)
{
	CurrentStage = NewStage;

	switch (CurrentStage)
	{
	case ECraftingStage::None:
		break;
	case ECraftingStage::Grinding:
		if (!GrindingState)
		{
			GrindingState = NewObject<UGrindingState>(this);
			GrindingState->SetOwnerComponent(this);
		}
		GrindingState->EnterState();
		break;
	case ECraftingStage::Mixing:
		break;
	case ECraftingStage::Molding:
		break;
	case ECraftingStage::Furnace:
		break;
	case ECraftingStage::Completed:
		break;
	default:
		break;
	}
}

ECraftingStage UCraftingComponent::GetCurrentStage() const
{
	return CurrentStage;
}

void UCraftingComponent::StartGrinding()
{
	ChangeStage(ECraftingStage::Grinding);
}

void UCraftingComponent::AddGrindingProgress(float Amount)
{
	if (GrindingState)
	{
		GrindingState->AddGrindingProgress(Amount);
	}
}
