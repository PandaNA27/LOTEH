// Fill out your copyright notice in the Description page of Project Settings.


#include "ShopIngredientRegistrySubsystem.h"
#include "DrawerActor.h"

void UShopIngredientRegistrySubsystem::RegisterDrawer(FName IngredientID, ADrawerActor* Drawer)
{
	if (IngredientID == NAME_None || !Drawer)
		return;

	RegisteredDrawers.Add(IngredientID, Drawer);
}

bool UShopIngredientRegistrySubsystem::OpenDrawerForIngredient(FName IngredientID)
{
	ADrawerActor** Found = RegisteredDrawers.Find(IngredientID);
	if (!Found || !*Found)
		return false;

	ADrawerActor* TargetDrawer = *Found;

	if (TargetDrawer == CurrentlyOpenDrawer)
		return true;

	if (CurrentlyOpenDrawer)
		CurrentlyOpenDrawer->CloseDrawer();

	TargetDrawer->OpenDrawer();
	CurrentlyOpenDrawer = TargetDrawer;
	return true;
}

void UShopIngredientRegistrySubsystem::CloseCurrentDrawer()
{
	if (CurrentlyOpenDrawer)
	{
		CurrentlyOpenDrawer->CloseDrawer();
		CurrentlyOpenDrawer = nullptr;
	}
}

TArray<FName> UShopIngredientRegistrySubsystem::GetAllRegisteredIngredientIDs() const
{
	TArray<FName> Keys;
	RegisteredDrawers.GetKeys(Keys);
	return Keys;
}

ADrawerActor* UShopIngredientRegistrySubsystem::GetDrawerForIngredient(FName IngredientID) const
{
	ADrawerActor* const* Found = RegisteredDrawers.Find(IngredientID);
	return Found ? *Found : nullptr;
}

