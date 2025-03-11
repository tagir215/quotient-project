// Fill out your copyright notice in the Description page of Project Settings.

#include "Renderer.h"
#include "GameFramework/HUD.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "DividedMathUtility.h"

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
	int DepthPriority1 = 10;
	int DepthPriority2 = 0;
	if (type == ELineType::ACTIVE_FACE_LINE) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugSphere(Character->GetWorld(), P1, 1 * s1, 10, FColor::White, false, 0);
		DrawDebugSphere(Character->GetWorld(), P2, 1 * s2, 10, FColor::White, false, 0);
	}
	else if (type == ELineType::COMPLETED) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 3);
	}
	else if (type == ELineType::ACTIVATOR) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 2);
	}
	else if (type == ELineType::GROUP_COMPLETED) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, true, INFINITY, DepthPriority2, 20);
	}
	else if (type == ELineType::DIVIDEND) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugLine(GetWorld(), P1, P2, FColor::Orange, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}
	else if (type == ELineType::DIVISOR) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugLine(GetWorld(), P1, P2, FColor::Blue, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}

}

void URenderer::RenderAllLines(const TArray<Line>& Lines, ACharacter* Character)
{
	for (const Line& Line : Lines) {
		FVector P1 = Line.P1 + Line.N;
		FVector P2 = Line.P2 + Line.N;
		RenderLine(P1, P2, Line.Type, Character);


		if (TextRenderMap.Contains(Line.Id)) {
			if (Line.ShouldBeDeleted) {
				AMyTextRenderActor* Text = TextRenderMap[Line.Id];
				Text->Destroy();
				TextRenderMap.FindAndRemoveChecked(Line.Id);
			}
		}
		else {
			if (Line.ShouldBeDeleted) continue;

			AMyTextRenderActor* Text = Character->GetWorld()->SpawnActor<AMyTextRenderActor>();
			Text->SetLineText(Line);
			TextRenderMap.Add(Line.Id, Text);
		}
	}
}

void URenderer::DrawText(const FString& String, const FVector& Pos, FColor Color, ACharacter* Character)
{
	FVector2D TextPos;
	APlayerController* Controller = Character->GetWorld()->GetFirstPlayerController();
	Controller->ProjectWorldLocationToScreen(Pos, TextPos);
	GEngine->AddOnScreenDebugMessage((int)TextPos.X, (int)TextPos.Y, Color, String);

}

void URenderer::DrawTextState(const SelectionState& SelectionState, ACharacter* Character)
{
	for (auto& pair : TextRenderMap) {

	}
}

void URenderer::RenderSelectionState(const SelectionState& SelectionState, ACharacter* Character)
{
	UWorld* World = Character->GetWorld();
	float r = 8;
	float sp1 = GetDrawScale(SelectionState.DividendP1, Character);
	float sp2 = GetDrawScale(SelectionState.DividendP2, Character);

	if ((SelectionState.ActivePoints & 0b00000001) == 0b00000001) {
		DrawDebugSphere(World, SelectionState.DividendP1, r * sp1, 0, FColor::Orange);
	}
	if ((SelectionState.ActivePoints & 0b00000010) == 0b00000010) {
		DrawDebugSphere(World, SelectionState.DividendP2, r * sp2, 0, FColor::Orange);
	}
	//if ((SelectionState.ActivePoints & 0b00000011) == 0b00000011) {
	//	FVector HalfPoint = (SelectionState.DividendP1 + SelectionState.DividendP2) * 0.5f;
	//	float Length = FVector::Distance(SelectionState.DividendP1, SelectionState.DividendP2);
	//	FString String = FString::SanitizeFloat(Length);
	//	DrawTextState(SelectionState, Character);
	//	DrawDebugLine(World, SelectionState.DividendP1, SelectionState.DividendP2, FColor::Orange, false, 0, 100, 3 * ((sp1 + sp2) * 0.5f));
	//}

	float sp3 = GetDrawScale(SelectionState.DivisorP1, Character);
	float sp4 = GetDrawScale(SelectionState.DivisorP2, Character);
	if ((SelectionState.ActivePoints & 0b00000100) == 0b00000100) {
		DrawDebugSphere(World, SelectionState.DivisorP1, r * sp3, 0, FColor::Blue);
	}
	if ((SelectionState.ActivePoints & 0b00001000) == 0b00001000) {
		DrawDebugSphere(World, SelectionState.DivisorP2, r * sp4, 0, FColor::Blue);
	}
	//if ((SelectionState.ActivePoints & 0b00001100) == 0b00001100) {
	//	FVector HalfPoint = (SelectionState.DivisorP1 + SelectionState.DivisorP2) * 0.5f;
	//	float Length = FVector::Distance(SelectionState.DivisorP1, SelectionState.DivisorP2);
	//	FString String = FString::SanitizeFloat(Length);
	//	DrawTextState(SelectionState, Character);
	//	DrawDebugLine(World, SelectionState.DivisorP1, SelectionState.DivisorP2, FColor::Blue, false, 0, 100, 3 * ((sp3 + sp4) * 0.5f));
	//}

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
