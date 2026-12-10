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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crafting Fixture", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* FixtureMesh;

	UPROPERTY(VisibleAnywhere, Category = "Crafting Fixture")
	USceneComponent* CameraFocusPoint;

	UPROPERTY(EditAnywhere, Category = "Crafting Fixture")
	int32 FixtureLevel = 1;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Crafting Fixture")
	AActor* InteractionRoot = nullptr;

	UPROPERTY()
	UCraftingComponent* Crafting = nullptr;

public:	
	virtual void Interact_Implementation() override;
	virtual void StartInteraction_Implementation() override;
	virtual void StopInteraction_Implementation() override;
	virtual void UpdateInteraction_Implementation(FVector2D DragDelta) override;

	UFUNCTION(BlueprintPure)
	ECraftingStage GetAssociatedStage() const { return AssociatedStage; }

	UFUNCTION(BlueprintPure)
	USceneComponent* GetCameraFocusPoint() const { return CameraFocusPoint; }

	UFUNCTION(BlueprintPure)
	int32 GetFixtureLevel() const { return FixtureLevel; }

	UFUNCTION(BlueprintImplementableEvent) 
	void OnDragUpdated(FVector2D DragDelta);

	UFUNCTION(BlueprintImplementableEvent, Category = "Crafting Fixture")
	void OnDragStarted();

	UPROPERTY(BlueprintReadWrite, Category = "Crafting Fixture")
	bool bInteractionEngaged = true;

	UFUNCTION(BlueprintImplementableEvent, Category = "Crafting Fixture")
	void OnDragStopped();

	// Called by the orchestrator (table/room) right before the camera moves away from this fixture, so its Blueprint can play a finish animation (grind -> pour into bowl, etc).
	UFUNCTION(BlueprintImplementableEvent, Category = "Crafting Fixture")
	void OnStageCompleted();


};
