// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CraftingFixtureActor.h"
#include "IngredientPileActor.generated.h"

class UStaticMeshComponent;
class UCraftingComponent;

UCLASS()
class LOTEH_API AIngredientPileActor : public ACraftingFixtureActor
{
	GENERATED_BODY()

public:
	AIngredientPileActor();

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ingredient")
	UStaticMeshComponent* PileMesh;

	UPROPERTY(BlueprintReadOnly, Category = "Ingredient")
	FName IngredientID;

	UPROPERTY(BlueprintReadOnly, Category = "Ingredient")
	int32 Quantity = 0;

public:
	UFUNCTION(BlueprintCallable, Category = "Ingredient")
	void SetupIngredient(FName NewIngredientID, UStaticMesh* NewMesh, int32 NewQuantity);

	UFUNCTION(BlueprintPure, Category = "Ingredient")
	int32 GetQuantity() const { return Quantity; }

	UFUNCTION(BlueprintPure, Category = "Ingredient")
	FName GetIngredientID() const { return IngredientID; }

	virtual void StartInteraction_Implementation() override;
	virtual void StopInteraction_Implementation() override;
	virtual void UpdateInteraction_Implementation(FVector2D DragDelta) override;
};