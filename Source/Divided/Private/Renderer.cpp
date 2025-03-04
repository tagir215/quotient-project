// Fill out your copyright notice in the Description page of Project Settings.

#include "Renderer.h"

URenderer::URenderer()
{
}


float URenderer::GetDrawScale(const FVector& Point, ACharacter* Character)
{
	float D = FVector::Distance(Point, Character->GetActorLocation());
	float Dist = D < MaxScalorDistance ? D : MaxScalorDistance;
	return Dist / ScaleDivisor;
}

void URenderer::RenderLine(const FVector& P1, const FVector& P2, ELineType type, ACharacter* Character)
{
}

void URenderer::RenderSelectionState(const SelectionState& SelectionState, ACharacter* Character)
{
	UWorld* World = Character->GetWorld();
	float r = 8;
	float sA = GetDrawScale((SelectionState.DividendP1 + SelectionState.DividendP2) * 0.5f, Character);
	if ((SelectionState.ActivePoints & 0b00000001) == 0b00000001) {
		DrawDebugSphere(World, SelectionState.DividendP1, r * sA, 0, FColor::Orange);
	}
	if ((SelectionState.ActivePoints & 0b00000010) == 0b00000010) {
		DrawDebugSphere(World, SelectionState.DividendP2, r * sA, 0, FColor::Orange);
	}
	if ((SelectionState.ActivePoints & 0b00000011) == 0b00000011) {
		DrawDebugLine(World, SelectionState.DividendP1, SelectionState.DividendP2, FColor::Orange, false, 0, 100, 3 * sA);
	}

	float sB = GetDrawScale((SelectionState.DivisorP1 + SelectionState.DivisorP2) * 0.5f, Character);
	if ((SelectionState.ActivePoints & 0b00000100) == 0b00000100) {
		DrawDebugSphere(World, SelectionState.DivisorP1, r * sB, 0, FColor::Blue);
	}
	if ((SelectionState.ActivePoints & 0b00001000) == 0b00001000) {
		DrawDebugSphere(World, SelectionState.DivisorP2, r * sB, 0, FColor::Blue);
	}
	if ((SelectionState.ActivePoints & 0b00001100) == 0b00001100) {
		DrawDebugLine(World, SelectionState.DivisorP1, SelectionState.DivisorP2, FColor::Blue, false, 0, 100, 3 * sB);
	}

	if (SelectionState.ClosestPDist < SelectionState.MIN_DIST) {
		RenderSnappingPoint(SelectionState.ClosestP, Character);
	}
}

void URenderer::RenderInspectedPoint(const FVector& P, ACharacter* Character)
{
	DrawDebugSphere(
		Character->GetWorld(),
		P,
		0.5f * GetDrawScale(P, Character),
		10,
		FColor::Yellow
	);
}

void URenderer::RenderSnappingPoint(const FVector& P, ACharacter* Character)
{
	DrawDebugSphere(
		Character->GetWorld(),
		P,
		4 * GetDrawScale(P, Character),
		0,
		FColor::Yellow
	);
}
