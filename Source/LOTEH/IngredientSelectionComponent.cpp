// Fill out your copyright notice in the Description page of Project Settings.


#include "IngredientSelectionComponent.h"

UIngredientSelectionComponent::UIngredientSelectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UIngredientSelectionComponent::ToggleIngredient(FName IngredientID)
{
	if (PendingSelection.Contains(IngredientID))
	{
		PendingSelection.Remove(IngredientID);
		OnSelectionChanged.Broadcast();
		return true;
	}

	if (IsFull()) 
		return false;

	PendingSelection.Add(IngredientID);
	OnSelectionChanged.Broadcast();
	return true;
}

void UIngredientSelectionComponent::ConfirmSelection()
{
	ConfirmedIngredients = PendingSelection;
	OnSelectionConfirmed.Broadcast(ConfirmedIngredients);
}

void UIngredientSelectionComponent::DiscardSelection()
{
	PendingSelection.Empty();
	OnSelectionChanged.Broadcast();
}

