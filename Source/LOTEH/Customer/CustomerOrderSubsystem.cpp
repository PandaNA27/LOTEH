#include "CustomerOrderSubsystem.h"
#include "DialogueSubsystem.h"
#include "OperationManager.h"
#include "TimeManager.h"
#include "PillRecipeData.h"
#include "Engine/DataTable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	// Effect names used in the dialogue CSV
	const FName AcceptEffect(TEXT("AcceptOrder"));
	const FName DeclineEffect(TEXT("DeclineOrder"));

	float GetSessionStartHour(const AOperationManager* OM, EShopPhase Session)
	{
		for (const FShopPhaseConfig& Config : OM->PhaseConfigs)
		{
			if (Config.Phase == Session)
			{
				return Config.StartHour;
			}
		}
		return 0.0f;
	}

	// Session end = next session start, the last = DayEndHour
	float GetSessionEndHour(const AOperationManager* OM, EShopPhase Session)
	{
		for (int32 i = 0; i < OM->PhaseConfigs.Num(); ++i)
		{
			if (OM->PhaseConfigs[i].Phase == Session)
			{
				return OM->PhaseConfigs.IsValidIndex(i + 1) ? OM->PhaseConfigs[i + 1].StartHour : OM->DayEndHour;
			}
		}
		return OM->DayEndHour;
	}
}

UCustomerOrderSubsystem* UCustomerOrderSubsystem::Get(const UObject* WorldContext)
{
	if (!GEngine)
		return nullptr;

	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::LogAndReturnNull);
	if (!World)
		return nullptr;

	UGameInstance* GI = World->GetGameInstance();

	return GI ? GI->GetSubsystem<UCustomerOrderSubsystem>() : nullptr;
}

void UCustomerOrderSubsystem::InitOrderSystem(UDataTable* InOrderDefTable, int32 InMaxFailures, int32 InMaxDeferredPerDay)
{
	OrderDefTable = InOrderDefTable;
	MaxFailures = FMath::Max(1, InMaxFailures);
	MaxDeferredPerDay = FMath::Max(0, InMaxDeferredPerDay);
}

void UCustomerOrderSubsystem::ResetOrderState()
{
	ActiveOrders.Reset();
	DeferredCountByDay.Reset();
	UsedFixedDefs.Reset();
	PendingDefId = NAME_None;
	PendingDecision = EDecision::Unknown;
	HeldOrderId = -1;
	NextOrderId = 1;
	FailureCount = 0;
	bFailureLimitReached = false;
	LastDeliveredPill = FPillOutcome();
	LastDeliveredOrderId = -1;
}

const FCustomerOrderDef* UCustomerOrderSubsystem::FindDef(FName DefId) const
{
	return (OrderDefTable && !DefId.IsNone()) ? OrderDefTable->FindRow<FCustomerOrderDef>(DefId, TEXT("CustomerOrder")) : nullptr;
}

AOperationManager* UCustomerOrderSubsystem::GetOperationManager()
{
	if (CachedOM.IsValid())
	{
		return CachedOM.Get();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AOperationManager* OM = Cast<AOperationManager>(UGameplayStatics::GetActorOfClass(World, AOperationManager::StaticClass()));
	CachedOM = OM;
	return OM;
}

ATimeManager* UCustomerOrderSubsystem::GetTimeManager()
{
	if (CachedTM.IsValid())
	{
		return CachedTM.Get();
	}

	AOperationManager* OM = GetOperationManager();
	ATimeManager* TM = OM ? OM->TimeManagerRef.Get() : nullptr;
	if (TM)
	{
		// Bind once to detect expiry
		TM->OnTimeChanged.AddUniqueDynamic(this, &UCustomerOrderSubsystem::HandleTimeChanged);
		CachedTM = TM;
	}
	return TM;
}

bool UCustomerOrderSubsystem::StartCustomerOrderDialogue(FName DefId, TSubclassOf<UUserWidget> DialogueWidgetClass)
{
	const FCustomerOrderDef* Def = FindDef(DefId);
	UGameInstance* GI = GetGameInstance();
	UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr;

	if (!Def || !Def->DialogueTable || !Dialogue || !PendingDefId.IsNone() || Dialogue->IsDialogueActive())
	{
		return false;
	}

	// Bind first so the end event is never missed
	PendingDefId = DefId;
	PendingDecision = EDecision::Unknown;
	Dialogue->OnDialogueEnded.AddUniqueDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEnded);
	Dialogue->OnDialogueEffect.AddUniqueDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEffect);

	if (!Dialogue->StartDialogue(Def->DialogueTable, Def->StartLineId, DialogueWidgetClass, true))
	{
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEnded);
		Dialogue->OnDialogueEffect.RemoveDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEffect);
		PendingDefId = NAME_None;
		return false;
	}
	return true;
}

void UCustomerOrderSubsystem::HandleDialogueEffect(FName EffectId)
{
	// Only while an order dialogue is playing
	// The latest one wins (so "think again" works)
	if (PendingDefId.IsNone())
	{
		return;
	}

	if (EffectId == AcceptEffect)
	{
		PendingDecision = EDecision::Accepted;
	}
	else if (EffectId == DeclineEffect)
	{
		PendingDecision = EDecision::Declined;
	}
}

void UCustomerOrderSubsystem::HandleDialogueEnded()
{
	UGameInstance* GI = GetGameInstance();
	if (UDialogueSubsystem* Dialogue = GI ? GI->GetSubsystem<UDialogueSubsystem>() : nullptr)
	{
		Dialogue->OnDialogueEnded.RemoveDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEnded);
		Dialogue->OnDialogueEffect.RemoveDynamic(this, &UCustomerOrderSubsystem::HandleDialogueEffect);
	}

	const FName DefId = PendingDefId;
	const EDecision Decision = PendingDecision;
	PendingDefId = NAME_None;
	PendingDecision = EDecision::Unknown;

	const FCustomerOrderDef* Def = FindDef(DefId);

	// Explicit accept > explicit decline > fall back to bAutoAcceptOrder
	const bool bAccept = Def && (Decision == EDecision::Accepted || (Decision == EDecision::Unknown && Def->bAutoAcceptOrder));

	const int32 OrderId = bAccept ? AcceptOrder(DefId) : -1;
	OnCustomerDialogueResolved.Broadcast(DefId, OrderId >= 0, OrderId);
}

int32 UCustomerOrderSubsystem::AcceptOrder(FName DefId)
{
	const FCustomerOrderDef* Def = FindDef(DefId);
	AOperationManager* OM = GetOperationManager();
	ATimeManager* TM = GetTimeManager();

	if (!Def || !OM || !TM)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Order] AcceptOrder failed: def '%s' / OperationManager / TimeManager missing"), *DefId.ToString());
		return -1;
	}

	FCustomerOrder Order;
	Order.OrderId = NextOrderId++;
	Order.DefId = DefId;
	Order.Type = Def->Type;
	Order.Source = Def->Source;
	Order.RequiredRecipe = Def->RequiredRecipe;
	Order.RequiredRecipeID = Def->RequiredRecipe ? Def->RequiredRecipe->RecipeID : NAME_None;
	Order.RequiredRecipeName = Def->RequiredRecipe ? Def->RequiredRecipe->BasePillName : FText::GetEmpty();
	Order.CustomerImage = Def->CustomerImage;

	const int32 Today = TM->GetCurrentDay();
	if (Def->Type == EOrderType::OnSite)
	{
		// On-site: due within the current session
		Order.DueDay = Today;
		Order.DueSession = OM->GetCurrentPhase();
	}
	else if (Def->Type == EOrderType::Deferred)
	{
		// Deferred is fixed: pick up on the next day's Morning
		Order.DueDay = Today + 1;
		Order.DueSession = EShopPhase::Morning;

		// Fixed ones are counted here, random ones were counted when picked
		if (Def->Source == EOrderSource::Fixed)
		{
			++DeferredCountByDay.FindOrAdd(Today);
		}
	}
	else
	{
		// Delivery: from the template
		Order.DueDay = Today + FMath::Max(0, Def->DueDayOffset);
		Order.DueSession = Def->DueSession;
	}

	Order.DueStartAbsHour = Order.DueDay * 24.0f + GetSessionStartHour(OM, Order.DueSession);
	Order.ExpireAbsHour = Order.DueDay * 24.0f + GetSessionEndHour(OM, Order.DueSession);

	ActiveOrders.Add(Order);
	UE_LOG(LogTemp, Log, TEXT("[Order] Accepted #%d (%s) due day %d, expires at abs hour %.1f"), Order.OrderId, *DefId.ToString(), Order.DueDay, Order.ExpireAbsHour);

	OnOrderAdded.Broadcast(Order);
	return Order.OrderId;
}

FName UCustomerOrderSubsystem::PickRandomOrderDef()
{
	if (!OrderDefTable)
	{
		return NAME_None;
	}

	// Whether today's Deferred cap has been reached
	ATimeManager* TM = GetTimeManager();
	const int32 Today = TM ? TM->GetCurrentDay() : 0;
	const int32* DeferredToday = DeferredCountByDay.Find(Today);
	const bool bDeferredFull = DeferredToday && *DeferredToday >= MaxDeferredPerDay;

	TArray<FName> Pool;
	for (const FName& RowName : OrderDefTable->GetRowNames())
	{
		const FCustomerOrderDef* Def = OrderDefTable->FindRow<FCustomerOrderDef>(RowName, TEXT("CustomerOrder"));
		if (!Def || Def->Source != EOrderSource::Random)
		{
			continue;
		}
		if (Def->Type == EOrderType::Deferred && (bDeferredFull || MaxDeferredPerDay <= 0))
		{
			continue;
		}
		Pool.Add(RowName);
	}

	if (Pool.Num() == 0)
	{
		return NAME_None;
	}

	const FName Picked = Pool[FMath::RandRange(0, Pool.Num() - 1)];

	// Reserve a slot as soon as a Deferred is picked
	const FCustomerOrderDef* PickedDef = FindDef(Picked);
	if (PickedDef && PickedDef->Type == EOrderType::Deferred)
	{
		++DeferredCountByDay.FindOrAdd(Today);
	}
	return Picked;
}

TArray<FName> UCustomerOrderSubsystem::ConsumeFixedDefsForSession(int32 Day, EShopPhase Session)
{
	TArray<FName> Result;
	if (!OrderDefTable)
	{
		return Result;
	}

	for (const FName& RowName : OrderDefTable->GetRowNames())
	{
		const FCustomerOrderDef* Def = OrderDefTable->FindRow<FCustomerOrderDef>(RowName, TEXT("CustomerOrder"));
		if (Def && Def->Source == EOrderSource::Fixed && Def->FixedDay == Day && Def->FixedSession == Session && !UsedFixedDefs.Contains(RowName))
		{
			UsedFixedDefs.Add(RowName);
			Result.Add(RowName);
		}
	}
	return Result;
}

TArray<FCustomerOrder> UCustomerOrderSubsystem::ConsumeDueDeferredOrders()
{
	TArray<FCustomerOrder> Result;
	ATimeManager* TM = GetTimeManager();
	if (!TM)
	{
		return Result;
	}

	const float Now = TM->GetCurrentDay() * 24.0f + TM->GetCurrentHour();
	for (FCustomerOrder& Order : ActiveOrders)
	{
		if (Order.Type == EOrderType::Deferred && !Order.bCustomerReturned && Now >= Order.DueStartAbsHour)
		{
			Order.bCustomerReturned = true;
			Result.Add(Order);
		}
	}
	return Result;
}

bool UCustomerOrderSubsystem::DeliverPill(int32 OrderId, const FPillOutcome& Pill, EOrderEndReason& OutReason, int32& OutPayment)
{
	const FCustomerOrder* Found = ActiveOrders.FindByPredicate([OrderId](const FCustomerOrder& O) { return O.OrderId == OrderId; });
	if (!Found)
	{
		return false;
	}

	// Correct only if a named recipe with the same recipe ID (only flavour changed included)
	const bool bCorrect = Pill.OutcomeType == EPillOutcomeType::NamedRecipe && !Found->RequiredRecipeID.IsNone() && Pill.MatchedRecipeID == Found->RequiredRecipeID;

	OutReason = bCorrect ? EOrderEndReason::Delivered : EOrderEndReason::WrongPill;
	OutPayment = FMath::Max(0, Pill.Price); // Customer pays for the pill actually given

	// Remember the pill first: OnOrderEnded listeners (the customer reaction) read it
	LastDeliveredPill = Pill;
	LastDeliveredOrderId = OrderId;

	// Record the sale: updates today's report AND pays spirit stones into the wallet
	AOperationManager* OperationManager = GetOperationManager();
	if (OperationManager)
	{
		OperationManager->RecordPillSale(Pill.MatchedRecipeID, Pill.DisplayName, OutPayment);
	}

	EndOrder(OrderId, OutReason, OutPayment); // Found is invalid after this
	return true;
}

void UCustomerOrderSubsystem::AbandonOrder(int32 OrderId)
{
	EndOrder(OrderId, EOrderEndReason::Abandoned, 0);
}

void UCustomerOrderSubsystem::EndOrder(int32 OrderId, EOrderEndReason Reason, int32 Payment)
{
	const int32 Index = ActiveOrders.IndexOfByPredicate([OrderId](const FCustomerOrder& O) { return O.OrderId == OrderId; });
	if (Index == INDEX_NONE)
	{
		return;
	}

	if (HeldOrderId == OrderId)
	{
		HeldOrderId = -1;
	}

	// Copy then remove, so listeners see the updated list
	const FCustomerOrder Ended = ActiveOrders[Index];
	ActiveOrders.RemoveAt(Index);

	if (Reason == EOrderEndReason::Delivered)
	{
		DayIncome += Payment;
	}

	// Record today's customer result for the Day Report
	// GetOperationManager() can return null (e.g. the level is being unloaded), so always check it first
	if (AOperationManager* OperationManager = GetOperationManager())
	{
		if (Reason == EOrderEndReason::Delivered)
		{
			// The pill matched the order -> served
			OperationManager->RecordCustomerServed();
		}
		else
		{
			// Everything else counts as rejected: WrongPill, Abandoned, Expired
			OperationManager->RecordCustomerRejected();
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[Order] Ended #%d reason=%s payment=%d"), OrderId, *UEnum::GetValueAsString(Reason), Payment);
	OnOrderEnded.Broadcast(Ended, Reason, Payment);

	if (Reason != EOrderEndReason::Delivered)
	{
		++FailureCount;
		UE_LOG(LogTemp, Log, TEXT("[Order] Failure count = %d / %d"), FailureCount, MaxFailures);
		OnFailureCountChanged.Broadcast(FailureCount);

		if (!bFailureLimitReached && FailureCount >= MaxFailures)
		{
			bFailureLimitReached = true;
			OnFailureLimitReached.Broadcast();
		}
	}
}

void UCustomerOrderSubsystem::HandleTimeChanged(float NewHour)
{
	if (ActiveOrders.Num() == 0)
	{
		return;
	}

	ATimeManager* TM = CachedTM.Get();
	if (!TM)
	{
		return;
	}

	const float Now = TM->GetCurrentDay() * 24.0f + NewHour;

	TArray<int32> ExpiredIds;
	for (const FCustomerOrder& Order : ActiveOrders)
	{
		if (Now < Order.ExpireAbsHour)
		{
			continue;
		}

		// A customer waiting at the counter never leaves on their own
		// The order lasts until the pill is delivered or the player refuses
		if (Order.OrderId == HeldOrderId)
		{
			continue;
		}

		// A deferred customer who already came back to the shop (maybe still waiting in the queue)
		// also never leaves on their own, otherwise the player fails an order for a customer
		// they never even met. It ends when the pill is delivered or the player refuses
		if (Order.Type == EOrderType::Deferred && Order.bCustomerReturned)
		{
			continue;
		}

		ExpiredIds.Add(Order.OrderId);
	}

	for (const int32 Id : ExpiredIds)
	{
		EndOrder(Id, EOrderEndReason::Expired, 0);
	}
}

TArray<FCustomerOrder> UCustomerOrderSubsystem::GetActiveOrdersOfType(EOrderType Type) const
{
	return ActiveOrders.FilterByPredicate([Type](const FCustomerOrder& O) { return O.Type == Type; });
}

bool UCustomerOrderSubsystem::GetOrderById(int32 OrderId, FCustomerOrder& OutOrder) const
{
	if (const FCustomerOrder* Found = ActiveOrders.FindByPredicate([OrderId](const FCustomerOrder& O) { return O.OrderId == OrderId; }))
	{
		OutOrder = *Found;
		return true;
	}
	return false;
}

bool UCustomerOrderSubsystem::GetOrderDef(FName DefId, FCustomerOrderDef& OutDef) const
{
	if (const FCustomerOrderDef* Def = FindDef(DefId))
	{
		OutDef = *Def;
		return true;
	}
	return false;
}