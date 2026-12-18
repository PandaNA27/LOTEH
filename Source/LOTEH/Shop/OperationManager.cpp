#include "OperationManager.h"
#include "TimeManager.h"
#include "AudioSubsystem.h"
#include "TutorialManagerSubsystem.h"
#include "ProgressionSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Action IDs sent to the tutorial, must match RequiredActionID in the steps table
	const FName TutorialAction_ShopOpened(TEXT("ShopOpened"));
	const FName TutorialAction_ClosingTime(TEXT("ClosingTime"));
	const FName TutorialAction_ShopClosed(TEXT("ShopClosed"));
}

AOperationManager::AOperationManager()
{
	PrimaryActorTick.bCanEverTick = false;

	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Morning, 6.0f, ELotehBGM::ShopMorning, 0.8f });
	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Noon, 10.0f, ELotehBGM::ShopNoon, 1.5f });
	PhaseConfigs.Add(FShopPhaseConfig{ EShopPhase::Afternoon, 14.0f, ELotehBGM::ShopAfternoon, 1.0f });

	//// Default game minutes per action, tweak in Blueprint Class Defaults
	//ActionTimeCostMinutes.Add(EShopTimeAction::TakeIngredients, 15.0f);
	//ActionTimeCostMinutes.Add(EShopTimeAction::GrindStage, 10.0f);
	//ActionTimeCostMinutes.Add(EShopTimeAction::MixStage, 10.0f);
	//ActionTimeCostMinutes.Add(EShopTimeAction::MoldStage, 10.0f);
	//ActionTimeCostMinutes.Add(EShopTimeAction::FurnaceStage, 30.0f);
	//ActionTimeCostMinutes.Add(EShopTimeAction::ServeCustomer, 5.0f);
}

AOperationManager* AOperationManager::Get(const UObject* WorldContextObject)
{
	if (!GEngine)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull);
	if (!World)
	{
		return nullptr;
	}

	return Cast<AOperationManager>(UGameplayStatics::GetActorOfClass(World, AOperationManager::StaticClass()));
}

UTutorialManagerSubsystem* AOperationManager::GetTutorial() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UTutorialManagerSubsystem>() : nullptr;
}

UProgressionSubsystem* AOperationManager::GetProgression() const
{
	UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UProgressionSubsystem>() : nullptr;
}

void AOperationManager::BeginPlay()
{
	Super::BeginPlay();
	bIsShopOpen = false;
	bAfterHours = false;
	PendingCustomerCount = 0;
	ResetDayStats();

	if (TimeManagerRef)
	{
		TimeManagerRef->OnTimeChanged.AddDynamic(this, &AOperationManager::HandleTimeChanged);
		TimeManagerRef->OnHourCapReached.AddDynamic(this, &AOperationManager::HandleHourCapReached);
		// Clock stays still until the shop opens
		TimeManagerRef->SetClockRunning(false);

		// Tutorial map starts at day 0
		// The real map keeps the default day 1
		if (bIsTutorialStage)
		{
			TimeManagerRef->SetCurrentDay(TutorialStartDay);
		}
	}
}

bool AOperationManager::CanOpenShop() const
{
	if (bIsShopOpen || PhaseConfigs.Num() == 0 || !TimeManagerRef)
	{
		return false;
	}

	// Only allowed between opening hour and closing hour
	const float Hour = TimeManagerRef->GetCurrentHour();
	return Hour >= PhaseConfigs[0].StartHour && Hour < DayEndHour;
}

bool AOperationManager::IsFinalDay() const
{
	return TimeManagerRef && TimeManagerRef->GetCurrentDay() >= FinalDay;
}

void AOperationManager::OpenShop()
{
	if (!CanOpenShop())
	{
		return;
	}

	bIsShopOpen = true;
	bAfterHours = false;
	bClosingWarningFired = false;
	PendingCustomerCount = 0;

	// Time stops when it reaches closing time
	TimeManagerRef->SetHourCap(DayEndHour);
	// Clock starts when the shop opens
	TimeManagerRef->SetClockRunning(true);

	CurrentPhaseIndex = ResolvePhaseIndexForHour(TimeManagerRef->GetCurrentHour());
	CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

	OnShopOpened.Broadcast();
	OnShopPhaseChanged.Broadcast(CurrentPhase);

	UE_LOG(LogTemp, Warning, TEXT("[OperationManager] about to play BGM: %s"), *UEnum::GetValueAsString(PhaseConfigs[CurrentPhaseIndex].PhaseBGM));
	PlayCurrentPhaseBGM();

	OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);

	// Tell the tutorial last, because it triggers the next step (customer arrives)
	if (UTutorialManagerSubsystem* Tutorial = GetTutorial())
	{
		Tutorial->NotifyAction(TutorialAction_ShopOpened);
	}
}

bool AOperationManager::CanCloseShop(EShopCloseBlockReason& OutReason) const
{
	OutReason = EShopCloseBlockReason::None;

	if (!bIsShopOpen)
	{
		OutReason = EShopCloseBlockReason::ShopNotOpen;
		return false;
	}
	if (!bAfterHours)
	{
		OutReason = EShopCloseBlockReason::NotClosingTime;
		return false;
	}
	if (PendingCustomerCount > 0)
	{
		OutReason = EShopCloseBlockReason::CustomerPending;
		return false;
	}
	return true;
}

bool AOperationManager::RequestCloseShop()
{
	EShopCloseBlockReason Reason;
	if (!CanCloseShop(Reason))
	{
		OnCloseShopBlocked.Broadcast(Reason);
		return false;
	}

	ForceCloseShop(true);
	return true;
}

void AOperationManager::CloseShop()
{
	ForceCloseShop(true);
}

void AOperationManager::ForceCloseShop(bool bBroadcastDayEnded)
{
	if (!bIsShopOpen)
	{
		return;
	}

	bIsShopOpen = false;
	bAfterHours = false;
	PendingCustomerCount = 0;

	// The clock stops after closing, until the next opening
	if (TimeManagerRef)
	{
		TimeManagerRef->ClearHourCap();
		// Clock stops after closing
		TimeManagerRef->SetClockRunning(false);
	}

	if (UAudioSubsystem* Audio = UAudioSubsystem::Get(this))
	{
		Audio->StopBGM();
	}

	OnShopClosed.Broadcast();

	// Completes the last tutorial step "close shop" (this finishes the tutorial and schedules the outro)
	if (UTutorialManagerSubsystem* Tutorial = GetTutorial())
	{
		Tutorial->NotifyAction(TutorialAction_ShopClosed);
	}

	if (bBroadcastDayEnded)
	{
		BroadcastDayEndedWhenReady();
	}
}

void AOperationManager::BroadcastDayEndedWhenReady()
{
	// Tutorial outro still pending: wait for it so the black screen does not cut it off
	UTutorialManagerSubsystem* Tutorial = GetTutorial();
	if (Tutorial && Tutorial->IsOutroPending())
	{
		Tutorial->OnTutorialOutroFinished.AddUniqueDynamic(this, &AOperationManager::HandleTutorialOutroFinished);
		return;
	}

	OnBusinessDayEnded.Broadcast();
}

void AOperationManager::HandleTutorialOutroFinished()
{
	if (UTutorialManagerSubsystem* Tutorial = GetTutorial())
	{
		Tutorial->OnTutorialOutroFinished.RemoveDynamic(this, &AOperationManager::HandleTutorialOutroFinished);
	}

	OnBusinessDayEnded.Broadcast();
}

FName AOperationManager::GetCultivationRewardRecipe() const
{
	if (!TimeManagerRef)
	{
		return NAME_None;
	}

	const FName* Reward = CultivationRewardRecipes.Find(TimeManagerRef->GetCurrentDay());
	if (!Reward || Reward->IsNone())
	{
		return NAME_None;
	}

	// Already owned: nothing new to give
	const UProgressionSubsystem* Progression = GetProgression();
	if (Progression && Progression->HasRecipe(*Reward))
	{
		return NAME_None;
	}

	return *Reward;
}

void AOperationManager::ChooseCultivation(bool bCultivate)
{
	// The night choice should never happen while the shop is open
	if (bIsShopOpen)
	{
		return;
	}

	if (bCultivate)
	{
		const FName Reward = GetCultivationRewardRecipe();
		if (!Reward.IsNone())
		{
			if (UProgressionSubsystem* Progression = GetProgression())
			{
				Progression->UnlockRecipe(Reward);
			}
		}
	}

	OnCultivationChosen.Broadcast(bCultivate);
}

void AOperationManager::StartNextDay()
{
	if (bIsShopOpen)
	{
		return;
	}

	const int32 Day = TimeManagerRef ? TimeManagerRef->GetCurrentDay() : 0;

	// Last tutorial day is over: leave the tutorial map instead of starting another day
	if (bIsTutorialStage && Day >= TutorialLastDay)
	{
		// Last tutorial-map day over = the whole tutorial is finished
		if (UTutorialManagerSubsystem* Tutorial = GetTutorial())
		{
			Tutorial->MarkTutorialCompleted();
		}
		OnTutorialStageFinished.Broadcast();
		return;
	}

	ResetDayStats();

	// Jump to next morning, the clock stays still until the player acts
	if (TimeManagerRef && PhaseConfigs.Num() > 0)
	{
		TimeManagerRef->StartNewDayAt(PhaseConfigs[0].StartHour);
	}
}

//void AOperationManager::ConsumeActionTime(EShopTimeAction Action)
//{
//	const float* Minutes = ActionTimeCostMinutes.Find(Action);
//	if (Minutes)
//	{
//		ConsumeTimeMinutes(*Minutes);
//	}
//}
//
//void AOperationManager::ConsumeTimeMinutes(float GameMinutes)
//{
//	// Time only passes while the shop is open and before closing time
//	if (!TimeManagerRef || !bIsShopOpen || bAfterHours)
//	{
//		return;
//	}
//
//	// Guided tutorial day: time does not move on actions, it is fast-forwarded by the tutorial step
//	const UTutorialManagerSubsystem* Tutorial = GetTutorial();
//	if (Tutorial && Tutorial->IsTutorialActive())
//	{
//		return;
//	}
//
//	TimeManagerRef->ConsumeTimeMinutes(GameMinutes);
//}

void AOperationManager::RecordPillSale(FName RecipeID, const FText& PillName, int32 Price)
{
	Price = FMath::Max(0, Price);

	// Same recipe ID = same row; no ID -> match by name
	FSoldPillRecord* Record = TodaySales.FindByPredicate([&](const FSoldPillRecord& R)
		{
			if (!RecipeID.IsNone())
			{
				return R.RecipeID == RecipeID;
			}
			return R.RecipeID.IsNone() && R.PillName.EqualTo(PillName);
		});

	if (!Record)
	{
		FSoldPillRecord NewRecord;
		NewRecord.RecipeID = RecipeID;
		NewRecord.PillName = PillName;
		Record = &TodaySales.Add_GetRef(NewRecord);
	}

	Record->Quantity += 1;
	Record->TotalEarned += Price;
	TodayEarned += Price;

	if (UProgressionSubsystem* Progression = GetProgression())
	{
		Progression->AddSpiritStones(Price);
	}
}

FDayReport AOperationManager::GetDayReport() const
{
	FDayReport Report;
	Report.Day = TimeManagerRef ? TimeManagerRef->GetCurrentDay() : 0;
	Report.SoldPills = TodaySales;
	Report.TotalEarned = TodayEarned;

	for (const FSoldPillRecord& Record : TodaySales)
	{
		Report.TotalPillsSold += Record.Quantity;
	}

	const UProgressionSubsystem* Progression = GetProgression();
	Report.SpiritStonesTotal = Progression ? Progression->GetSpiritStones() : 0;

	// Copy today's counters into the report
	Report.TotalPillsMade = TodayPillsMade;
	Report.CustomersServed = TodayCustomersServed;
	Report.CustomersRejected = TodayCustomersRejected;

	return Report;
}

void AOperationManager::HandleTimeChanged(float NewHour)
{
	if (!bIsShopOpen)
	{
		// Ignore customer order and event when the shop is not opening, but the sun (direct light) will still go on
		return;
	}

	// Closing-soon hint (only once)
	if (!bClosingWarningFired && !bAfterHours && NewHour >= DayEndHour - ClosingWarningHours && NewHour < DayEndHour)
	{
		bClosingWarningFired = true;
		OnShopClosingSoon.Broadcast(ClosingWarningHours * 60.0f);
	}

	const int32 NewPhaseIndex = ResolvePhaseIndexForHour(NewHour);
	if (NewPhaseIndex != CurrentPhaseIndex)
	{
		CurrentPhaseIndex = NewPhaseIndex;
		CurrentPhase = PhaseConfigs[CurrentPhaseIndex].Phase;

		UE_LOG(LogTemp, Warning, TEXT("[OperationManager] Phase changed -> %s, BGM = %s"), *UEnum::GetValueAsString(CurrentPhase), *UEnum::GetValueAsString(PhaseConfigs[CurrentPhaseIndex].PhaseBGM));

		OnShopPhaseChanged.Broadcast(CurrentPhase);
		PlayCurrentPhaseBGM();
		PlayPhaseChangeSFX();
		OnPhaseVisualUpdate(CurrentPhase, PhaseConfigs[CurrentPhaseIndex]);
	}
}

void AOperationManager::HandleHourCapReached(float CappedHour)
{
	// Closing time: don't auto close, just stop new customers and wait for the curtain
	if (!bIsShopOpen || bAfterHours)
	{
		return;
	}

	bAfterHours = true;
	UE_LOG(LogTemp, Log, TEXT("[OperationManager] Closing time reached at %.1f, waiting for the curtain"), CappedHour);

	// Ring the bell so the player knows it is time to close the shop
	PlayClosingTimeSFX();

	OnShopClosingTime.Broadcast();

	// The tutorial step "time fast-forwards" completes on this
	if (UTutorialManagerSubsystem* Tutorial = GetTutorial())
	{
		Tutorial->NotifyAction(TutorialAction_ClosingTime);
	}
}

int32 AOperationManager::ResolvePhaseIndexForHour(float Hour) const
{
	int32 Result = 0;
	for (int32 i = 0; i < PhaseConfigs.Num(); ++i)
	{
		if (PhaseConfigs[i].StartHour <= Hour)
		{
			Result = i;
		}
	}
	return Result;
}

FShopPhaseConfig AOperationManager::GetCurrentPhaseConfig() const
{
	return PhaseConfigs.IsValidIndex(CurrentPhaseIndex) ? PhaseConfigs[CurrentPhaseIndex] : FShopPhaseConfig();
}

void AOperationManager::PlayCurrentPhaseBGM()
{
	UAudioSubsystem* Audio = UAudioSubsystem::Get(this);
	if (!Audio)
	{
		UE_LOG(LogTemp, Warning, TEXT("OperationManager: AudioSubsystem not found"));
		return;
	}

	const ELotehBGM BGM = GetCurrentPhaseConfig().PhaseBGM;
	UE_LOG(LogTemp, Warning, TEXT("[OpMgr] Phase BGM = %s"), *UEnum::GetValueAsString(BGM));

	if (BGM == ELotehBGM::None)
	{
		Audio->StopBGM();
	}
	else
	{
		Audio->PlayBGM(BGM);
	}
}

void AOperationManager::PlayPhaseChangeSFX()
{
	UAudioSubsystem* Audio = UAudioSubsystem::Get(this);
	if (!Audio)
	{
		UE_LOG(LogTemp, Warning, TEXT("OperationManager: AudioSubsystem not found"));
		return;
	}

	if (PhaseChangeSFX == ELotehSFX::None)
	{
		return;
	}

	Audio->PlaySFX2D(PhaseChangeSFX);
}

void AOperationManager::PlayClosingTimeSFX()
{
	if (ClosingTimeSFX == ELotehSFX::None)
	{
		UE_LOG(LogTemp, Warning, TEXT("[OperationManager] ClosingTimeSFX is None, no closing bell. Set it in the OperationManager defaults"));
		return;
	}

	UAudioSubsystem* Audio = UAudioSubsystem::Get(this);
	if (!Audio)
	{
		UE_LOG(LogTemp, Warning, TEXT("OperationManager: AudioSubsystem not found"));
		return;
	}

	Audio->PlaySFX2D(ClosingTimeSFX);
}

void AOperationManager::ResetDayStats()
{
	// Clear everything that belongs to "today"
	TodaySales.Reset();
	TodayEarned = 0;
	TodayPillsMade = 0;
	TodayCustomersServed = 0;
	TodayCustomersRejected = 0;
}

void AOperationManager::RecordPillMade(int32 Amount)
{
	// Ignore zero or negative numbers
	if (Amount > 0)
	{
		TodayPillsMade += Amount;
	}
}

void AOperationManager::RecordCustomerServed()
{
	TodayCustomersServed += 1;
}

void AOperationManager::RecordCustomerRejected()
{
	TodayCustomersRejected += 1;
}