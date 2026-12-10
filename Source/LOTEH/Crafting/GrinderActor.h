// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "GrinderActor.generated.h"

class UStaticMeshComponent;
class UCraftingComponent;

UCLASS()
class LOTEH_API AGrinderActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:
	AGrinderActor();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Grinder", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* Body;

	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* Handle;

	bool isDragging = false; //is player currently dragging the handle?

	float StartMouseYPos;

	UPROPERTY()
	UCraftingComponent* Crafting;

	bool isCrafting = false; //check if player enters crafting stage

	FVector HandleBaseLocation;
	float HandleOffset = 0.f;

	UPROPERTY(EditAnywhere, Category = "Grinder")
	float HandleMoveRange = 10.f;

public:
	void Interact_Implementation() override;
	virtual void StartInteraction_Implementation() override;
	virtual void StopInteraction_Implementation() override;
	//virtual void UpdateInteraction_Implementation(float MouseDelta) override;
};
