// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CraftingTableActor.generated.h"

class UCraftingComponent;
class UIngredientSelectionComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTableSessionStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTableSessionEnded);

UCLASS()
class LOTEH_API ACraftingTableActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	ACraftingTableActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* TableMesh;

	UPROPERTY()
	UCraftingComponent* Crafting = nullptr;

	UPROPERTY()
	UIngredientSelectionComponent* Selection = nullptr;

	bool bSessionActive = false;

	UFUNCTION()
	void HandleTablePhaseCompleted();

public:
	virtual void Interact_Implementation() override;

	UPROPERTY(BlueprintAssignable)
	FOnTableSessionStarted OnTableSessionStarted;

	UPROPERTY(BlueprintAssignable)
	FOnTableSessionEnded OnTableSessionEnded;

};
