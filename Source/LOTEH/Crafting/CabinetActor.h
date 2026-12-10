// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CabinetActor.generated.h"

class UStaticMeshComponent;
class ADrawerActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCabinetInteracted, ACabinetActor*, Cabinet);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSecretCabinetToggled, bool, bIsOpen);

UCLASS()
class LOTEH_API ACabinetActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:
	ACabinetActor();

protected:
	virtual void BeginPlay() override;

public:

	virtual FText GetInteractionText_Implementation() override;

	UFUNCTION(BlueprintCallable)
	TArray<ADrawerActor*> GetDrawers() const;

	UFUNCTION(BlueprintCallable, Category = "Cabinet")
	bool IsOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Cabinet")
	void ToggleCabinet(FName IngredientID);

	virtual void Interact_Implementation() override;

	UFUNCTION(BlueprintCallable)
	void ShowDrawerForIngredient(FName IngredientID);

	UFUNCTION(BlueprintPure, Category = "Cabinet")
	bool IsSecretCompartmentOpen() const 
	{ 
		return IsCabinetOpen; 
	}

	UFUNCTION(BlueprintCallable, Category = "Cabinet")
	void CloseCurrentDrawer();

private:
	UFUNCTION()
	void HandleSecretDrawerTriggered(ADrawerActor* TriggeredDrawer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabinet", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* CabinetMesh;

	UPROPERTY(EditAnywhere, Category = "Cabinet")
	TArray<ADrawerActor*> Drawers;

	UPROPERTY()
	ADrawerActor* CurrentlyOpenDrawer = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Cabinet")
	bool IsCabinetOpen = false; //Triggered only if drawer's isSecretMechanism is true, otherwise default value is false for all of the normal drawers

	UPROPERTY(VisibleAnywhere)
	class USphereComponent* ProximitySphere;

	UFUNCTION()
	void HandleProximityOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

public:
	UPROPERTY(BlueprintAssignable)
	FOnCabinetInteracted OnCabinetInteracted;

	UPROPERTY(BlueprintAssignable)
	FOnSecretCabinetToggled OnSecretCabinetToggled;
};
