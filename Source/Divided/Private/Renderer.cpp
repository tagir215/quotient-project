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
	const float EnergyBallOffsetZ = -222.811291f;
	const float EnergyBallOffsetY = 50.0f;
	const float DistBetweenPoints = 70;
	const float RayHeight = 50;
	const float Margin = 1;
	const float Thickness = 1.3f;
	const int PointOffset = 11;
	const float LedgeOffset = -3;

	FVector LineP = Line.P1.Z < Line.P2.Z ? Line.P1 : Line.P2;
	FVector PuzzleP = Line.PuzzleP;
	PuzzleP += FVector(0, EnergyBallOffsetY, EnergyBallOffsetZ);
	float Dist = FVector::Distance(LineP, PuzzleP);
	int PointCount = Dist / DistBetweenPoints;
	FColor Color = LineType == ELineType::DIVIDEND ? FColor::Orange : FColor::Blue;
	FVector LastStartPoint = LineP;
	FVector LastDrawPoint = LineP;

	bool even = true;

	for (int i = 0; i < 300; ++i) {
		FVector Dir3D = PuzzleP - LastStartPoint;
		FVector Dir2D = FVector(Dir3D.X, Dir3D.Y, 0);
		if (Dir3D.Length() < 70) {
			DrawDebugLine(Character->GetWorld(), LastDrawPoint, PuzzleP, Color, false, 0, Thickness);
			break;
		}
		Dir2D.Normalize();
		float absX = FMath::Abs(Dir2D.X);
		float absY = FMath::Abs(Dir2D.Y);
		if (absX > absY) {
			Dir2D = FVector(Dir2D.X / absX, 0, 0);
		}
		else {
			Dir2D = FVector(0, Dir2D.Y / absY, 0);
		}


		FVector NextStartPoint = LastStartPoint + Dir2D * DistBetweenPoints + FVector(0, 0, RayHeight);
		if (i == 0) {
			NextStartPoint = LineP + Line.N * Margin + FVector(0, 0, RayHeight);
		}
		const float RayDepth = -100000;
		FVector NextEndPoint = NextStartPoint + FVector(0,0,RayDepth);
		FHitResult HitResultTop;
		Character->GetWorld()->LineTraceSingleByChannel(HitResultTop, NextStartPoint, NextEndPoint, ECollisionChannel::ECC_Visibility);

		FVector LedgeOffsetV = FVector(0, 0, LedgeOffset);
		FVector NextLedgeStartPoint = FVector(NextStartPoint.X, NextStartPoint.Y, LastDrawPoint.Z + LedgeOffset);
		FVector NextLedgeEndPoint = LastDrawPoint + LedgeOffsetV;
		FHitResult HitResultLedge;
		Character->GetWorld()->LineTraceSingleByChannel(HitResultLedge, NextLedgeStartPoint, NextLedgeEndPoint, ECollisionChannel::ECC_Visibility);

		//FColor ledgeColor = HitResultLedge.bBlockingHit ? FColor::Yellow : FColor::Blue;
		DrawDebugLine(Character->GetWorld(), NextStartPoint, NextEndPoint, FColor::Cyan);
		//DrawDebugLine(Character->GetWorld(), NextLedgeStartPoint, NextLedgeEndPoint, ledgeColor, false, 0, 100, 2);

		FVector ImpactPoint = HitResultLedge.bBlockingHit ? HitResultLedge.ImpactPoint - LedgeOffsetV : HitResultTop.ImpactPoint;

		if (i == 0) {
			Dir2D = Line.N;
			DrawDebugLine(Character->GetWorld(), LineP, HitResultTop.ImpactPoint, Color, false, 0, Thickness);

			LastStartPoint = HitResultTop.ImpactPoint;
			LastDrawPoint = HitResultTop.ImpactPoint;
		}
		else {
			//const float radius = 1.2f;
			const int segments = 10;
			if (even) {
				DrawDebugLine(Character->GetWorld(), ImpactPoint, LastDrawPoint, Color, false, 0, Thickness);
				LastDrawPoint = ImpactPoint;
			}

			//DrawDebugSphere(Character->GetWorld(), HitResult.ImpactPoint, radius, segments, Color);

			LastStartPoint = ImpactPoint;
		}

		even = !even;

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
