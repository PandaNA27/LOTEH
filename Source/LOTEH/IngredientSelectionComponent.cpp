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
	PendingSelection.Empty();
	PendingQuantities.Empty();
	OnSelectionConfirmed.Broadcast(ConfirmedIngredients);
}

void UIngredientSelectionComponent::DiscardSelection()
{
	PendingSelection.Empty();
	PendingQuantities.Empty();
	OnSelectionChanged.Broadcast();
}

bool UIngredientSelectionComponent::AddQuantity(FName IngredientID)
{
	int32& Qty = PendingQuantities.FindOrAdd(IngredientID);

	if (Qty >= MaxPerIngredient)
	{
		return false;
	}

	if (!PendingSelection.Contains(IngredientID))
	{
		if (IsFull())
		{
			return false;
		}

		PendingSelection.Add(IngredientID);
	}

	Qty++;
	OnSelectionChanged.Broadcast();
	return true;
}

bool UIngredientSelectionComponent::RemoveQuantity(FName IngredientID)
{
	int32* Qty = PendingQuantities.Find(IngredientID);
	if (!Qty || *Qty <= 0)
	{
		return false;
	}

	(*Qty)--;

	if (*Qty <= 0)
	{
		PendingSelection.Remove(IngredientID);
		PendingQuantities.Remove(IngredientID);
	}

	OnSelectionChanged.Broadcast();
	return true;
}

int32 UIngredientSelectionComponent::GetQuantity(FName IngredientID) const
{
	const int32* Qty = PendingQuantities.Find(IngredientID);
	return Qty ? *Qty : 0;
}