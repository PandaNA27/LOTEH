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

	UE_LOG(LogTemp,	Warning, TEXT("Grinding Started"));
}

void UGrindingState::UpdateInteraction(const FVector2D& DragDelta)
{
	if (bFinished || !CraftingOwner)
		return;

	if (FMath::IsNearlyZero(DragDelta.Y))
		return;

	if (CraftingOwner->GetCurrentGrindIngredient() == NAME_None)
		return;

	const UCraftingTuningData* Tuning = CraftingOwner->GetTuningData();
	const float MinStrokeDistance = Tuning ? Tuning->GrindingMinStrokeDistance : 120.f;
	const float TurnTolerance = Tuning ? Tuning->GrindingTurnTolerance : 20.f;

	HandlePos += DragDelta.Y;

	if (LastDirection == 0.0f)
	{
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
}

float UGrindingState::GetGrindProgressFraction() const
{
	if (!CraftingOwner)
		return 0.0f;

	if (CraftingOwner->GetCurrentGrindIngredient() == NAME_None)
		return 0.0f;

	const int32 RequiredStrokesPerUnit = (CraftingOwner->GetTuningData())? CraftingOwner->GetTuningData()->GrindingRequiredStrokesPerUnit: 3;
	const int32 Quantity = FMath::Max(1, CraftingOwner->GetCurrentGrindQuantity());

	const int32 RequiredStrokes = RequiredStrokesPerUnit * Quantity;
	return RequiredStrokes > 0 ? FMath::Clamp((float)StrokeCount / (float)RequiredStrokes, 0.0f, 1.0f) : 0.0f;
}

ECraftingStage UGrindingState::GetStage() const
{
	return ECraftingStage::Grinding;
}