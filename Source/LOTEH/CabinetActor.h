// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CabinetActor.generated.h"

class UStaticMeshComponent;
class ADrawerActor;

UCLASS()
class LOTEH_API ACabinetActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:
	ACabinetActor();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION(BlueprintCallable)
	TArray<ADrawerActor*> GetDrawers() const;

	UFUNCTION(BlueprintCallable, Category = "Cabinet")
	bool IsOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Cabinet")
	void ToggleCabinet();

	virtual void Interact_Implementation() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Cabinet")
	UStaticMeshComponent* CabinetMesh;

	UPROPERTY(EditAnywhere, Category = "Cabinet")
	TArray<ADrawerActor*> Drawers;

	UPROPERTY(VisibleAnywhere, Category = "Cabinet")
	bool IsCabinetOpen = false; //To check the special cabinet's status
};
