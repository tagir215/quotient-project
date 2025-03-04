// Fill out your copyright notice in the Description page of Project Settings.

#include "SelectionHandler.h"

SelectionHandler::SelectionHandler()
{
}

SelectionHandler::~SelectionHandler()
{
}

void SelectionHandler::HandleInteract(SelectionState* SelectionState, UWorld* World, const FVector& HitLocation, TArray<Line>& Lines)
{

	TMap<uint32, Face> FaceMap;
	for (Line& Line : Lines) {
		uint32 key = DividedMathUtility::GetLineKey(Line);
		Face& Face = FaceMap.FindOrAdd(key);
		Face.N = Line.N;
		Line.T = Line.P2 - Line.P1;
		Line.T.Normalize();
		Face.Lines.Add(Line);
	}

	for (TPair<uint32, Face>& Pair : FaceMap) {
		Pair.Value.SetBottom();
		Pair.Value.SetCenter();
	}



	float MinDist = BIG_NUMBER;
	Line ClosestLine;
	for (int i = 0; i < Lines.Num(); ++i) {
		float Dist = DividedMathUtility::PointDistanceToLine(HitLocation, Lines[i]);
		if (Dist < MinDist) {
			MinDist = Dist;
			ClosestLine = Lines[i];
		}
	}


	uint64 key = DividedMathUtility::GetLineKey(ClosestLine);

	const Face& Face = FaceMap[key];
	const FVector CenterFace = Face.C;


	TArray<Line>FilteredLines;
	TMap<uint64, FVector> PointMap;

	FilterLines(Face, FilteredLines);


	TArray<int> Removed;

	for (int i = 0; i < FilteredLines.Num(); ++i) {
		Line& LineA = FilteredLines[i];
		if (Removed.Contains(i)) continue;

		for (int j = 0; j < FilteredLines.Num(); ++j) {
			if (Removed.Contains(j)) continue;

			Line& LineB = FilteredLines[j];

			if (FVector::PointsAreSame(LineA.P2, LineB.P1)) {
				FVector DirA = LineA.P2 - LineA.P1;
				FVector DirB = LineB.P1 - LineB.P2;
				DirA.Normalize();
				DirB.Normalize();
				if (DirA.Dot(DirB) <= -0.5f) {
					Removed.Add(j);
					LineA.P2 = LineB.P2;
				}
			}
		}
	}

	for (int i = FilteredLines.Num(); i >= 0; --i) {
		if (Removed.Contains(i)) {
			FilteredLines.RemoveAt(i);
		}
	}


	for (Line& Line : FilteredLines) {
		uint64 PointKey1 = DividedMathUtility::GetKey(Line.P1);
		uint64 PointKey2 = DividedMathUtility::GetKey(Line.P2);
		PointMap.FindOrAdd(PointKey1) = Line.P1;
		PointMap.FindOrAdd(PointKey2) = Line.P2;
	}


	FVector ClosestPoint;
	float ClosestDist = BIG_NUMBER;
	for (TPair<uint64, FVector>Pair : PointMap) {
		//DrawDebugSphere(
		//	GetWorld(),
		//	Pair.Value,
		//	2,
		//	0,
		//	FColor::Blue
		//);

		float Dist = FVector::DistSquared(Pair.Value, HitLocation);
		if (Dist < ClosestDist) {
			ClosestPoint = Pair.Value;
			ClosestDist = Dist;
		}
	}

	SelectionState->ClosestP = ClosestPoint;
	SelectionState->ClosestPDist = ClosestDist;

}

void SelectionHandler::SelectA(SelectionState* SelectionState, UWorld* World)
{
	if (SelectionState->ClosestPDist >= SelectionState->MIN_DIST) {
		return;
	}
	uint64 Key = DividedMathUtility::GetKey(SelectionState->ClosestP);
	if (SelectionState->SelectedPoints.Contains(Key) || SelectionState->CompletedPoints.Contains(Key)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 1)) {
		return;
	}

	if (SelectionState->ActivePoints & 1) {
		// check it doesn't intersect other completed lines
		if (!CheckLineDoesntIntersect(true, SelectionState, World))
			return;

		SelectionState->ActivePoints |= (1 << 1);
		SelectionState->DividendP2 = SelectionState->ClosestP;
	}
	else {
		SelectionState->ActivePoints |= 1;
		SelectionState->DividendP1 = SelectionState->ClosestP;
	}

	SelectionState->SelectedPoints.FindOrAdd(Key) = SelectionState->ClosestP;
}

void SelectionHandler::SelectB(SelectionState * SelectionState, UWorld* World)
{
	if (SelectionState->ClosestPDist >= SelectionState->MIN_DIST) {
		return;
	}
	uint64 Key = DividedMathUtility::GetKey(SelectionState->ClosestP);
	if (SelectionState->SelectedPoints.Contains(Key) || SelectionState->CompletedPoints.Contains(Key)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 3)) {
		return;
	}

	if (SelectionState->ActivePoints & (1 << 2)) {
		if (!CheckLineDoesntIntersect(false, SelectionState, World))
			return;

		SelectionState->ActivePoints |= (1 << 3);
		SelectionState->DivisorP2 = SelectionState->ClosestP;
	}
	else {
		SelectionState->ActivePoints |= (1 << 2);
		SelectionState->DivisorP1 = SelectionState->ClosestP;
	}

	SelectionState->SelectedPoints.FindOrAdd(Key) = SelectionState->ClosestP;
}

bool SelectionHandler::CheckLineDoesntIntersect(bool IsA, SelectionState* SelectionState, UWorld* World)
{
	FVector TestLineA;
	FVector TestLineB;
	if (IsA) {
		TestLineA = SelectionState->DividendP1;
		TestLineB = SelectionState->ClosestP;
	}
	else {
		TestLineA = SelectionState->DivisorP1;
		TestLineB = SelectionState->ClosestP;
	}

	bool Intersects = false;
	FVector IntersectPoint;
	for (CompletedLine& line : SelectionState->CompletedLines) {
		FVector LineA = SelectionState->CompletedPoints[line.P1];
		FVector LineB = SelectionState->CompletedPoints[line.P2];
		DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, LineA, LineB, &Intersects, &IntersectPoint);
		if (Intersects) {
			DrawDebugSphere(World, IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
			return false;
		}
	}
	bool CheckOther = false;
	FVector OtherA, OtherB;
	if (IsA) {
		if ((SelectionState->ActivePoints & 0b00001100) == 0b00001100) 
			CheckOther = true;
		else 
			return true;
		OtherA = SelectionState->DivisorP1;
		OtherB = SelectionState->DivisorP2;
	}
	else {
		if ((SelectionState->ActivePoints & 0b00000011) == 0b00000011) 
			CheckOther = true;
		else 
			return true;
		OtherA = SelectionState->DividendP1;
		OtherB = SelectionState->DividendP2;
	}

	if (CheckOther) {
		DividedMathUtility::IntersectBetweenLines(TestLineA, TestLineB, OtherA, OtherB, &Intersects, &IntersectPoint);
		if (Intersects) {
			DrawDebugSphere(World, IntersectPoint, 5.0f, 10, FColor::Red, false, 40, 20);
			return false;
		}
	}
	return true;
}

void SelectionHandler::FilterLines(const Face& Face, TArray<Line>& FilteredLines)
{
	//FVector Center;
	for (int i = 0; i < Face.Lines.Num(); ++i) {

		TArray<FVector2D> IntersectPoints;

		FVector2D BoundA1 = DividedMathUtility::FVectorTo2D(Face.Lines[i].P1, Face);
		FVector2D BoundA2 = DividedMathUtility::FVectorTo2D(Face.Lines[i].P2, Face);
		FVector2D CenterA2D = (BoundA1 + BoundA2) * 0.5f;
		FVector Perp = FVector::CrossProduct(Face.Lines[i].T, Face.N);
		FVector2D LineA = DividedMathUtility::FVectorTo2D(Perp, Face);

		bool isVertical1 = FMath::IsNearlyZero(LineA.X);
		float k1 = 0;
		float c1 = 0;

		if (!isVertical1) {
			k1 = LineA.Y / LineA.X;
		}
		c1 = CenterA2D.Y - k1 * CenterA2D.X;

		for (int j = 0; j < Face.Lines.Num(); ++j) {
			if (i == j) continue;

			FVector2D BoundB1 = DividedMathUtility::FVectorTo2D(Face.Lines[j].P1, Face);
			FVector2D BoundB2 = DividedMathUtility::FVectorTo2D(Face.Lines[j].P2, Face);
			FVector2D CenterB2D = (BoundB1 + BoundB2) * 0.5f;
			FVector2D LineB = DividedMathUtility::FVectorTo2D(Face.Lines[j].T, Face);

			bool isVertical2 = FMath::IsNearlyZero(LineB.X);

			if (isVertical1 && isVertical2) {
				continue;
			}

			float k2 = 0;
			float c2 = 0;

			if (!isVertical2) {
				k2 = LineB.Y / LineB.X;
			}
			c2 = CenterB2D.Y - k2 * CenterB2D.X;

			float IntersectX, IntersectY;

			if (!isVertical1) {
				float divider = k1 - k2;
				if (FMath::Abs(divider) <= 0.01f)
					continue;
				else
					IntersectX = (c2 - c1) / divider;
			}
			else {
				IntersectX = CenterA2D.X;
			}
			if (isVertical2) {
				IntersectX = CenterB2D.X;
			}

			if (!isVertical1)
				IntersectY = k1 * IntersectX + c1;
			else
				IntersectY = k2 * IntersectX + c2;

			FVector2D Intersect = { IntersectX, IntersectY };
			FVector2D Dir1 = Intersect - BoundB1;
			FVector2D Dir2 = Intersect - BoundB2;

			float dot = Dir1.Dot(Dir2);
			if (dot > 1) {
				continue;
			}

			IntersectPoints.Add(Intersect);
		}

		FVector2D DebugCenter = DividedMathUtility::FVectorTo2D(Face.C, Face);

		bool PositiveDot = false;
		bool NegativeDot = false;
		for (FVector2D& Vec : IntersectPoints) {
			FVector2D LineVec = Vec - CenterA2D;
			float dot = LineA.Dot(LineVec);
			if (dot > 1.01f)
				PositiveDot = true;
			else if (dot < -1.01f)
				NegativeDot = true;
		}

		Line Line = Face.Lines[i];

		FColor Color = PositiveDot && NegativeDot ? FColor::Red : FColor::Cyan;
		if (PositiveDot && NegativeDot) continue;

		FilteredLines.Add(Line);

		//DrawDebugLine(
		//	GetWorld(),
		//	Line.P1,
		//	Line.P2,
		//	Color,
		//	false,           // Persistent (false means it disappears after the duration)
		//	0.1f,            // Duration in seconds
		//	0,               // Depth priority (0 = default)
		//	2.0f             // Line thickness
		//);
	}
}

void SelectionHandler::LockSolution(SelectionState* SelectionState)
{
	uint64 KeyA1 = DividedMathUtility::GetKey(SelectionState->DividendP1);
	uint64 KeyA2 = DividedMathUtility::GetKey(SelectionState->DividendP2);
	uint64 KeyB1 = DividedMathUtility::GetKey(SelectionState->DivisorP1);
	uint64 KeyB2 = DividedMathUtility::GetKey(SelectionState->DivisorP2);
	SelectionState->CompletedPoints.FindOrAdd(KeyA1) = SelectionState->DividendP1;
	SelectionState->CompletedPoints.FindOrAdd(KeyA2) = SelectionState->DividendP2;
	SelectionState->CompletedPoints.FindOrAdd(KeyB1) = SelectionState->DivisorP1;
	SelectionState->CompletedPoints.FindOrAdd(KeyB2) = SelectionState->DivisorP2;
	SelectionState->CompletedLines.Add(CompletedLine(KeyA1, KeyA2));
	SelectionState->CompletedLines.Add(CompletedLine(KeyB1, KeyB2));
	SelectionState->ToFinalizeCount += 2;

	Clear(SelectionState);
}

void SelectionHandler::FinalizeSolution(SelectionState* SelectionState)
{
	SelectionState->ToFinalizeCount = 0;
}

void SelectionHandler::ResetSolution(SelectionState* SelectionState)
{
	for (int i = 0; i < SelectionState->ToFinalizeCount; ++i) {
		uint64 key1 = SelectionState->CompletedLines.Last().P1;
		uint64 key2 = SelectionState->CompletedLines.Last().P2;
		int Num = SelectionState->CompletedLines.Num();
		SelectionState->CompletedLines.RemoveAt(Num - 1);
		SelectionState->CompletedPoints.Remove(key1);
		SelectionState->CompletedPoints.Remove(key2);
	}
	SelectionState->ToFinalizeCount = 0;
}

void SelectionHandler::Clear(SelectionState* SelectionState)
{
	SelectionState->SelectedPoints.Empty();
	SelectionState->ActivePoints &= 0;
}
