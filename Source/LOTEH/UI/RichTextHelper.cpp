#include "RichTextHelper.h"

FString URichTextHelper::BuildTypewriterText(const FString& FullText, int32 VisibleCount)
{
	const int32 Len = FullText.Len();
	if (VisibleCount <= 0)
	{
		return FString();
	}

	int32 PlainSeen = 0;
	int32 SplitPos = Len;
	TArray<FString> OpenTags;

	for (int32 i = 0; i < Len; ++i)
	{
		if (FullText[i] == TEXT('<'))
		{
			int32 TagEnd = i + 1;
			while (TagEnd < Len && FullText[TagEnd] != TEXT('>'))
			{
				++TagEnd;
			}

			FString TagContent = FullText.Mid(i + 1, TagEnd - i - 1);

			if (TagContent == TEXT("/"))
			{
				if (OpenTags.Num() > 0)
				{
					OpenTags.Pop();
				}
			}
			else
			{
				OpenTags.Push(TagContent);
			}

			i = TagEnd;
			continue;
		}

		++PlainSeen;
		if (PlainSeen >= VisibleCount)
		{
			SplitPos = i + 1;
			break;
		}
	}

	if (SplitPos >= Len)
	{
		return FullText;
	}

	FString Result = FullText.Left(SplitPos);

	for (int32 j = OpenTags.Num() - 1; j >= 0; --j)
	{
		Result += TEXT("</>");
	}

	return Result;
}

int32 URichTextHelper::GetPlainCharCount(const FString& FullText)
{
	int32 Count = 0;
	const int32 Len = FullText.Len();

	for (int32 i = 0; i < Len; ++i)
	{
		if (FullText[i] == TEXT('<'))
		{
			while (i < Len && FullText[i] != TEXT('>'))
			{
				++i;
			}
			continue;
		}
		++Count;
	}

	return Count;
}
