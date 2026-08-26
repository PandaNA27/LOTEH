// Fill out your copyright notice in the Description page of Project Settings.


#include "IngredientSelectionComponent.h"
#include "PlayerInventoryComponent.h"
#include "TutorialManagerSubsystem.h"

UIngredientSelectionComponent::UIngredientSelectionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UIngredientSelectionComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		Inventory = Owner->FindComponentByClass<UPlayerInventoryComponent>();
	}

}
bool UIngredientSelectionComponent::ToggleIngredient(FName IngredientID)
{
	if (PendingSelection.Contains(IngredientID))
	{
		PendingSelection.Remove(IngredientID);
		PendingQuantities.Remove(IngredientID);
		OnSelectionChanged.Broadcast();
		return true;
	}

	if (IsFull()) 
		return false;

	if (Inventory && Inventory->GetItemQuantity(IngredientID) <= 0)
		return false;

	PendingSelection.Add(IngredientID);
	PendingQuantities.Add(IngredientID, 1);
	OnSelectionChanged.Broadcast();
	return true;
}

//void UIngredientSelectionComponent::ConfirmSelection()
//{
//	ConfirmedIngredients = PendingQuantities;
//
//	// Actually deduct the picked amounts from the player's inventory now that the selection is locked in for this craft.
//	if (Inventory)
//	{
//		for (const auto& Pair : ConfirmedIngredients)
//		{
//			Inventory->RemoveItem(Pair.Key, Pair.Value);
//		}
//	}
//
//	PendingSelection.Empty();
//	PendingQuantities.Empty();
//	OnSelectionConfirmed.Broadcast(ConfirmedIngredients);
//}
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
	const int32 CurrentQty = GetQuantity(IngredientID);

	if (CurrentQty >= MaxPerIngredient)
	{
		return false;
	}

	/*int32& Qty = PendingQuantities.FindOrAdd(IngredientID);

	if (Qty >= MaxPerIngredient)
		return false;*/

	// Never let the player select more than they actually own
	/*const int32 OwnedQty = Inventory ? Inventory->GetItemQuantity(IngredientID) : 0;
	if (Qty >= OwnedQty)
		return false;*/

	if (!PendingSelection.Contains(IngredientID))
	{
		if (IsFull())
		{
			return false;
		}

		PendingSelection.Add(IngredientID);
	}

	int32& Qty = PendingQuantities.FindOrAdd(IngredientID);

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

	if (AActor* Owner = GetOwner())
	{
		if (UGameInstance* GI = Owner->GetGameInstance())
		{
			if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
			{
				Tutorial->NotifyAction(FName("IngredientReturned"));
			}
		}
	}

	return true;
}

int32 UIngredientSelectionComponent::GetQuantity(FName IngredientID) const
{
	const int32* Qty = PendingQuantities.Find(IngredientID);
	return Qty ? *Qty : 0;
}

bool UIngredientSelectionComponent::ConfirmForCrafting()
{
	if (!Inventory)
		return false;

	// Make sure the player still actually owns enough of everything staged
	for (const auto& Pair : PendingQuantities)
	{
		if (Inventory->GetItemQuantity(Pair.Key) < Pair.Value)
			return false;
	}

	// Consume it - this is the "use it up to craft" step
	for (const auto& Pair : PendingQuantities)
	{
		Inventory->RemoveItem(Pair.Key, Pair.Value);
	}

	ConfirmedIngredientsWithQuantity = PendingQuantities;
	PendingSelection.Empty();
	PendingQuantities.Empty();

	return true;
}