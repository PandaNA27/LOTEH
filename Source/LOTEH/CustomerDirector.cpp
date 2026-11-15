#include "CustomerDirector.h"
#include "CustomerOrderSubsystem.h"
#include "DialogueSubsystem.h"
#include "OperationManager.h"
#include "TimeManager.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ACustomerDirector::ACustomerDirector()
{
	PrimaryActorTick.bCanEverTick = false;
}

// =====================================================================
// Lifecycle
// =====================================================================
void ACustomerDirector::BeginPlay()
{
	Super::BeginPlay();

	UGameInstance* GI = GetGameInstance();
	OrderSubsystem = GI ? GI->GetSubsystem<UCustomerOrderSubsystem>() : nullptr;

	if (!OperationManagerRef)
	{
		OperationManagerRef = Cast<AOperationManager>(UGameplayStatics::GetActorOfClass(this, AOperationManager::StaticClass()));
	}
	if (!TimeManagerRef && OperationManagerRef)
	{
		TimeManagerRef = OperationManagerRef->TimeManagerRef;
	}

	if (!OrderSubsystem || !OperationManagerRef || !TimeManagerRef)
	{
		UE_LOG(LogTemp, Warning, TEXT("[CustomerDirector] Missing OrderSubsystem / OperationManager / TimeManager, director disabled"));
		return;
	}

	OrderSubsystem->InitOrderSystem(OrderDefTable, MaxFailures, MaxDeferredPerDay);

	OrderSubsystem->OnCustomerDialogueResolved.AddUniqueDynamic(this, &ACustomerDirector::HandleDialogueResolved);
	OrderSubsystem->OnOrderEnded.AddUniqueDynamic(this, &ACustomerDirector::HandleOrderEnded);
	OrderSubsystem->OnFailureLimitReached.AddUniqueDynamic(this, &ACustomerDirector::HandleFailureLimitReached);

	OperationManagerRef->OnShopOpened.AddUniqueDynamic(this, &ACustomerDirector::HandleShopOpened);
	OperationManagerRef->OnShopClosed.AddUniqueDynamic(this, &ACustomerDirector::HandleShopClosed);
	OperationManagerRef->OnShopPhaseChanged.AddUniqueDynamic(this, &ACustomerDirector::HandlePhaseChanged);
	OperationManagerRef->OnShopClosingTime.AddUniqueDynamic(this, &ACustomerDirector::HandleClosingTime);

	TimeManagerRef->OnTimeChanged.AddUniqueDynamic(this, &ACustomerDirector::HandleTimeChanged);
	TimeManagerRef->OnNewDayStarted.AddUniqueDynamic(this, &ACustomerDirector::HandleNewDayStarted);

	// Tutorial is day 0, the real game starts at day 1
	bTutorialStage = !OrderSubsystem->IsTutorialCompleted();
	if (bTutorialStage)
	{
		TimeManagerRef->SetCurrentDay(0);
		if (OperationManagerRef->PhaseConfigs.Num() > 0)
		{
			TimeManagerRef->SetTimeOfDay(OperationManagerRef->PhaseConfigs[0].StartHour);
		}
		TimeManagerRef->SetClockSpeedMultiplier(TutorialClockSpeedMultiplier);
	}
	else
	{
		TimeManagerRef->SetClockSpeedMultiplier(1.0f);
	}
}

void ACustomerDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Subsystems outlive the level, unbind on exit
	if (OrderSubsystem)
	{
		OrderSubsystem->OnCustomerDialogueResolved.RemoveDynamic(this, &ACustomerDirector::HandleDialogueResolved);
		OrderSubsystem->OnOrderEnded.RemoveDynamic(this, &ACustomerDirector::HandleOrderEnded);
		OrderSubsystem->OnFailureLimitReached.RemoveDynamic(this, &ACustomerDirector::HandleFailureLimitReached);
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
		}
	}

	Super::EndPlay(EndPlayReason);
}

float ACustomerDirector::GetNowAbsHour() const
{
	return TimeManagerRef ? TimeManagerRef->GetCurrentDay() * 24.0f + TimeManagerRef->GetCurrentHour() : 0.0f;
}

UTexture2D* ACustomerDirector::GetCurrentCustomerImage() const
{
	FCustomerOrderDef Def;
	if (bHasVisit && OrderSubsystem && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		return Def.CustomerImage;
	}
	return nullptr;
}

// Read from the GameInstance subsystem directly, so it does not depend on BeginPlay order
bool ACustomerDirector::IsTutorialStage() const
{
	if (const UGameInstance* GI = GetGameInstance())
	{
		if (const UCustomerOrderSubsystem* Sub = GI->GetSubsystem<UCustomerOrderSubsystem>())
		{
			return !Sub->IsTutorialCompleted();
		}
	}
	return bTutorialStage;
}

FText ACustomerDirector::GetCurrentCustomerName() const
{
	FCustomerOrderDef Def;
	if (bHasVisit && OrderSubsystem && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		return Def.CustomerName;
	}
	return FText::GetEmpty();

}
// =====================================================================
// Shop events
// =====================================================================
void ACustomerDirector::HandleShopOpened()
{
	if (bTutorialStage || !OrderSubsystem)
	{
		return; // The tutorial is driven by TutorialManager
	}

	const float Now = GetNowAbsHour();
	NextVisitAbsHour = Now + MinGapBetweenCustomersHours; // A short breather for the player
	ScheduleNextFiller(Now);
	RefreshQueue();
}

void ACustomerDirector::HandlePhaseChanged(EShopPhase NewPhase)
{
	if (bTutorialStage)
	{
		return;
	}

	// New session: queue the newly due fixed customers
	RefreshQueue();
}

void ACustomerDirector::HandleClosingTime()
{
	if (bTutorialStage)
	{
		return;
	}

	// Closing time: no more fillers
	// already-due fixed customers still come in one by one
	if (!bHasVisit)
	{
		GetWorldTimerManager().SetTimer(NextVisitHandle, this, &ACustomerDirector::TryStartNextVisit, FMath::Max(0.1f, AfterHoursNextVisitDelay), false);
	}
}

void ACustomerDirector::HandleShopClosed()
{
	// Closed: clear whatever is left over
	GetWorldTimerManager().ClearTimer(NextVisitHandle);
	GetWorldTimerManager().ClearTimer(DialogueRetryHandle);

	VisitQueue.Reset();
	bHasVisit = false;
	VisitState = EVisitState::None;
	CurrentVisit = FCustomerVisit();
	bRefusing = false;

	if (OrderSubsystem)
	{
		OrderSubsystem->ClearHeldOrder();
	}
}

void ACustomerDirector::HandleNewDayStarted(int32 NewDay)
{
	FillerCountToday = 0;

	// New day: the day income starts from 0 again
	if (OrderSubsystem)
	{
		OrderSubsystem->ResetDayIncome();
	}
}

void ACustomerDirector::HandleFailureLimitReached()
{
	// Bad ending: no more customers, the clock stops. Blueprint shows the game over screen
	bGameOver = true;
	GetWorldTimerManager().ClearTimer(NextVisitHandle);
	GetWorldTimerManager().ClearTimer(DialogueRetryHandle);
	VisitQueue.Reset();

	if (TimeManagerRef)
	{
		TimeManagerRef->SetClockRunning(false);
	}
}

void ACustomerDirector::HandleTimeChanged(float NewHour)
{
	if (bTutorialStage || bHasVisit)
	{
		return;
	}
	TryStartNextVisit();
}

// =====================================================================
// Scheduling
// =====================================================================
void ACustomerDirector::RefreshQueue()
{
	if (!OrderSubsystem || !OperationManagerRef || !TimeManagerRef || !OperationManagerRef->CanReceiveCustomerOrders())
	{
		return;
	}

	// 1.Deferred customers due to return
	for (const FCustomerOrder& Order : OrderSubsystem->ConsumeDueDeferredOrders())
	{
		FCustomerVisit Visit;
		Visit.Kind = ECustomerVisitKind::DeferredPickup;
		Visit.DefId = Order.DefId;
		Visit.OrderId = Order.OrderId;
		Visit.bIsFixed = (Order.Source == EOrderSource::Fixed);
		Visit.ArriveAbsHour = Order.DueStartAbsHour;
		EnqueueVisit(Visit);
	}

	// 2.Due fixed customers (including ones skipped earlier)
	const int32 Day = TimeManagerRef->GetCurrentDay();
	for (const FName& DefId : OrderSubsystem->ConsumeFixedDefsForSession(Day, OperationManagerRef->GetCurrentPhase()))
	{
		FCustomerOrderDef Def;
		if (!OrderSubsystem->GetOrderDef(DefId, Def))
		{
			continue;
		}

		// Delivery orders don't come in, the crane flies in
		if (Def.Type == EOrderType::Delivery)
		{
			DeliverByCrane(DefId);
			continue;
		}

		float SessionStart = 0.0f;
		for (const FShopPhaseConfig& Config : OperationManagerRef->PhaseConfigs)
		{
			if (Config.Phase == Def.FixedSession)
			{
				SessionStart = Config.StartHour;
				break;
			}
		}

		FCustomerVisit Visit;
		Visit.Kind = ECustomerVisitKind::NewOrder;
		Visit.DefId = DefId;
		Visit.bIsFixed = true;
		Visit.ArriveAbsHour = Def.FixedDay * 24.0f + (Def.FixedArrivalHour >= 0.0f ? Def.FixedArrivalHour : SessionStart);
		EnqueueVisit(Visit);
	}

	TryStartNextVisit();
}

void ACustomerDirector::EnqueueVisit(const FCustomerVisit& Visit)
{
	// Sorted by arrival time, FIFO for ties
	int32 InsertAt = VisitQueue.Num();
	for (int32 i = 0; i < VisitQueue.Num(); ++i)
	{
		if (VisitQueue[i].ArriveAbsHour > Visit.ArriveAbsHour)
		{
			InsertAt = i;
			break;
		}
	}
	VisitQueue.Insert(Visit, InsertAt);

	// Register: closing is blocked while someone is queued
	OperationManagerRef->RegisterPendingCustomer();
}

void ACustomerDirector::TryStartNextVisit()
{
	if (bGameOver || bTutorialStage || bHasVisit || !OrderSubsystem || !OperationManagerRef || !TimeManagerRef)
	{
		return;
	}
	if (!OperationManagerRef->IsShopOpen())
	{
		return;
	}

	const bool bAfterHours = OperationManagerRef->IsAfterHours();
	const float Now = GetNowAbsHour();

	// After closing time the clock is frozen, ignore gaps and arrival times
	if (!bAfterHours && Now < NextVisitAbsHour)
	{
		return;
	}

	while (VisitQueue.Num() > 0)
	{
		if (!bAfterHours && Now < VisitQueue[0].ArriveAbsHour)
		{
			return; // Fixed customer not due yet, don't squeeze a filler in
		}

		const FCustomerVisit Visit = VisitQueue[0];
		VisitQueue.RemoveAt(0);

		// A pickup order may have expired while queued
		FCustomerOrder Tmp;
		if (Visit.Kind == ECustomerVisitKind::DeferredPickup && !OrderSubsystem->GetOrderById(Visit.OrderId, Tmp))
		{
			OperationManagerRef->UnregisterPendingCustomer();
			continue;
		}

		BeginVisit(Visit);
		return;
	}

	TryStartFiller(Now);
}

void ACustomerDirector::ScheduleNextFiller(float NowAbs)
{
	const float Multiplier = FMath::Max(0.1f, OperationManagerRef ? OperationManagerRef->GetCurrentPhaseConfig().CustomerFrequencyMultiplier : 1.0f);
	const float MaxInterval = FMath::Max(FillerMinIntervalHours, FillerMaxIntervalHours);
	NextFillerAbsHour = NowAbs + FMath::FRandRange(FillerMinIntervalHours, MaxInterval) / Multiplier;
}

void ACustomerDirector::TryStartFiller(float NowAbs)
{
	// Random fillers: open hours only, capped per day
	if (OperationManagerRef->IsAfterHours() || !OperationManagerRef->CanReceiveCustomerOrders())
	{
		return;
	}
	if (FillerCountToday >= MaxFillersPerDay || NowAbs < NextFillerAbsHour)
	{
		return;
	}

	ScheduleNextFiller(NowAbs);

	const FName DefId = OrderSubsystem->PickRandomOrderDef();
	FCustomerOrderDef Def;
	if (DefId.IsNone() || !OrderSubsystem->GetOrderDef(DefId, Def))
	{
		return;
	}

	++FillerCountToday;

	if (Def.Type == EOrderType::Delivery)
	{
		DeliverByCrane(DefId);
		return;
	}

	FCustomerVisit Visit;
	Visit.Kind = ECustomerVisitKind::NewOrder;
	Visit.DefId = DefId;
	Visit.bIsFixed = false;
	Visit.ArriveAbsHour = NowAbs;

	OperationManagerRef->RegisterPendingCustomer();
	BeginVisit(Visit);
}

void ACustomerDirector::DeliverByCrane(FName DefId)
{
	// Crane order: auto accept, Blueprint plays the cutscene
	const int32 OrderId = OrderSubsystem->AcceptOrder(DefId);
	FCustomerOrder Order;
	if (OrderId >= 0 && OrderSubsystem->GetOrderById(OrderId, Order))
	{
		OnPaperCraneArrived(Order);
	}
}

// =====================================================================
// Visit flow
// =====================================================================
void ACustomerDirector::BeginVisit(const FCustomerVisit& Visit)
{
	CurrentVisit = Visit;
	bHasVisit = true;
	VisitState = EVisitState::Arriving;
	DialogueRetryCount = 0;

	FCustomerOrderDef Def;
	if (!OrderSubsystem->GetOrderDef(Visit.DefId, Def))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Def '%s' not found, skipping visit"), *Visit.DefId.ToString());
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	// Keep last: the default implementation runs the rest synchronously
	const FCustomerVisit VisitCopy = CurrentVisit;
	SpawnCustomer(VisitCopy, Def);
}

void ACustomerDirector::SpawnCustomer_Implementation(const FCustomerVisit& Visit, const FCustomerOrderDef& Def)
{
	NotifyCustomerReady();
}

void ACustomerDirector::NotifyCustomerReady()
{
	if (!bHasVisit || VisitState != EVisitState::Arriving)
	{
		return;
	}

	if (CurrentVisit.Kind == ECustomerVisitKind::NewOrder)
	{
		StartOrderDialogue();
		return;
	}

	// Pickup: wait for the pill, say the return line if any
	VisitState = EVisitState::WaitingForPill;
	OrderSubsystem->SetHeldOrder(CurrentVisit.OrderId);

	FCustomerOrderDef Def;
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;
	if (Dialogue && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def) && Def.DialogueTable && !Def.ReturnLineId.IsNone() && !Dialogue->IsDialogueActive())
	{
		Dialogue->StartDialogue(Def.DialogueTable, Def.ReturnLineId, DialogueWidgetClass, true);
	}
}

void ACustomerDirector::StartOrderDialogue()
{
	if (!bHasVisit || VisitState != EVisitState::Arriving)
	{
		return;
	}

	FCustomerOrderDef Def;
	if (!OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def))
	{
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	// No dialogue table: accept straight away
	if (!Def.DialogueTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Def '%s' has no DialogueTable, auto accepting"), *CurrentVisit.DefId.ToString());
		VisitState = EVisitState::Ordering;
		const int32 OrderId = OrderSubsystem->AcceptOrder(CurrentVisit.DefId);
		HandleDialogueResolved(CurrentVisit.DefId, OrderId >= 0, OrderId);
		return;
	}

	if (OrderSubsystem->StartCustomerOrderDialogue(CurrentVisit.DefId, DialogueWidgetClass))
	{
		VisitState = EVisitState::Ordering;
		return;
	}

	// Dialogue system is busy, retry shortly
	if (++DialogueRetryCount > MaxDialogueRetries)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Director] Could not start dialogue for '%s', customer leaves"), *CurrentVisit.DefId.ToString());
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}
	GetWorldTimerManager().SetTimer(DialogueRetryHandle, this, &ACustomerDirector::StartOrderDialogue, DialogueRetrySeconds, false);
}

void ACustomerDirector::HandleDialogueResolved(FName DefId, bool bAccepted, int32 OrderId)
{
	if (!bHasVisit || VisitState != EVisitState::Ordering || CurrentVisit.DefId != DefId)
	{
		return;
	}

	// Player declined: the customer leaves on their own
	if (!bAccepted)
	{
		BeginLeaving(ECustomerLeaveReason::Declined);
		return;
	}

	CurrentVisit.OrderId = OrderId;

	FCustomerOrder Order;
	if (OrderSubsystem->GetOrderById(OrderId, Order) && Order.Type == EOrderType::OnSite)
	{
		// On-site: the customer waits until delivered, expired or refused
		VisitState = EVisitState::WaitingForPill;
		OrderSubsystem->SetHeldOrder(OrderId);
	}
	else
	{
		// Deferred: leaves after ordering
		BeginLeaving(ECustomerLeaveReason::Ordered);
	}
}

void ACustomerDirector::HandleOrderEnded(const FCustomerOrder& Order, EOrderEndReason Reason, int32 Payment)
{
	if (Order.OrderId < 0)
	{
		return;
	}

	// A queued pickup whose order already ended doesn't need to come
	for (int32 i = VisitQueue.Num() - 1; i >= 0; --i)
	{
		if (VisitQueue[i].OrderId == Order.OrderId)
		{
			VisitQueue.RemoveAt(i);
			OperationManagerRef->UnregisterPendingCustomer();
		}
	}

	if (!bHasVisit || CurrentVisit.OrderId != Order.OrderId || VisitState != EVisitState::WaitingForPill)
	{
		return;
	}

	ECustomerLeaveReason Leave = ECustomerLeaveReason::Delivered;
	switch (Reason)
	{
	case EOrderEndReason::Delivered:
		Leave = ECustomerLeaveReason::Delivered;
		break;

	case EOrderEndReason::WrongPill:
		Leave = ECustomerLeaveReason::WrongPill;
		break;

	case EOrderEndReason::Expired:
		Leave = ECustomerLeaveReason::Expired;
		break;

	case EOrderEndReason::Abandoned:
		Leave = ECustomerLeaveReason::Abandoned;
		break;
	}
	BeginLeaving(Leave);
}

void ACustomerDirector::BeginLeaving(ECustomerLeaveReason Reason)
{
	if (!bHasVisit || VisitState == EVisitState::Leaving)
	{
		return;
	}

	VisitState = EVisitState::Leaving;
	OrderSubsystem->ClearHeldOrder();

	// Keep last: the default implementation calls NotifyCustomerLeft right away
	const FCustomerVisit VisitCopy = CurrentVisit;
	CustomerLeave(VisitCopy, Reason);
}

void ACustomerDirector::CustomerLeave_Implementation(const FCustomerVisit& Visit, ECustomerLeaveReason Reason)
{
	NotifyCustomerLeft();
}

void ACustomerDirector::NotifyCustomerLeft()
{
	if (!bHasVisit || VisitState != EVisitState::Leaving)
	{
		return;
	}

	bHasVisit = false;
	VisitState = EVisitState::None;
	CurrentVisit = FCustomerVisit();
	bRefusing = false;

	OperationManagerRef->UnregisterPendingCustomer();

	NextVisitAbsHour = GetNowAbsHour() + MinGapBetweenCustomersHours;

	// Clock is frozen after closing time, use a real-time timer for the next one
	if (OperationManagerRef->IsAfterHours())
	{
		GetWorldTimerManager().SetTimer(NextVisitHandle, this, &ACustomerDirector::TryStartNextVisit, FMath::Max(0.1f, AfterHoursNextVisitDelay), false);
	}
}

// =====================================================================
// Player refuses to trade
// =====================================================================
void ACustomerDirector::RefuseCurrentCustomer()
{
	if (!bHasVisit || VisitState != EVisitState::WaitingForPill || bRefusing)
	{
		return;
	}

	bRefusing = true;

	FCustomerOrderDef Def;
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;

	// Play the refuse line first if there is one, then settle
	if (Dialogue && OrderSubsystem->GetOrderDef(CurrentVisit.DefId, Def) && Def.DialogueTable && !Def.RefuseLineId.IsNone() && !Dialogue->IsDialogueActive())
	{
		Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
		if (Dialogue->StartDialogue(Def.DialogueTable, Def.RefuseLineId, DialogueWidgetClass, true))
		{
			return;
		}
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
	}

	FinishRefuse();
}

void ACustomerDirector::HandleRefuseDialogueEnded()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UDialogueSubsystem* Dialogue = GI->GetSubsystem<UDialogueSubsystem>())
		{
			Dialogue->OnDialogueEnded.RemoveDynamic(this, &ACustomerDirector::HandleRefuseDialogueEnded);
		}
	}
	FinishRefuse();
}

void ACustomerDirector::FinishRefuse()
{
	if (!bHasVisit || VisitState != EVisitState::WaitingForPill)
	{
		bRefusing = false;
		return;
	}

	// The order ends as Abandoned (counts as a failure) -> HandleOrderEnded makes the customer leave
	OrderSubsystem->AbandonOrder(CurrentVisit.OrderId);
}

// =====================================================================
// Tutorial wrap-up
// =====================================================================
// Flow:
// 1.steps done, outro dialogue ends (Blueprint knows, it plays the leave animation itself)
// 2.Blueprint calls NotifyTutorialCustomerLeft when the customer has left
// 3.time fast-forwards to closing
// 4.auto close (curtain)
// 5.day 1 at 6:00
// 6.tell Blueprint to refresh the level
void ACustomerDirector::NotifyTutorialCustomerLeft()
{
	if (!bTutorialStage || bTutorialWrapUp || !TimeManagerRef || !OperationManagerRef)
	{
		return;
	}
	bTutorialWrapUp = true;

	// Smoothly fast-forward to closing time (not a jump)
	TimeManagerRef->OnFastForwardFinished.AddUniqueDynamic(this, &ACustomerDirector::HandleFastForwardFinished);
	TimeManagerRef->FastForwardToHour(OperationManagerRef->DayEndHour, TutorialFastForwardSeconds);
}

void ACustomerDirector::HandleFastForwardFinished()
{
	if (!bTutorialStage || !bTutorialWrapUp)
	{
		return;
	}

	TimeManagerRef->OnFastForwardFinished.RemoveDynamic(this, &ACustomerDirector::HandleFastForwardFinished);

	// The tutorial closes the shop directly, no night choice
	OperationManagerRef->ForceCloseShop(false);

	GetWorldTimerManager().SetTimer(TutorialEndHandle, this, &ACustomerDirector::FinishTutorialStage, FMath::Max(0.1f, TutorialEndDelaySeconds), false);
}

void ACustomerDirector::FinishTutorialStage()
{
	bTutorialStage = false;
	bTutorialWrapUp = false;

	OrderSubsystem->MarkTutorialCompleted();
	TimeManagerRef->SetClockSpeedMultiplier(1.0f);

	// Day 0 -> day 1 at 6:00, clock stopped until the player opens the shop again
	const float OpenHour = OperationManagerRef->PhaseConfigs.Num() > 0 ? OperationManagerRef->PhaseConfigs[0].StartHour : 6.0f;
	TimeManagerRef->StartNewDayAt(OpenHour);

	// Blueprint refreshes the level here (the completed flag persists)
	OnTutorialStageFinished.Broadcast();
}