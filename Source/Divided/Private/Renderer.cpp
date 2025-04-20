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

void URenderer::Init(ACharacter* Character)
{
}



float URenderer::GetDrawScale(const FVector& Point, ACharacter* Character)
{
	float D = FVector::Distance(Point, Character->GetActorLocation());
	float Dist = D < MaxScalorDistance ? D : MaxScalorDistance;
	return Dist / ScaleDivisor;
}

void URenderer::RenderLine(const FVector& P1, const FVector& P2, ELineType Type, ACharacter* Character, ELineType PrevType)
{
	int DepthPriority1 = 10;
	int DepthPriority2 = 0;
	if (Type == ELineType::ACTIVE_FACE_LINE) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugSphere(Character->GetWorld(), P1, 1 * s1, 10, FColor::White, false, 0);
		DrawDebugSphere(Character->GetWorld(), P2, 1 * s2, 10, FColor::White, false, 0);
	}
	else if (Type == ELineType::COMPLETED) {
		if (PrevType == ELineType::DIVIDEND) {
			DrawDebugLine(GetWorld(), P1, P2, FColor::Orange, false, 0, DepthPriority2, 3);
		}
		else if(PrevType == ELineType::DIVISOR){
			DrawDebugLine(GetWorld(), P1, P2, FColor::Blue, false, 0, DepthPriority2, 3);
		}
		else {
			DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 3);
		}
	}
	else if (Type == ELineType::ACTIVATOR) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, false, 0, DepthPriority2, 2);
	}
	else if (Type == ELineType::GROUP_COMPLETED) {
		DrawDebugLine(GetWorld(), P1, P2, FColor::White, true, INFINITY, DepthPriority2, 20);
	}
	else if (Type == ELineType::DIVIDEND) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugLine(GetWorld(), P1, P2, FColor::Orange, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}
	else if (Type == ELineType::DIVISOR) {
		float s1 = GetDrawScale(P1, Character);
		float s2 = GetDrawScale(P2, Character);
		DrawDebugLine(GetWorld(), P1, P2, FColor::Blue, false, 0, DepthPriority1, 3 * ((s1 + s2) * 0.5f));
	}

}

void URenderer::RenderTriangle(const FVector& P1, const FVector& P2, const FVector& P3, uint64 LineId, ELineType Type, ACharacter* Character)
{
	if (!TriangleMap.Contains(LineId)) {
		ATriangle* Triangle = Character->GetWorld()->SpawnActor<ATriangle>();
		TriangleMap.Add(LineId, Triangle);

		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Triangle);
		TArray<FVector>Vertices = { P1, P2, P3 };
		TArray<int32>Triangles = { 0, 1, 2 };
		FVector Normal = FVector::CrossProduct(P2 - P1, P3 - P1);
		Normal.Normalize();
		TArray<FVector2D>UVs = { {0,0}, {1,0}, {0,1} };
		TArray<FVector>Normals = { Normal, Normal, Normal };
		TArray<FColor>Colors;
		FVector Tangent = P2 - P1;
		Tangent.Normalize();
		TArray<FProcMeshTangent>Tangents;
		Tangents.Init(FProcMeshTangent(Tangent.X, Tangent.Y, Tangent.Z), 3);
		Colors.Init(FColor::White, 3);
		Mesh->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, Tangents, false);
		Mesh->RegisterComponent();
		Mesh->AttachToComponent(Triangle->GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(TriangleMaterial, this);
		FColor Color = FColor::White;
		if (Type == ELineType::DIVIDEND) 
			Color = FColor::Orange;
		else if (Type == ELineType::DIVISOR) 
			Color = FColor::Blue;
		float n = 1.0f / 255.0f;
		Material->SetVectorParameterValue(FName("EmissiveColorParam"), FVector(Color.R * n, Color.G * n, Color.B * n));
		Mesh->SetMaterial(0, Material);

		UCurveFloat* Curve = NewObject<UCurveFloat>(Triangle);
		Curve->FloatCurve.AddKey(0, 0.3f);
		Curve->FloatCurve.AddKey(1, 0);
		Curve->FloatCurve.AddKey(6, 0);
		Curve->FloatCurve.AddKey(7, 0.3f);


		FOnTimelineFloat TimelineCallback;
		TimelineCallback.BindUFunction(Triangle, FName("UpdateMaterialOpacity"));
		Triangle->Timeline.AddInterpFloat(Curve, TimelineCallback);
		Triangle->Timeline.SetLooping(true);

		Triangle->Mesh = Mesh;
		Triangle->Material = Material;
	}
	else {
		ATriangle* Triangle = TriangleMap.FindChecked(LineId);
		Triangle->Timeline.TickTimeline(Character->GetWorld()->GetDeltaSeconds());
	}


	if (Type == ELineType::DIVIDEND) {
	}
	else if (Type == ELineType::DIVISOR) {
	}
}

void URenderer::RenderAllLines(const TArray<Line>& Lines, ACharacter* Character)
{
	for (const Line& Line : Lines) {
		FVector P1 = Line.P1 + Line.N;
		FVector P2 = Line.P2 + Line.N;
		if (Line.Type == ELineType::DIVIDEND || Line.Type == ELineType::DIVISOR) {
			//RenderTriangle(P1, P2, Line.PuzzleP, Line.Id, Line.Type, Character);
			RenderConnectingLine(Line, Character, Line.Type);
		}
		else if (Line.PreviousType == ELineType::DIVIDEND || Line.PreviousType == ELineType::DIVISOR) {
			//RenderTriangle(P1, P2, Line.PuzzleP, Line.Id, Line.PreviousType, Character);
			RenderConnectingLine(Line, Character, Line.PreviousType);
		}

		RenderLine(P1, P2, Line.Type, Character, Line.PreviousType);


		if (TextRenderMap.Contains(Line.Id)) {
			if (Line.ShouldBeDeleted) {
				AMyTextRenderActor* Text = TextRenderMap[Line.Id];
				Text->Destroy();
				TextRenderMap.FindAndRemoveChecked(Line.Id);
				if (TriangleMap.Contains(Line.Id)) {
					ATriangle* Triangle = TriangleMap[Line.Id];
					TriangleMap.FindAndRemoveChecked(Line.Id);
					Triangle->Destroy();
				}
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

void URenderer::RenderConnectingLine(const Line& Line, ACharacter* Character, ELineType LineType)
{
	const float DistBetweenPoints = 70;
	const float RayHeight = 5;
	FVector LineP = Line.P1.Z < Line.P2.Z ? Line.P1 : Line.P2;
	float Dist = FVector::Distance(LineP, Line.PuzzleP);
	int PointCount = Dist / DistBetweenPoints;
	const float Margin = 10;
	const float thickness = 0.9f;

	FColor Color = FColor::White;

	const int PointOffset = 11;
	FVector LastStartPoint = LineP;

	for (int i = 0; i < 300; ++i) {
		FVector Dir3D = Line.PuzzleP - LastStartPoint;
		FVector Dir = FVector(Dir3D.X, Dir3D.Y, 0);
		if (Dir.Length() < 120) {
			DrawDebugLine(Character->GetWorld(), LastStartPoint, Line.PuzzleP, Color, false, 0, thickness);
			break;
		}
		Dir.Normalize();
		float absX = FMath::Abs(Dir.X);
		float absY = FMath::Abs(Dir.Y);
		if (absX > absY) {
			Dir = FVector(Dir.X / absX, 0, 0);
		}
		else {
			Dir = FVector(0, Dir.Y / absY, 0);
		}

		FVector NextStartPoint = LastStartPoint + Dir * DistBetweenPoints + FVector(0, 0, LastStartPoint.Z + RayHeight);
		if (i == 0) {
			NextStartPoint = LineP + Line.N * Margin + FVector(0, 0, LastStartPoint.Z + RayHeight);
		}
		const float RayDepth = -100000;
		FVector NextEndPoint = NextStartPoint + FVector(0,0,RayDepth);

		FHitResult HitResult;
		Character->GetWorld()->LineTraceSingleByChannel(HitResult, NextStartPoint, NextEndPoint, ECollisionChannel::ECC_Visibility);

		if (i == 0) {
			Dir = Line.N;
			DrawDebugLine(Character->GetWorld(), LineP, HitResult.ImpactPoint, Color, false, 0, thickness);

			LastStartPoint = HitResult.ImpactPoint;
		}
		else {
			//const float radius = 1.2f;
			const int segments = 10;
			DrawDebugLine(Character->GetWorld(), HitResult.ImpactPoint, LastStartPoint, Color, false, 0, thickness);
			//DrawDebugSphere(Character->GetWorld(), HitResult.ImpactPoint, radius, segments, Color);

			LastStartPoint = HitResult.ImpactPoint;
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
	const float r = 8;
	float sp1 = GetDrawScale(SelectionState.DividendP1, Character);
	float sp2 = GetDrawScale(SelectionState.DividendP2, Character);

	if ((SelectionState.ActivePoints & 0b00000001) == 0b00000001) {
		DrawDebugSphere(World, SelectionState.DividendP1, r * sp1, 0, FColor::Orange);
	}
	if ((SelectionState.ActivePoints & 0b00000010) == 0b00000010) {
		DrawDebugSphere(World, SelectionState.DividendP2, r * sp2, 0, FColor::Orange);
	}

	float sp3 = GetDrawScale(SelectionState.DivisorP1, Character);
	float sp4 = GetDrawScale(SelectionState.DivisorP2, Character);
	if ((SelectionState.ActivePoints & 0b00000100) == 0b00000100) {
		DrawDebugSphere(World, SelectionState.DivisorP1, r * sp3, 0, FColor::Blue);
	}
	if ((SelectionState.ActivePoints & 0b00001000) == 0b00001000) {
		DrawDebugSphere(World, SelectionState.DivisorP2, r * sp4, 0, FColor::Blue);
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


void ATriangle::UpdateMaterialOpacity(float Value)
{
	Material->SetScalarParameterValue("OpacityParam", Value);
}
