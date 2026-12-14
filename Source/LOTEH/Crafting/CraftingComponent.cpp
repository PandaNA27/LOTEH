// Fill out your copyright notice in the Description page of Project Settings.


#include "CraftingComponent.h"
#include "CraftingState.h"
#include "GrindingState.h"
#include "MixingState.h"
#include "MoldingState.h"
#include "FurnaceState.h"
#include "TutorialManagerSubsystem.h"
#include "PillRecipeResolver.h"
#include "ItemData.h"
#include "PillRecipeData.h"
#include "OperationManager.h"

UCraftingComponent::UCraftingComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	CurrentStage = ECraftingStage::None;
}

void UCraftingComponent::BeginPlay()
{
	Super::BeginPlay();
	CreateStates();
	SetComponentTickEnabled(false);

	// Use ItemData's own ItemID as key to avoid typing mistakes
	IngredientDatabase.Empty();
	for (UItemData* Data : IngredientAssets)
	{
		if (Data && Data->ItemID != NAME_None)
		{
			IngredientDatabase.Add(Data->ItemID, Data);
		}
	}
}

void UCraftingComponent::CreateStates()
{
	TArray<UCraftingState*> AllStates =
	{
		NewObject<UGrindingState>(this),
		NewObject<UMixingState>(this),
		NewObject<UMoldingState>(this),
		NewObject<UFurnaceState>(this)
	};

	for (UCraftingState* State : AllStates)
	{
		State->SetOwnerComponent(this);
		State->OnStateFinished.AddDynamic(this, &UCraftingComponent::HandleStateFinished);
		StateMap.Add(State->GetStage(), State);
	}
}

void UCraftingComponent::StartCrafting(const TMap<FName, int32>& Ingredients)
{
	if (bCraftInProgress)
	{
		return;
	}

	// Empty ingredients usually means a Blueprint wiring problem
	if (Ingredients.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("StartCrafting called with EMPTY ingredients - check ConfirmForCrafting wiring"));
	}

	bCraftInProgress = true;
	bReadyForFurnace = false;
	FurnaceAttemptsUsed = 0;
	LastOutcome = FPillOutcome(); // Clear the previous result
	LastFireLevel = EFireLevel::Invalid;
	CurrentIngredients = Ingredients;
	BuildGrindQueueFromIngredients();
	bPowderReady = false;
	ChangeStage(ECraftingStage::Grinding);
}

void UCraftingComponent::ChangeStage(ECraftingStage NewStage)
{
	if (CurrentState) 
		CurrentState->ExitState();

	CurrentStage = NewStage;
	CurrentState = StateMap.Contains(NewStage) ? StateMap[NewStage] : nullptr;

	SetComponentTickEnabled(NewStage == ECraftingStage::Furnace);

	if (CurrentState) 
		CurrentState->EnterState();
	OnCraftStageChanged.Broadcast(NewStage);

	if (NewStage == ECraftingStage::Completed)
	{
		OnCraftFinished.Broadcast();
	}
}

void UCraftingComponent::EndCraftSession()
{
	// Call this when the whole craft is over (furnace done or failed, result shown).
	bReadyForFurnace = false;
	bCraftInProgress = false;
	CurrentIngredients.Empty();
	bPowderReady = false;
	FurnaceAttemptsUsed = 0;
	ChangeStage(ECraftingStage::None);
}

void UCraftingComponent::EnterFurnaceStage()
{
	if (!bReadyForFurnace)
	{
		return;
	}

	bReadyForFurnace = false;
	bFurnaceFailed = false;
	ChangeStage(ECraftingStage::Furnace);
}

void UCraftingComponent::HandleStateFinished()
{
	switch (CurrentStage)
	{
	case ECraftingStage::Grinding:
		SetPowderReady(true);
		ChangeStage(ECraftingStage::Mixing);
		break;

	case ECraftingStage::Mixing:
		ChangeStage(ECraftingStage::Molding);
		if (UGameInstance* GI = GetWorld()->GetGameInstance())
		{
			if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
			{
				Tutorial->NotifyAction(FName("MixingDone"));
			}
		}
		break;

	case ECraftingStage::Molding:
		// Route through ChangeStage (instead of manually clearing CurrentState/CurrentStage)
		// so OnCraftStageChanged(None) fires consistently — APlayerCharacter relies on that broadcast to know when to drop back into EPlayerMode::Default.
		bReadyForFurnace = true;
		ChangeStage(ECraftingStage::None);
		OnTablePhaseCompleted.Broadcast();
		if (UGameInstance* GI = GetWorld()->GetGameInstance())
		{
			if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
			{
				Tutorial->NotifyAction(FName("MoldingDone"));
				//Tutorial->NotifyAction(FName("TableCraftDone"));
			}
		}
		break;

	case ECraftingStage::Furnace:
	{
		bool bFailed = false;
		EFireLevel FireLevel = EFireLevel::Invalid;
		if (UFurnaceState* Furnace = Cast<UFurnaceState>(CurrentState))
		{
			bFailed = Furnace->DidFail();
			FireLevel = Furnace->GetDominantFireLevel();
		}

		// Tutorial: a wrong heat level counts as a failed try, but never uses up attempts
		bool bWrongHeat = false;
		if (ForcedRecipe && !bFailed && FireLevel != ForcedRecipe->RequiredFireLevel)
		{
			bFailed = true;
			bWrongHeat = true;
		}

		bFurnaceFailed = bFailed;

		if (bFailed)
		{
			if (!ForcedRecipe)
			{
				FurnaceAttemptsUsed++;
			}
			const int32 MaxAttempts = TuningData ? TuningData->FurnaceMaxAttempts : 3;
			// With a forced recipe the player can retry forever
			const bool bOut = !ForcedRecipe && MaxAttempts > 0 && FurnaceAttemptsUsed >= MaxAttempts;

			if (bWrongHeat)
			{
				// Tell Blueprint what the recipe needs and what the player actually did
				OnFurnaceWrongHeat.Broadcast(ForcedRecipe->RequiredFireLevel, FireLevel);
			}

			if (!bOut)
			{
				// Pill is kept. Give control back so the player can press E on the furnace to retry.
				bReadyForFurnace = true;
				ChangeStage(ECraftingStage::None);
				OnFurnaceFailed.Broadcast(GetFurnaceAttemptsLeft(), false);
				break;
			}

			OnFurnaceFailed.Broadcast(0, true);
		}

		// Reaching here: success, or failed with no attempts left -> get result
		ResolveCraftResult(bFailed, FireLevel);

		if (UGameInstance* GI = GetWorld()->GetGameInstance())
		{
			if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
			{
				Tutorial->NotifyAction(FName("FurnaceDone"));
			}
		}

		//  Change to Completed AFTER resolving so listeners can read the result
		ChangeStage(ECraftingStage::Completed);
		break;
	}

	default:
		break;
	}
}

void UCraftingComponent::NotifyInteractionStarted() 
{ 
	if (CurrentState) 
		CurrentState->StartInteraction(); 
}

void UCraftingComponent::NotifyInteractionStopped() 
{
	if (CurrentState) 
		CurrentState->StopInteraction(); 
}

void UCraftingComponent::NotifyInteractionUpdated(FVector2D DragDelta) 
{ 
	if (CurrentState) 
		CurrentState->UpdateInteraction(DragDelta); 
}

void UCraftingComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (CurrentState)
	{
		CurrentState->UpdateState(DeltaTime);
	}
}

void UCraftingComponent::BuildGrindQueueFromIngredients()
{
	GrindQueue.Empty();
	CurrentGrindIngredient = NAME_None;
	CurrentIngredients.GetKeys(GrindQueue);
}

void UCraftingComponent::SetCurrentGrindIngredient(FName IngredientID)
{
	if (GrindQueue.Contains(IngredientID))
	{
		CurrentGrindIngredient = IngredientID;
	}
}

int32 UCraftingComponent::GetCurrentGrindQuantity() const
{
	const int32* Qty = CurrentIngredients.Find(CurrentGrindIngredient);
	return Qty ? *Qty : 0;
}

bool UCraftingComponent::AdvanceGrindQueue()
{
	GrindQueue.Remove(CurrentGrindIngredient);
	CurrentGrindIngredient = NAME_None;
	return GrindQueue.Num() > 0;
}

int32 UCraftingComponent::GetFurnaceAttemptsLeft() const
{
	const int32 MaxAttempts = TuningData ? TuningData->FurnaceMaxAttempts : 3;
	if (MaxAttempts <= 0)
	{
		return -1;
	}
	return FMath::Max(MaxAttempts - FurnaceAttemptsUsed, 0);
}

void UCraftingComponent::ResolveCraftResult(bool bFailed, EFireLevel FireLevel)
{
	LastFireLevel = FireLevel;

	// Call the Resolver to get the pill
	LastOutcome = UPillRecipeResolver::ResolvePillOutcome(CurrentIngredients, IngredientDatabase, KnownRecipes, FireLevel, bFailed,	StaffFeeRate);

	// Count this pill for the end-of-day report (failed pills are not counted)
	if (LastOutcome.OutcomeType != EPillOutcomeType::FailedPill)
	{
		// The level may not have an OperationManager, so check it first
		AOperationManager* OperationManager = AOperationManager::Get(this);
		if (OperationManager)
		{
			OperationManager->RecordPillMade();
		}
	}

	// Log for easy testing
	UE_LOG(LogTemp, Log, TEXT("Pill resolved: %s | %s | Fire=%s | Failed=%d | Mismatch=%d | Side=%s | Grade=%s | Price=%d"),
		*UEnum::GetValueAsString(LastOutcome.OutcomeType),
		*LastOutcome.DisplayName.ToString(),
		*UEnum::GetValueAsString(FireLevel),
		bFailed ? 1 : 0,
		LastOutcome.bFireMismatch ? 1 : 0,
		*UEnum::GetValueAsString(LastOutcome.SideEffect),
		*UEnum::GetValueAsString(LastOutcome.Grade),
		LastOutcome.Price);

	// Notify Blueprint / UI
	OnPillResolved.Broadcast(LastOutcome);
}