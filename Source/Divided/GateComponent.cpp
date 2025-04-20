// Fill out your copyright notice in the Description page of Project Settings.


#include "GateComponent.h"

UGateComponent::UGateComponent()
{
}

void UGateComponent::Open(float Dividend, float Divisor)
{
	if (GateIsStrict) {
		if (FMath::IsNearlyEqual(GateDividend * Multiplier, Dividend, Epsilon) 
			&& FMath::IsNearlyEqual(GateDivisor * Multiplier, Divisor, Epsilon)) {
			OnOpen.Broadcast(Dividend, Divisor);
		}
	}
	else if (FMath::IsNearlyEqual(Dividend / Divisor, GateQuotient, Epsilon)) {
		OnOpen.Broadcast(Dividend, Divisor);
	}
}


void UGateComponent::BeginPlay()
{
	Super::BeginPlay();
	SphereRadius = 20000;
	ADividedCharacter* Character = (ADividedCharacter*)UGameplayStatics::GetPlayerCharacter(this, 0);
	Character->OnDivision.AddUniqueDynamic(this, &UGateComponent::Open);
}

void UGateComponent::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Checking if it is a First Person Character overlapping
	ADividedCharacter* Character = Cast<ADividedCharacter>(OtherActor);
	if(Character != nullptr)
	{

	}
}
