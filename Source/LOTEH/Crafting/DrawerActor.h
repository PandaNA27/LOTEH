// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "InteractableInterface.h"
#include "DrawerActor.generated.h"

class UStaticMeshComponent;
class UStorageComponent;
class UItemData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDrawerOpened, ADrawerActor*, OpenedDrawer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDrawerClosed, ADrawerActor*, ClosedDrawer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSecretMechanismTriggered, ADrawerActor*, TriggeredDrawer);

UCLASS()
class LOTEH_API ADrawerActor : public AActor, public IInteractableInterface
{
	GENERATED_BODY()
	
public:
	ADrawerActor();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Drawer", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* DrawerMesh;

	UPROPERTY(VisibleAnywhere)
	UStorageComponent* Storage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drawer", meta = (AllowPrivateAccess = "true"))
	UItemData* DrawerItem;

	// If set, interacting with this drawer forwards to this actor instead (e.g. the Cabinet).
	// Leave empty to auto-use the actor this drawer is attached to. Secret-mechanism drawers ignore this.
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Drawer", meta = (AllowPrivateAccess = "true"))
	AActor* InteractionRoot = nullptr;

	UPROPERTY(EditAnywhere, Category = "Drawer")
	int32 InitialStock = 0;

	UPROPERTY(EditAnywhere, Category="Drawer")
	bool IsOpen;

public:
	virtual void Interact_Implementation() override;
	virtual FText GetInteractionText_Implementation() override;
	// Returns the actor that should actually handle interaction (the cabinet), or nullptr for none.
	AActor* ResolveInteractionRoot() const;
	bool IsFurnaceReady() const;
	void OpenDrawer();
	void CloseDrawer();

	UFUNCTION(BlueprintCallable, Category = "Drawer")
	bool IsDrawerOpen() const;

	UFUNCTION(BlueprintCallable, Category = "Drawer")
	UStorageComponent* GetStorageComponent() const;

	UPROPERTY(BlueprintAssignable, Category = "Drawer")
	FOnDrawerOpened OnDrawerOpened;

	UPROPERTY(BlueprintAssignable, Category = "Drawer")
	FOnDrawerClosed OnDrawerClosed;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Drawer_Secret")
	bool IsSecretMechanism = false;

	UPROPERTY(BlueprintAssignable, Category = "Drawer_Secret")
	FOnSecretMechanismTriggered OnSecretMechanismTriggered;

	UFUNCTION(BlueprintPure, Category = "Drawer")
	FName GetIngredientID() const;
};
