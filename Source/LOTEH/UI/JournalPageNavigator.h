#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JournalPageNavigator.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPageChanged, int32, NewPageIndex);

UCLASS()
class LOTEH_API UJournalPageNavigator : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void SetPageCount(int32 InPageCount);

	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void GoToPage(int32 PageIndex);

	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void GoFirstPage();

	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void GoPreviousPage();

	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void GoNextPage();

	UFUNCTION(BlueprintCallable, Category = "Journal|Nav")
	void GoLastPage();

	UFUNCTION(BlueprintPure, Category = "Journal|Nav")
	int32 GetCurrentPage() const { return CurrentPage; }

	UFUNCTION(BlueprintPure, Category = "Journal|Nav")
	int32 GetPageCount() const { return PageCount; }

	UFUNCTION(BlueprintPure, Category = "Journal|Nav")
	bool CanGoPrevious() const { return CurrentPage > 0; }

	UFUNCTION(BlueprintPure, Category = "Journal|Nav")
	bool CanGoNext() const { return CurrentPage < PageCount - 1; }

	UPROPERTY(BlueprintAssignable, Category = "Journal|Nav")
	FOnPageChanged OnPageChanged;

protected:
	// Called after page changes — update dot visuals, enable/disable arrows
	UFUNCTION(BlueprintImplementableEvent, Category = "Journal|Nav")
	void OnPageUpdated(int32 NewPage, int32 TotalPages);

	// Called when page count changes — rebuild dot indicators
	UFUNCTION(BlueprintImplementableEvent, Category = "Journal|Nav")
	void OnPageCountChanged(int32 TotalPages);

private:
	int32 CurrentPage = 0;
	int32 PageCount = 0;
};
