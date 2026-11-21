#include "JournalOrderPage.h"

void UJournalOrderPage::SetOrderData(const FCustomerOrder& InOrder, bool bCompleted)
{
	OrderData = InOrder;
	bIsCompleted = bCompleted;
	OnOrderSet(OrderData, bIsCompleted);
}
