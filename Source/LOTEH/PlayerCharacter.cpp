// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "PlayerInteractionComponent.h"
#include "PlayerInventoryComponent.h"
#include "CraftingComponent.h"
#include "IngredientSelectionComponent.h"
#include "TutorialManagerSubsystem.h"

// Sets default values
APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Player Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocation(FVector(0, 0, 60));
	Camera->bUsePawnControlRotation = true;	
	bUseControllerRotationYaw = false; // Only rotate the cam

	PlayerInteraction = CreateDefaultSubobject<UPlayerInteractionComponent>(TEXT("Interaction Component"));
	PlayerInventory = CreateDefaultSubobject<UPlayerInventoryComponent>(TEXT("Inventory Component"));
	CraftingComponent = CreateDefaultSubobject<UCraftingComponent>(TEXT("Crafting Component"));
	IngredientSelection = CreateDefaultSubobject<UIngredientSelectionComponent>(TEXT("Ingredient Selection Component"));
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PController->GetLocalPlayer()))
		{
			if (IMC)
				Subsystem->AddMappingContext(IMC, 0);
		}
	}

	if (CraftingComponent)
	{
		CraftingComponent->OnCraftStageChanged.AddDynamic(this, &APlayerCharacter::HandleCraftStageChanged);
	}
}

void APlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	if (UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (IA_Move)
			EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
		
		if(IA_Look)
			EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
		
		if (IA_Interact)
			EIC->BindAction(IA_Interact,ETriggerEvent::Started, this,&APlayerCharacter::Interact);
		
		if (IA_LeftMouse)
		{
			EIC->BindAction(IA_LeftMouse, ETriggerEvent::Started, this, &APlayerCharacter::LeftMousePressed);
			EIC->BindAction(IA_LeftMouse, ETriggerEvent::Completed, this, &APlayerCharacter::LeftMouseReleased);
		}
		
		if (IA_MouseDelta)
			EIC->BindAction(IA_MouseDelta, ETriggerEvent::Triggered, this, &APlayerCharacter::MouseMove);

		if (IA_Space)
		{
			EIC->BindAction(IA_Space, ETriggerEvent::Started, this, &APlayerCharacter::FurnaceHoldPressed);
			EIC->BindAction(IA_Space, ETriggerEvent::Completed, this, &APlayerCharacter::FurnaceHoldReleased);
		}
	}
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller || CurrentMode != EPlayerMode::Default)
		return;

	FVector2D movementVector = Value.Get<FVector2D>();
	const FRotator rotation = Controller->GetControlRotation();
	const FRotator yawRotation(0, rotation.Yaw, 0);

	//Move towards camera face angle
	AddMovementInput(FRotationMatrix(yawRotation).GetUnitAxis(EAxis::X), movementVector.Y);
	AddMovementInput(FRotationMatrix(yawRotation).GetUnitAxis(EAxis::Y), movementVector.X);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			const float MovedDistance = GetVelocity().Size() * GetWorld()->GetDeltaSeconds();
			Tutorial->NotifyActionProgress(FName("PlayerMoved"), MovedDistance);
		}
	}
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	if (!Controller || CurrentMode != EPlayerMode::Default)
		return;

	FVector2D lookAxisVector = Value.Get<FVector2D>();

	AddControllerYawInput(lookAxisVector.X);
	AddControllerPitchInput(-lookAxisVector.Y);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
		{
			Tutorial->NotifyActionProgress(FName("MouseMoved"), lookAxisVector.Size());
		}
	}
}

void APlayerCharacter::Interact()
{
	if (PlayerInteraction)
		PlayerInteraction->Interact();
}

void APlayerCharacter::LeftMousePressed()
{
	/*if (CurrentMode == EPlayerMode::Crafting && CraftingComponent)
	{
		CraftingComponent->NotifyInteractionStarted();
		return;
	}*/

	if (PlayerInteraction)
		PlayerInteraction->LeftMousePressed();
}

void APlayerCharacter::LeftMouseReleased()
{
	/*if (CurrentMode == EPlayerMode::Crafting && CraftingComponent)
	{
		CraftingComponent->NotifyInteractionStopped();
		return;
	}*/

	if (PlayerInteraction)
		PlayerInteraction->LeftMouseReleased();
}

void APlayerCharacter::MouseMove(const FInputActionValue& Value)
{
	FVector2D Delta = Value.Get<FVector2D>();

	/*if (CurrentMode == EPlayerMode::Crafting && CraftingComponent)
	{
		CraftingComponent->NotifyInteractionUpdated(Delta);
		return;
	}*/

	if (PlayerInteraction)
		PlayerInteraction->MouseMove(Delta);
}

void APlayerCharacter::HandleCraftStageChanged(ECraftingStage NewStage)
{
	// None: no crafting in progress. Completed: furnace just finished baking.
	// Both mean "give control back to normal movement".
	const bool bCraftingActive = (NewStage != ECraftingStage::None && NewStage != ECraftingStage::Completed);
	SetPlayerMode(bCraftingActive ? EPlayerMode::Crafting : EPlayerMode::Default);
}

void APlayerCharacter::SetPlayerMode(EPlayerMode NewMode)
{
	if (CurrentMode == NewMode)
		return;

	CurrentMode = NewMode;

	// Pause world hover-tracing while crafting — input is routed directly to CraftingComponent instead (see LeftMousePressed/Released/MouseMove/Interact above).
	if (PlayerInteraction)
	{
		PlayerInteraction->SetInteractionPaused(CurrentMode == EPlayerMode::Crafting);
	}
}

EPlayerMode APlayerCharacter::GetPlayerMode() const
{
	return CurrentMode;
}

void APlayerCharacter::RegisterMenuOpened(EPlayerMode Mode)
{
	if (CraftingComponent && CraftingComponent->GetCurrentStage() == ECraftingStage::Furnace)
	{
		CraftingComponent->NotifyInteractionStopped();
	}

	OpenMenuCount++;
	SetPlayerMode(Mode);

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetShowMouseCursor(true);
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
	}
}

void APlayerCharacter::RegisterMenuClosed()
{
	OpenMenuCount = FMath::Max(0, OpenMenuCount - 1);

	if (OpenMenuCount == 0)
	{
		//SetPlayerMode(EPlayerMode::Default);
		const ECraftingStage Stage = CraftingComponent ? CraftingComponent->GetCurrentStage() : ECraftingStage::None;
		const bool bCraftingActive = (Stage != ECraftingStage::None && Stage != ECraftingStage::Completed);
		SetPlayerMode(bCraftingActive ? EPlayerMode::Crafting : EPlayerMode::Default);

		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			PC->SetShowMouseCursor(false);
			FInputModeGameOnly InputMode;
			PC->SetInputMode(InputMode);
		}
	}
}

void APlayerCharacter::FurnaceHoldPressed()
{
	UE_LOG(LogTemp, Warning, TEXT("FurnaceHoldPressed: Mode=%d Stage=%d"),
		(int32)CurrentMode,
		CraftingComponent ? (int32)CraftingComponent->GetCurrentStage() : -1);
	if (CurrentMode == EPlayerMode::Crafting && CraftingComponent
		&& CraftingComponent->GetCurrentStage() == ECraftingStage::Furnace)
	{
		CraftingComponent->NotifyInteractionStarted();
	}
}

void APlayerCharacter::FurnaceHoldReleased()
{
	// Release even when a menu is open, so the fire can never get stuck "held".
	if (CraftingComponent && CraftingComponent->GetCurrentStage() == ECraftingStage::Furnace)
	{
		CraftingComponent->NotifyInteractionStopped();
	}
}