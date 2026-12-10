// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShopIngredientRegistrySubsystem.generated.h"

class ADrawerActor;

UCLASS()
class LOTEH_API UShopIngredientRegistrySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Ingredient Registry")
	void RegisterDrawer(FName IngredientID, ADrawerActor* Drawer);

	UFUNCTION(BlueprintCallable, Category = "Ingredient Registry")
	bool OpenDrawerForIngredient(FName IngredientID);

	UFUNCTION(BlueprintCallable, Category = "Ingredient Registry")
	void CloseCurrentDrawer();

	UFUNCTION(BlueprintPure, Category = "Ingredient Registry")
	TArray<FName> GetAllRegisteredIngredientIDs() const;

	UFUNCTION(BlueprintPure, Category = "Ingredient Registry")
	ADrawerActor* GetDrawerForIngredient(FName IngredientID) const;

private:
	UPROPERTY()
	TMap<FName, ADrawerActor*> RegisteredDrawers;

	UPROPERTY()
	ADrawerActor* CurrentlyOpenDrawer = nullptr;
};