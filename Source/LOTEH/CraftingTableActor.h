// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "CraftingStage.h"
#include "CraftingTableActor.generated.h"

class UCraftingComponent;
class UStaticMeshComponent;
class UIngredientSelectionComponent;
class ACraftingFixtureActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTableSessionStarted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTableSessionEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCraftingCameraTransition, ACraftingFixtureActor*, PreviousFixture, ACraftingFixtureActor*, NewFixture);

UCLASS()
class LOTEH_API ACraftingTableActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	ACraftingTableActor();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Crafting Fixture", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* TableMesh;

	UPROPERTY(EditAnywhere, Category = "Crafting Fixture")
	TArray<ACraftingFixtureActor*> OrderedFixtures;

	UPROPERTY()
	UCraftingComponent* Crafting = nullptr;

	UPROPERTY()
	UIngredientSelectionComponent* Selection = nullptr;

	UPROPERTY()
	ACraftingFixtureActor* CurrentFixture = nullptr;

	bool bSessionActive = false;

	UPROPERTY(EditAnywhere, Category = "Crafting Fixture")
	float MoldingCameraDelay = 1.4f;

	FTimerHandle CameraDelayHandle;

	UPROPERTY()
	ACraftingFixtureActor* PendingPreviousFixture = nullptr;

	UPROPERTY()
	ACraftingFixtureActor* PendingNewFixture = nullptr;

	UFUNCTION()
	void FireCameraTransition();

	UFUNCTION()
	void HandleTablePhaseCompleted();

	UFUNCTION()
	void HandleCraftStageChanged(ECraftingStage NewStage);

public:
	virtual void Interact_Implementation() override;

	virtual FText GetInteractionText_Implementation() override;

	UFUNCTION(BlueprintPure)
	ACraftingFixtureActor* GetFixtureForStage(ECraftingStage Stage) const;

	UPROPERTY(BlueprintAssignable)
	FOnTableSessionStarted OnTableSessionStarted;

	UPROPERTY(BlueprintAssignable)
	FOnTableSessionEnded OnTableSessionEnded;

	UPROPERTY(BlueprintAssignable)
	FOnCraftingCameraTransition OnCameraTransitionRequested;
	
};
