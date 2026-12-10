#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "OperationManager.h" // EShopPhase
#include "CustomerOrderTypes.generated.h"

class UPillRecipeData;
class UTexture2D;

UENUM(BlueprintType)
enum class EOrderType : uint8
{
	OnSite   UMETA(DisplayName = "OnSite"), // Player have to deliver within the current session
	Deferred UMETA(DisplayName = "Deferred"), // Customer will returns in a later session
	Delivery UMETA(DisplayName = "Delivery") // Paper crane order, pet delivers
};

UENUM(BlueprintType)
enum class EOrderSource : uint8
{
	Fixed  UMETA(DisplayName = "Fixed"),  // main storyline
	Random UMETA(DisplayName = "Random")  // random pool
};

UENUM(BlueprintType)
enum class EOrderEndReason : uint8
{
	Delivered UMETA(DisplayName = "Delivered"), // correct pill
	WrongPill UMETA(DisplayName = "WrongPill"), // wrong pill
	Expired   UMETA(DisplayName = "Expired"), // timed out
	Abandoned UMETA(DisplayName = "Abandoned") // player refused to trade
};

UENUM(BlueprintType)
enum class ECustomerLeaveReason : uint8
{
	Ordered   UMETA(DisplayName = "Ordered"), // Placed a deferred order and leaves
	Delivered UMETA(DisplayName = "Delivered"), // Got the pill
	Declined  UMETA(DisplayName = "Declined"), // Player declined the order
	WrongPill UMETA(DisplayName = "WrongPill"),
	Expired   UMETA(DisplayName = "Expired"),
	Abandoned UMETA(DisplayName = "Abandoned"),
	MerchantDone UMETA(DisplayName = "MerchantDone") // The merchant finished his business
};

UENUM(BlueprintType)
enum class ECustomerVisitKind : uint8
{
	NewOrder       UMETA(DisplayName = "NewOrder"), // Comes to place an order
	DeferredPickup UMETA(DisplayName = "DeferredPickup"), // Comes back to pick up
	Merchant       UMETA(DisplayName = "Merchant") // The merchant (panda) comes to sell ingredients
};

// One row = one order template, Row Name = DefId
USTRUCT(BlueprintType)
struct FCustomerOrderDef : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order")
	EOrderSource Source = EOrderSource::Random;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order")
	EOrderType Type = EOrderType::OnSite;

	// Recipe the customer wants
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order")
	TObjectPtr<UPillRecipeData> RequiredRecipe = nullptr;

	// Customer appearance image
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order")
	TObjectPtr<UTexture2D> CustomerImage = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order")
	FText CustomerName;

	// Order request dialogue
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Dialogue")
	TObjectPtr<UDataTable> DialogueTable = nullptr;

	// Order request start line
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Dialogue")
	FName StartLineId;

	// Line when a deferred customer returns, empty = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Dialogue")
	FName ReturnLineId;

	// "Sorry, no materials" line, empty = none
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Dialogue")
	FName RefuseLineId;

	// Auto accept after dialogue, turn off for future choices
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Dialogue")
	bool bAutoAcceptOrder = true;

	// Fixed order source only: which day & session it appears
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Fixed")
	int32 FixedDay = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Fixed")
	EShopPhase FixedSession = EShopPhase::Morning;

	// Fixed order source only: arrival hour, -1 = at session start
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Fixed")
	float FixedArrivalHour = -1.0f;

	// Deferred ignores these, it is fixed to next day's Morning
	// Delivery only: days after accepting (0 = same day) and the due session
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Due")
	int32 DueDayOffset = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Order|Due")
	EShopPhase DueSession = EShopPhase::Noon;
};

// Runtime order (shown in the journal tab)
USTRUCT(BlueprintType)
struct FCustomerOrder
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	int32 OrderId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	FName DefId;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	EOrderType Type = EOrderType::OnSite;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	EOrderSource Source = EOrderSource::Random;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	TObjectPtr<UPillRecipeData> RequiredRecipe = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	FName RequiredRecipeID;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	FText RequiredRecipeName;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	TObjectPtr<UTexture2D> CustomerImage = nullptr;

	// Due day & session, for the tab text
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	int32 DueDay = 1;

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	EShopPhase DueSession = EShopPhase::Morning;

	// Absolute time = Day*24 + Hour
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	float DueStartAbsHour = 0.0f; // due session start

	UPROPERTY(BlueprintReadOnly, Category = "Order")
	float ExpireAbsHour = 0.0f; // due session end = expired

	// Has the Deferred customer already returned
	UPROPERTY(BlueprintReadOnly, Category = "Order")
	bool bCustomerReturned = false;
};

// One customer visit (queue entry)
USTRUCT(BlueprintType)
struct FCustomerVisit
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Visit")
	ECustomerVisitKind Kind = ECustomerVisitKind::NewOrder;

	UPROPERTY(BlueprintReadOnly, Category = "Visit")
	FName DefId;

	// Known for pickups; set after accepting for new orders
	UPROPERTY(BlueprintReadOnly, Category = "Visit")
	int32 OrderId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "Visit")
	bool bIsFixed = false; // truw = fixed customer in main storyline

	// Earliest arrival (absolute hour)
	UPROPERTY(BlueprintReadOnly, Category = "Visit")
	float ArriveAbsHour = 0.0f;
};