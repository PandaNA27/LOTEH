#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "RichTextHelper.generated.h"

UCLASS()
class LOTEH_API URichTextHelper : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI|RichText")
	static FString BuildTypewriterText(const FString& FullText, int32 VisibleCount);

	UFUNCTION(BlueprintPure, Category = "UI|RichText")
	static int32 GetPlainCharCount(const FString& FullText);
};
