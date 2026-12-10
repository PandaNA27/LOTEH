// Fill out your copyright notice in the Description page of Project Settings.


#include "StorageComponent.h"

UStorageComponent::UStorageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UStorageComponent::BeginPlay()
{
	Super::BeginPlay();
	
}

bool UStorageComponent::AddItem(FName ItemID, int32 Amount)
{
	//Check existing slot
	for (FStorageSlot& Slot : StorageSlots)
	{
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			int32 space = Slot.MaxStack - Slot.Quantity;

			int32 AddAmount = FMath::Min(space, Amount);

			Slot.Quantity += AddAmount;

			Amount -= AddAmount;

			if (Amount <= 0)
				return true;
		}
	}

	//Create new slot if still have item
	if (StorageSlots.Num() < MaxSlots)
	{
		FStorageSlot NewSlot;

		NewSlot.ItemID = ItemID;
		NewSlot.Quantity = Amount;
		StorageSlots.Add(NewSlot);

		return true;
	}

	return false;
}

bool UStorageComponent::RemoveItem(FName ItemID, int32 Amount)
{
	for (int32 i = 0; i < StorageSlots.Num(); i++)
	{
		FStorageSlot& Slot = StorageSlots[i];

		if (Slot.ItemID == ItemID)
		{
			if (Slot.Quantity >= Amount)
			{
				Slot.Quantity -= Amount;

				if (Slot.Quantity == 0)
				{
					StorageSlots.RemoveAt(i);
				}

				return true;
			}
		}
	}

	return false;
}

int32 UStorageComponent::GetItemQuantity(FName ItemID) const
{
	for (const FStorageSlot& Slot : StorageSlots)
	{
		if (Slot.ItemID == ItemID)
			return Slot.Quantity;
	}

	return 0;
}

TArray<FStorageSlot> UStorageComponent::GetStorageSlots() const
{
	return StorageSlots;
}
