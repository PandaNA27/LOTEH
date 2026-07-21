// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerInteractionComponent.generated.h"

class UCameraComponent;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class LOTEH_API UPlayerInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UPlayerInteractionComponent();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void Interact(); //Called by player when pressing 'E'
	void LeftMousePressed();
	void LeftMouseReleased();
	void MouseMove(float MouseY);

private:
	void PerformLineTrace(); //Detect what object is infront of player

	UPROPERTY()
	UCameraComponent* PlayerCamera; //Camera used for line trace

	UPROPERTY()
	AActor* CurrentInteractActor;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	float interactionDistance = 100.f;
	bool canInteract = false;
};
