// Fill out your copyright notice in the Description page of Project Settings.


#include "GrindingState.h"
#include "CraftingComponent.h"
#include "TutorialManagerSubsystem.h"

void UGrindingState::ResetStrokeTracking()
{
	HandlePos = 0.0f;
	ExtremePos = 0.0f;
	LastTurnPos = 0.0f;
	LastDirection = 0.0f;
}

void UGrindingState::EnterState()
{
	Super::EnterState();

	StrokeCount = 0;
	ResetStrokeTracking();
	//LastDirection = 0.0f;
	//GrindingProgress = 0.0f;

	UE_LOG(LogTemp,	Warning, TEXT("Grinding Started"));
}

void UGrindingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished || !CraftingOwner)
		return;

	/*if (FMath::Abs(DragDelta.Y) < 0.5f)
		return;*/
	if (FMath::IsNearlyZero(DragDelta.Y))
		return;

	if (CraftingOwner->GetCurrentGrindIngredient() == NAME_None)
		return;

	/*const float CurrentDirection = FMath::Sign(DragDelta.Y);

	if (LastDirection != 0.0f && CurrentDirection != LastDirection)
	{
		StrokeCount++;
		UE_LOG(LogTemp, Warning, TEXT("STROKE COUNT: %d"), StrokeCount);
	}
	LastDirection = CurrentDirection;*/
	const UCraftingTuningData* Tuning = CraftingOwner->GetTuningData();
	const float MinStrokeDistance = Tuning ? Tuning->GrindingMinStrokeDistance : 120.f;
	const float TurnTolerance = Tuning ? Tuning->GrindingTurnTolerance : 20.f;

	HandlePos += DragDelta.Y;

	if (LastDirection == 0.0f)
	{
		// First movement: start tracking from here
		LastDirection = FMath::Sign(DragDelta.Y);
		ExtremePos = HandlePos;
		LastTurnPos = HandlePos - DragDelta.Y;
	}
	else if (LastDirection > 0.0f)
	{
		if (HandlePos > ExtremePos)
		{
			ExtremePos = HandlePos;
		}
		else if (ExtremePos - HandlePos > TurnTolerance)
		{
			UE_LOG(LogTemp, Warning, TEXT("Grind leg=%.1f need=%.1f"), ExtremePos - LastTurnPos, MinStrokeDistance); // TEMP, remove later
			if (ExtremePos - LastTurnPos >= MinStrokeDistance)
			{
				StrokeCount++;
			}
			LastTurnPos = ExtremePos;
			ExtremePos = HandlePos;
			LastDirection = -1.0f;
		}
	}
	else
	{
		if (HandlePos < ExtremePos)
		{
			ExtremePos = HandlePos;
		}
		else if (HandlePos - ExtremePos > TurnTolerance)
		{
			UE_LOG(LogTemp, Warning, TEXT("Grind leg=%.1f need=%.1f"), LastTurnPos - ExtremePos, MinStrokeDistance); // TEMP, remove later
			if (LastTurnPos - ExtremePos >= MinStrokeDistance)
			{
				StrokeCount++;
			}
			LastTurnPos = ExtremePos;
			ExtremePos = HandlePos;
			LastDirection = 1.0f;
		}
	}

	const int32 RequiredStrokesPerUnit = (CraftingOwner->GetTuningData())? CraftingOwner->GetTuningData()->GrindingRequiredStrokesPerUnit: 3;
	const int32 Quantity = FMath::Max(1, CraftingOwner->GetCurrentGrindQuantity());
	const int32 RequiredStrokes = RequiredStrokesPerUnit * Quantity;

	if (StrokeCount >= RequiredStrokes)
	{
		const FName JustGround = CraftingOwner->GetCurrentGrindIngredient();

		StrokeCount = 0;
		ResetStrokeTracking();
		//LastDirection = 0.0f;

		const bool bMoreLeft = CraftingOwner->AdvanceGrindQueue();

		CraftingOwner->OnIngredientGround.Broadcast(JustGround);

		if (!bMoreLeft)
		{
			// Tutorial: an ingredient finished grinding
			if (CraftingOwner)
			{
				if (UWorld* World = CraftingOwner->GetWorld())
				{
					if (UGameInstance* GI = World->GetGameInstance())
					{
						if (UTutorialManagerSubsystem* Tutorial = GI->GetSubsystem<UTutorialManagerSubsystem>())
						{
							Tutorial->NotifyAction(FName("IngredientGround"));
						}
					}
				}
			}
			FinishState();
		}
	}

	//GrindingProgress += FMath::Abs(DragDelta.Y);

	//const float RequiredProgressPerUnit = (CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->GrindingRequiredProgressPerUnit : 100.f;

	//const int32 Quantity = FMath::Max(1, CraftingOwner->GetCurrentGrindQuantity());
	//const float RequiredForThisIngredient = RequiredProgressPerUnit * Quantity;

	//if (GrindingProgress >= RequiredForThisIngredient)
	//{
	//	CraftingOwner->OnIngredientGround.Broadcast(CraftingOwner->GetCurrentGrindIngredient());

	//	if (CraftingOwner->AdvanceGrindQueue())
	//	{
	//		GrindingProgress = 0.0f; // Next ingredient - stay in Grinding stage
	//	}
	//	else
	//	{
	//		FinishState(); // Every staged ingredient has been ground - move on to Mixing
	//	}
	//}

}

float UGrindingState::GetGrindProgressFraction() const
{
	if (!CraftingOwner)
		return 0.0f;

	if (CraftingOwner->GetCurrentGrindIngredient() == NAME_None)
		return 0.0f;

	//const float RequiredProgressPerUnit = (CraftingOwner->GetTuningData()) ? CraftingOwner->GetTuningData()->GrindingRequiredProgressPerUnit : 100.f;
	const int32 RequiredStrokesPerUnit = (CraftingOwner->GetTuningData())? CraftingOwner->GetTuningData()->GrindingRequiredStrokesPerUnit: 3;
	const int32 Quantity = FMath::Max(1, CraftingOwner->GetCurrentGrindQuantity());
	//const float RequiredForThisIngredient = RequiredProgressPerUnit * Quantity;
	//return RequiredForThisIngredient > 0.0f ? FMath::Clamp(GrindingProgress / RequiredForThisIngredient, 0.0f, 1.0f) : 0.0f;

	const int32 RequiredStrokes = RequiredStrokesPerUnit * Quantity;
	return RequiredStrokes > 0 ? FMath::Clamp((float)StrokeCount / (float)RequiredStrokes, 0.0f, 1.0f) : 0.0f;
}

ECraftingStage UGrindingState::GetStage() const
{
	return ECraftingStage::Grinding;
}