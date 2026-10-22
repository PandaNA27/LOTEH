#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "CustomerOrderTypes.h"
#include "PillTypes.h"
#include "CustomerOrderSubsystem.generated.h"

class UDataTable;
class UUserWidget;
class AOperationManager;
class ATimeManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOrderAdded, const FCustomerOrder&, Order);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnOrderEnded, const FCustomerOrder&, Order, EOrderEndReason, Reason, int32, Payment);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOrderFailureCountChanged, int32, FailureCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnOrderFailureLimitReached);

UCLASS()
class LOTEH_API UCustomerOrderSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UCustomerOrderSubsystem* Get(const UObject* WorldContext);

	// Call once at start: order table + failure limit
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	void InitOrderSystem(UDataTable* InOrderDefTable, int32 InMaxFailures = 5, int32 InMaxDeferredPerDay = 2);

	// ---------- Create orders ----------
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	bool StartCustomerOrderDialogue(FName DefId, TSubclassOf<UUserWidget> DialogueWidgetClass);

	// Accept directly (delivery orders / pickup orders), returns OrderId, -1 on failure
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	int32 AcceptOrder(FName DefId);

	// Endless Mode: pick a random template, None if empty
	// No Deferred picks once today's cap is reached
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	FName PickRandomOrderDef();

	// Fixed defs due this session (returned once only)
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	TArray<FName> ConsumeFixedDefsForSession(int32 Day, EShopPhase Session);

	// Deferred customers who should return now (returned once only)
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	TArray<FCustomerOrder> ConsumeDueDeferredOrders();

	// ---------- Delivery ----------
	// Hand over a pill: false = order not found; Payment = the pill's own price
	UFUNCTION(BlueprintCallable, Category = "Customer Order")
	bool DeliverPill(int32 OrderId, const FPillOutcome& Pill, EOrderEndReason& OutReason, int32& OutPayment);

	// ---------- Queries ----------
	UFUNCTION(BlueprintPure, Category = "Customer Order")
	TArray<FCustomerOrder> GetActiveOrders() const { return ActiveOrders; }

	UFUNCTION(BlueprintPure, Category = "Customer Order")
	TArray<FCustomerOrder> GetActiveOrdersOfType(EOrderType Type) const;

	UFUNCTION(BlueprintPure, Category = "Customer Order")
	bool GetOrderById(int32 OrderId, FCustomerOrder& OutOrder) const;

	UFUNCTION(BlueprintPure, Category = "Customer Order")
	bool GetOrderDef(FName DefId, FCustomerOrderDef& OutDef) const;

	UFUNCTION(BlueprintPure, Category = "Customer Order")
	int32 GetFailureCount() const { return FailureCount; }

	// ---------- Events ----------
	UPROPERTY(BlueprintAssignable, Category = "Customer Order|Events")
	FOnOrderAdded OnOrderAdded;

	// Order ended (delivered / wrong / expired)
	UPROPERTY(BlueprintAssignable, Category = "Customer Order|Events")
	FOnOrderEnded OnOrderEnded;

	UPROPERTY(BlueprintAssignable, Category = "Customer Order|Events")
	FOnOrderFailureCountChanged OnFailureCountChanged;

	// Failure limit reached, the bad ending listens to this
	UPROPERTY(BlueprintAssignable, Category = "Customer Order|Events")
	FOnOrderFailureLimitReached OnFailureLimitReached;

private:
	UFUNCTION()
	void HandleTimeChanged(float NewHour);

	UFUNCTION()
	void HandleDialogueEnded();

	const FCustomerOrderDef* FindDef(FName DefId) const;
	AOperationManager* GetOperationManager();
	ATimeManager* GetTimeManager();
	void EndOrder(int32 OrderId, EOrderEndReason Reason, int32 Payment);

	UPROPERTY()
	TObjectPtr<UDataTable> OrderDefTable;

	UPROPERTY()
	TArray<FCustomerOrder> ActiveOrders;

	TWeakObjectPtr<AOperationManager> CachedOM;
	TWeakObjectPtr<ATimeManager> CachedTM;

	// Deferred orders assigned per day: Day -> count
	TMap<int32, int32> DeferredCountByDay;
	int32 MaxDeferredPerDay = 2;

	TSet<FName> UsedFixedDefs;
	FName PendingDefId = NAME_None; // def whose dialogue is playing

	int32 NextOrderId = 1;
	int32 FailureCount = 0;
	int32 MaxFailures = 5;
	bool bFailureLimitReached = false;
};