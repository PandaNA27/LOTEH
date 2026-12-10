// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "CraftingStage.h"
#include "PlayerCharacter.generated.h"

UENUM(BlueprintType)
enum class EPlayerMode : uint8
{
	Default UMETA(DisplayName = "Default"),
	DrawerSelection UMETA(DisplayName = "Drawer Selection"),
	Crafting UMETA(DisplayName = "Crafting"),
	Dialogue UMETA(DisplayName = "Dialogue"),
	Journal UMETA(DisplayName = "Journal"),
	Pause UMETA(DisplayName = "Pause")
};

class UInputMappingContext;
class UInputAction;
class UCameraComponent;

class UPlayerInteractionComponent;
class UPlayerInventoryComponent;
class UCraftingComponent;
class UIngredientSelectionComponent;

UCLASS()
class LOTEH_API APlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APlayerCharacter();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	UCameraComponent* Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPlayerInteractionComponent* PlayerInteraction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UPlayerInventoryComponent* PlayerInventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UCraftingComponent* CraftingComponent;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputMappingContext* IMC;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_Move;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_Look;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_Interact;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_LeftMouse;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_MouseDelta;

	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* IA_Space;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	UIngredientSelectionComponent* IngredientSelection;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	
	void LeftMousePressed();
	void LeftMouseReleased();
	void FurnaceHoldPressed();
	void FurnaceHoldReleased();
	void MouseMove(const FInputActionValue& Value);

	UFUNCTION()
	void HandleCraftStageChanged(ECraftingStage NewStage);

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void SetPlayerMode(EPlayerMode NewMode);
	EPlayerMode GetPlayerMode() const;

	UFUNCTION(BlueprintCallable)
	void RegisterMenuOpened(EPlayerMode Mode);

	UFUNCTION(BlueprintCallable)
	void RegisterMenuClosed();
private:
	UPROPERTY(VisibleAnywhere)
	EPlayerMode CurrentMode = EPlayerMode::Default;
	int32 OpenMenuCount = 0;

};
