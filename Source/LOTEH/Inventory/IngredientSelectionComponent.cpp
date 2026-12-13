// Fill out your copyright notice in the Description page of Project Settings.


#include "IngredientSelectionComponent.h"
#include "PillRecipeData.h"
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

void UIngredientSelectionComponent::ConfirmSelection()
{
	CommitPendingToInventory();
	ConfirmedIngredients = GetSlotIngredients();
	OnSelectionConfirmed.Broadcast(ConfirmedIngredients);
	OnSelectionChanged.Broadcast();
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
	//new type of item needs a free type slot
	if (CurrentQty <= 0 && IsFull())
	{
		return false;
	}
	int32& Qty = PendingQuantities.FindOrAdd(IngredientID);
	Qty++;
	if (Qty == 0)
	{
		PendingQuantities.Remove(IngredientID);
		PendingSelection.Remove(IngredientID);
	}
	else
	{
		PendingSelection.AddUnique(IngredientID);
	}

	OnSelectionChanged.Broadcast();
	return true;
}

bool UIngredientSelectionComponent::RemoveQuantity(FName IngredientID)
{
	if (GetQuantity(IngredientID) <= 0)
	{
		return false;
	}

	int32& Qty = PendingQuantities.FindOrAdd(IngredientID);
	Qty--;

	if (Qty == 0)
	{
		PendingQuantities.Remove(IngredientID);
		PendingSelection.Remove(IngredientID);
	}
	else
	{
		PendingSelection.AddUnique(IngredientID);
	}

	OnSelectionChanged.Broadcast();

	return true;
}

int32 UIngredientSelectionComponent::GetQuantity(FName IngredientID) const
{
	/*const int32* Qty = PendingQuantities.Find(IngredientID);
	return Qty ? *Qty : 0;*/

	// Total shown in the slot: carried + pending
	const int32 Carried = Inventory ? Inventory->GetItemQuantity(IngredientID) : 0;
	return FMath::Max(0, Carried + GetPendingQuantity(IngredientID));
}

bool UIngredientSelectionComponent::ConfirmForCrafting()
{
	if (!Inventory)
		return false;

	// Tutorial gate: refuse to start crafting with the wrong ingredients
	if (RequiredRecipe && !DoesSelectionMatchRecipe(RequiredRecipe))
	{
		OnConfirmRejected.Broadcast();
		return false;
	}

	// Commit anything not yet committed
	CommitPendingToInventory();

	// Snapshot: everything in the inventory is this batch
	const TMap<FName, int32> Batch = Inventory->GetInventoryAsMap();
	if (Batch.Num() == 0)
	{
		return false;   // No ingredients, cannot start crafting
	}

	ConfirmedIngredientsWithQuantity = Batch;
	ConfirmedIngredients.Reset();
	Batch.GetKeys(ConfirmedIngredients);

	// Ingredients go into the furnace, inventory is emptied
	Inventory->ClearInventory();
	OnSelectionChanged.Broadcast();
	return true;
}

int32 UIngredientSelectionComponent::GetPendingQuantity(FName IngredientID) const
{
	const int32* Qty = PendingQuantities.Find(IngredientID);
	return Qty ? *Qty : 0;
}


bool UIngredientSelectionComponent::IsTypeInUse(FName IngredientID) const
{
	return GetQuantity(IngredientID) > 0;
}

TArray<FName> UIngredientSelectionComponent::GetSlotIngredients() const
{
	TArray<FName> Result;

	// Carried items first, so slot positions stay stable
	if (Inventory)
	{
		for (const FStorageSlot& Slot : Inventory->GetInventorySlots())
		{
			if (Slot.ItemID != NAME_None && GetQuantity(Slot.ItemID) > 0)
			{
				Result.AddUnique(Slot.ItemID);
			}
		}
	}

	// Then new types picked this visit
	for (const FName& ID : PendingSelection)
	{
		if (GetQuantity(ID) > 0)
		{
			Result.AddUnique(ID);
		}
	}

	return Result;
}

bool UIngredientSelectionComponent::IsFull() const
{
	return GetSlotIngredients().Num() >= MaxSelectable;
}

void UIngredientSelectionComponent::ClearAll()
{
	// Clear button: wipes everything carried AND everything pending
	if (Inventory)
	{
		Inventory->ClearInventory();
	}

	PendingSelection.Empty();
	PendingQuantities.Empty();
	OnSelectionChanged.Broadcast();
}


void UIngredientSelectionComponent::ClearConfirmedCraftingIngredients()
{
	ConfirmedIngredientsWithQuantity.Empty();
	ConfirmedIngredients.Empty();
}

bool UIngredientSelectionComponent::DoesSelectionMatchRecipe(const UPillRecipeData* Recipe) const
{
	if (!Recipe || !Inventory)
		return false;

	// The final batch = what is already in the inventory + the pending change
	TMap<FName, int32> Batch = Inventory->GetInventoryAsMap();
	for (const TPair<FName, int32>& Pair : PendingQuantities)
	{
		Batch.FindOrAdd(Pair.Key) += Pair.Value;
	}
	// Remove entries that ended at 0 or less
	for (auto It = Batch.CreateIterator(); It; ++It)
	{
		if (It.Value() <= 0) It.RemoveCurrent();
	}

	// Must contain the same ingredient types as the recipe
	if (Batch.Num() != Recipe->Requirements.Num())
		return false;

	// Each type must have exactly the required quantity
	for (const FPillRecipeRequirement& Req : Recipe->Requirements)
	{
		const int32* Have = Batch.Find(Req.IngredientID);
		if (!Have || *Have != Req.RequiredQuantity)
			return false;
	}
	return true;
}

bool UIngredientSelectionComponent::CheckRequiredRecipe()
{
	// RequiredRecipe = null, not tutorial stage
	if (RequiredRecipe == nullptr)
	{
		return true;
	}

	if (DoesSelectionMatchRecipe(RequiredRecipe) == false)
	{
		OnConfirmRejected.Broadcast();
		return false;
	}

	return true;
}

void UIngredientSelectionComponent::CommitPendingToInventory()
{
	if (!Inventory)
	{
		return;
	}

	// Pending is a change relative to the inventory, can be + or -
	for (const TPair<FName, int32>& Pair : PendingQuantities)
	{
		if (Pair.Value > 0)
		{
			Inventory->AddItem(Pair.Key, Pair.Value);
		}
		else if (Pair.Value < 0)
		{
			Inventory->RemoveItem(Pair.Key, -Pair.Value);
		}
	}
	PendingSelection.Empty();
	PendingQuantities.Empty();
}