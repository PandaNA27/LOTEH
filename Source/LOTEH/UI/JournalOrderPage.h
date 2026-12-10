#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CustomerOrderTypes.h"
#include "JournalOrderPage.generated.h"

// C++ base for one customer-order page in the journal.
UCLASS()
class LOTEH_API UJournalOrderPage : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Journal|Order")
	void SetOrderData(const FCustomerOrder& InOrder, bool bCompleted);

	UFUNCTION(BlueprintPure, Category = "Journal|Order")
	FCustomerOrder GetOrderData() const { return OrderData; }

	UFUNCTION(BlueprintPure, Category = "Journal|Order")
	bool IsOrderCompleted() const { return bIsCompleted; }

protected:
	UFUNCTION(BlueprintImplementableEvent, Category = "Journal|Order")
	void OnOrderSet(const FCustomerOrder& Order, bool bCompleted);

private:
	FCustomerOrder OrderData;
	bool bIsCompleted = false;
};
