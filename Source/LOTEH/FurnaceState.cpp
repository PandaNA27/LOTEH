// Fill out your copyright notice in the Description page of Project Settings.


#include "FurnaceState.h"

void UFurnaceState::EnterState()
{
	Super::EnterState();
	FireHeight = 0.0f;
	ElapsedTime = 0.0f;
	bIsHolding = false;
	ExternalDrainMultiplier = 1.0f;
	TimeInZone.Empty();
	GenerateZones();
}

void UFurnaceState::GenerateZones()
{
	const float UsableStart = BottomMarginPercent;
	const float UsableEnd = 100.f - TopMarginPercent;
	const float UsableLength = FMath::Max(UsableEnd - UsableStart, 0.f);

	float SmallWidth = FMath::RandRange(SmallZoneWidthRange.X, SmallZoneWidthRange.Y);
	float MediumWidth = FMath::RandRange(MediumZoneWidthRange.X, MediumZoneWidthRange.Y);
	float LargeWidth = FMath::RandRange(LargeZoneWidthRange.X, LargeZoneWidthRange.Y);

	float TotalZoneWidth = SmallWidth + MediumWidth + LargeWidth;
	if (TotalZoneWidth > UsableLength && TotalZoneWidth > 0.f)
	{
		const float Scale = UsableLength / TotalZoneWidth;
		SmallWidth *= Scale; MediumWidth *= Scale; LargeWidth *= Scale;
		TotalZoneWidth = UsableLength;
	}

	const float RemainingGap = UsableLength - TotalZoneWidth;

	float Cut1 = FMath::FRandRange(0.f, RemainingGap);
	float Cut2 = FMath::FRandRange(0.f, RemainingGap);
	if (Cut1 > Cut2) 
		Swap(Cut1, Cut2);

	const float Gap0 = Cut1;
	const float Gap1 = Cut2 - Cut1;
	const float Gap2 = RemainingGap - Cut2;

	float Cursor = UsableStart + Gap0;
	SmallZone.Start = Cursor;  
	SmallZone.End = Cursor + SmallWidth;
	Cursor = SmallZone.End + Gap1;

	MidZone.Start = Cursor; 
	MidZone.End = Cursor + MediumWidth;
	Cursor = MidZone.End + Gap2;

	HighZone.Start = Cursor;  
	HighZone.End = Cursor + LargeWidth;
}

EFireLevel UFurnaceState::EvaluateZoneAt(float H) const
{
	if (H >= SmallZone.Start && H <= SmallZone.End)  
		return EFireLevel::Small;

	if (H >= MidZone.Start && H <= MidZone.End) 
		return EFireLevel::Mid;

	if (H >= HighZone.Start && H <= HighZone.End)  
		return EFireLevel::High;

	return EFireLevel::Invalid;
}

void UFurnaceState::UpdateState(float DeltaTime)
{
	if (bFinished) 
		return;

	const float Speed = bIsHolding ? RiseSpeed : -FallSpeed * ExternalDrainMultiplier;
	FireHeight = FMath::Clamp(FireHeight + Speed * DeltaTime, 0.0f, 100.0f);

	TimeInZone.FindOrAdd(EvaluateZoneAt(FireHeight)) += DeltaTime;
	OnFireHeightChanged.Broadcast(FireHeight);

	ElapsedTime += DeltaTime;
	if (ElapsedTime >= RequiredCraftDuration)
	{
		FinishState();
	}
}

void UFurnaceState::StartInteraction() { bIsHolding = true; }
void UFurnaceState::StopInteraction() { bIsHolding = false; }

FFireZoneRange UFurnaceState::GetZoneRange(EFireLevel Level) const
{
	switch (Level)
	{
	case EFireLevel::Small:  
		return SmallZone;
	case EFireLevel::Mid: 
		return MidZone;
	case EFireLevel::High:  
		return HighZone;
	default: 
		return FFireZoneRange();
	}
}

EFireLevel UFurnaceState::GetDominantFireLevel() const
{
	EFireLevel Best = EFireLevel::Invalid;
	float BestTime = 0.0f;
	for (const auto& Pair : TimeInZone)
	{
		if (Pair.Key != EFireLevel::Invalid && Pair.Value > BestTime)
		{
			BestTime = Pair.Value;
			Best = Pair.Key;
		}
	}
	return Best;
}

ECraftingStage UFurnaceState::GetStage() const 
{ 
	return ECraftingStage::Furnace; 
}