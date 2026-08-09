// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PlayerInteractionComponent.generated.h"

class UCameraComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHoverTargetChanged, AActor*, NewTarget);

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
	void MouseMove(FVector2D Delta);

	UFUNCTION(BlueprintCallable)
	void SetUseScreenSpaceDetection(bool bUseScreenSpace);

	UFUNCTION(BlueprintCallable)
	void SetInteractionPaused(bool bPaused);

	UFUNCTION(BlueprintPure)
	bool IsInteractionPaused() const { return bInteractionPaused; }

	UPROPERTY(BlueprintAssignable)
	FOnHoverTargetChanged OnHoverTargetChanged;

private:
	void PerformLineTrace(); //Detect what object is infront of player
	void PerformScreenSpaceTrace(); //Detect when camera focus

	bool GetActiveCameraView(FVector& OutLocation, FRotator& OutRotation) const;

	UPROPERTY()
	UCameraComponent* PlayerCamera; //Camera used for line trace

	UPROPERTY()
	AActor* CurrentInteractActor;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	float interactionDistance = 100.f;

	bool bUseScreenSpace = false;
	bool bInteractionPaused = false;
};
