// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerInventoryComponent.h"

// Sets default values for this component's properties
UPlayerInventoryComponent::UPlayerInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}


// Called when the game starts
void UPlayerInventoryComponent::BeginPlay()
{
	Super::BeginPlay();	
}


// Called every frame
void UPlayerInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

bool UPlayerInventoryComponent::CanAddItem(FName ItemID, int32 Amount) const
{
	if (ItemID.IsNone() || Amount <= 0)
	{
		return false;
	}

	// First fill the existing stacks
	int32 Remaining = Amount;
	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			Remaining -= (Slot.MaxStack - Slot.Quantity);
			if (Remaining <= 0)
			{
				return true;
			}
		}
	}

	// The rest needs one free slot (AddItem puts the rest into a single new slot)
	return InventorySlots.Num() < MaxSlots;
}

bool UPlayerInventoryComponent::AddItem(FName ItemID, int32 Amount)
{
	for (FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			int32 space = Slot.MaxStack - Slot.Quantity;
			int32 AddAmount = FMath::Min(space, Amount);

			Slot.Quantity += AddAmount;
			Amount -= AddAmount;

			if (Amount <= 0)
			{
				return true;
			}
		}
	}

	if (InventorySlots.Num() < MaxSlots)
	{
		FStorageSlot NewSlot;
		NewSlot.ItemID = ItemID;
		NewSlot.Quantity = Amount;
		InventorySlots.Add(NewSlot);
		return true;
	}

	return false;
}

bool UPlayerInventoryComponent::RemoveItem(FName ItemID, int32 Amount)
{
	for (int32 i = 0; i < InventorySlots.Num(); i++)
	{
		FStorageSlot& Slot = InventorySlots[i];

		if (Slot.ItemID == ItemID)
		{
			if (Slot.Quantity >= Amount)
			{
				Slot.Quantity -= Amount;

				if (Slot.Quantity == 0)
				{
					InventorySlots.RemoveAt(i);
				}

				return true;
			}
		}
	}

	return false;
}

int32 UPlayerInventoryComponent::GetItemQuantity(FName ItemID) const
{
	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID == ItemID)
		{
			return Slot.Quantity;
		}
	}

	return 0;
}

TArray<FStorageSlot> UPlayerInventoryComponent::GetInventorySlots() const
{
	return InventorySlots;
}

TMap<FName, int32> UPlayerInventoryComponent::GetInventoryAsMap() const
{
	TMap<FName, int32> Result;

	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID != NAME_None && Slot.Quantity > 0)
		{
			Result.Add(Slot.ItemID, Slot.Quantity);
		}
	}

	return Result;
}

void UPlayerInventoryComponent::ClearInventory()
{
	InventorySlots.Empty();
}