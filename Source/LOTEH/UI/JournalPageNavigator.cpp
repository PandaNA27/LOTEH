#include "JournalPageNavigator.h"

void UJournalPageNavigator::SetPageCount(int32 InPageCount)
{
	PageCount = FMath::Max(0, InPageCount);
	CurrentPage = FMath::Clamp(CurrentPage, 0, FMath::Max(0, PageCount - 1));
	OnPageCountChanged(PageCount);
	OnPageUpdated(CurrentPage, PageCount);
}

void UJournalPageNavigator::GoToPage(int32 PageIndex)
{
	if (PageCount <= 0)
	{
		return;
	}

	const int32 Clamped = FMath::Clamp(PageIndex, 0, PageCount - 1);
	if (Clamped == CurrentPage)
	{
		return;
	}

	CurrentPage = Clamped;
	OnPageChanged.Broadcast(CurrentPage);
	OnPageUpdated(CurrentPage, PageCount);
}

void UJournalPageNavigator::GoFirstPage()
{
	GoToPage(0);
}

void UJournalPageNavigator::GoPreviousPage()
{
	GoToPage(CurrentPage - 1);
}

void UJournalPageNavigator::GoNextPage()
{
	GoToPage(CurrentPage + 1);
}

void UJournalPageNavigator::GoLastPage()
{
	GoToPage(PageCount - 1);
}
