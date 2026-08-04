// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CraftingStage.h"
#include "CraftingFixtureActor.generated.h"

class UCraftingComponent;
class UStaticMeshComponent;

UCLASS()
class LOTEH_API ACraftingFixtureActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:
	ACraftingFixtureActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Crafting Fixture")
	ECraftingStage AssociatedStage = ECraftingStage::None;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* FixtureMesh;

	UPROPERTY()
	UCraftingComponent* Crafting = nullptr;

public:	
	virtual void Interact_Implementation() override {};
	virtual void StartInteraction_Implementation() override;
	virtual void StopInteraction_Implementation() override;
	virtual void UpdateInteraction_Implementation(FVector2D DragDelta) override;

	UFUNCTION(BlueprintImplementableEvent) 
	void OnDragUpdated(FVector2D DragDelta);

};
