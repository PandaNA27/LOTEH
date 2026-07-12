// Fill out your copyright notice in the Description page of Project Settings.


#include "CabinetActor.h"

ACabinetActor::ACabinetActor()
{
	PrimaryActorTick.bCanEverTick = false;
}

void ACabinetActor::BeginPlay()
{
	Super::BeginPlay();
}

TArray<ADrawerActor*> ACabinetActor::GetDrawers() const
{
	return Drawers;
}

