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

int32 UPlayerInventoryComponent::GetAddableAmount(FName ItemID) const
{
	if (ItemID.IsNone())
	{
		return 0;
	}

	// Room left in the existing stacks of this item
	int32 Space = 0;
	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			Space += Slot.MaxStack - Slot.Quantity;
		}
	}

	// AddItem puts the rest into ONE new slot, so a free slot adds at most one stack
	if (InventorySlots.Num() < MaxSlots)
	{
		Space += FStorageSlot().MaxStack;
	}

	return Space;
}

bool UPlayerInventoryComponent::CanAddItem(FName ItemID, int32 Amount) const
{
	return Amount > 0 && GetAddableAmount(ItemID) >= Amount;
}

bool UPlayerInventoryComponent::AddItem(FName ItemID, int32 Amount)
{
	// A zero / negative amount must never create an empty slot
	if (ItemID.IsNone() || Amount <= 0)
	{
		return false;
	}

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
				OnInventoryChanged.Broadcast();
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
		OnInventoryChanged.Broadcast();
		return true;
	}

	return false;
}

bool UPlayerInventoryComponent::RemoveItem(FName ItemID, int32 Amount)
{
	if (Amount <= 0)
	{
		return false;
	}

	for (int32 i = 0; i < InventorySlots.Num(); i++)
	{
		FStorageSlot& Slot = InventorySlots[i];

		if (Slot.ItemID == ItemID)
		{
			if (Slot.Quantity >= Amount)
			{
				Slot.Quantity -= Amount;

				// An empty stack disappears, so the menu never lists an ingredient with 0
				if (Slot.Quantity <= 0)
				{
					InventorySlots.RemoveAt(i);
				}

				OnInventoryChanged.Broadcast();
				return true;
			}
		}
	}

	return false;
}

int32 UPlayerInventoryComponent::GetItemQuantity(FName ItemID) const
{
	// Sum every stack of this item
	int32 Total = 0;
	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID == ItemID)
		{
			Total += Slot.Quantity;
		}
	}

	return Total;
}

TArray<FStorageSlot> UPlayerInventoryComponent::GetInventorySlots() const
{
	TArray<FStorageSlot> Result;
	for (const FStorageSlot& Slot : InventorySlots)
	{
		if (Slot.ItemID != NAME_None && Slot.Quantity > 0)
		{
			Result.Add(Slot);
		}
	}
	return Result;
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
	OnInventoryChanged.Broadcast();
}