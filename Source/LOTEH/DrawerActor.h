// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DrawerActor.generated.h"

class UStaticMeshComponent;
class UStorageComponent;
class UItemData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDrawerOpened, ADrawerActor*, OpenedDrawer);

UCLASS()
class LOTEH_API ADrawerActor : public AActor
{
	GENERATED_BODY()
	
public:
	ADrawerActor();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Interact(); // Called by PlayerInteractionComponent
	void OpenDrawer();
	void CloseDrawer();
	bool isDrawerOpen() const;

	UPROPERTY(BlueprintAssignable, Category="Drawer")
	FOnDrawerOpened OnDrawerOpened;

private:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* DrawerMesh;

	UPROPERTY(VisibleAnywhere)
	UStorageComponent* Storage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Drawer", meta = (AllowPrivateAccess = "true"))
	UItemData* DrawerItem;

	UPROPERTY(EditAnywhere, Category="Drawer")
	bool IsOpen;
};
