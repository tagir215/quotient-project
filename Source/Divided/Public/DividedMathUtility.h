// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

UENUM(BlueprintType)
enum class ELineType : uint8 {
	NONE,
	DIVIDEND,
	DIVISOR,
	COMPLETED,
	ACTIVATOR,
	FACE_LINE,
	ACTIVE_FACE_LINE,
	GROUP_COMPLETED
};

static uint64 CurrentLineId = 0;

struct Line {
	FVector P1;
	FVector P2;
	FVector N;
	FVector T;
	FVector HalfP;
	ELineType Type;
	ELineType PreviousType = ELineType::NONE;
	float L;
	uint64 Id;
	bool ShouldBeDeleted = false;
	FVector PuzzleP;

	Line() {};
	Line(FVector P1, FVector P2, ELineType Type, FVector Normal = FVector(0,0,0), FVector Tangent = FVector(0,0,0)) : 
		P1(P1), P2(P2), N(Normal), T(Tangent) , Type(Type) {
		HalfP = (P1 + P2) * 0.5f;
		L = FVector::Dist(P1, P2);
		T = P2 - P1;
		T.Normalize();
		Id = CurrentLineId++;
	}
};

enum class EPointType : uint8{
	COMPLETED,
	SELECTED,
	ACTIVE,
};

struct Point {
	EPointType Type;
	FVector Position;
	Point() {};
	Point(FVector Pos, EPointType Type) : Position(Pos), Type(Type){}
	bool ShouldBeDeleted;
};

struct Face {
	TArray<Line> Lines;
	FVector N;
	FVector B;
	FVector B2;
	FVector C;

	void SetCenter() {
		float Count = 0;
		FVector Center(0, 0, 0);
		for (auto& l : Lines) {
			Center += l.P1;
			Center += l.P2;
			Count += 2;
		}
		Center /= Count;
		C = Center;
	}

	void SetBottom() {
		FVector Bottom(0, 0, BIG_NUMBER);
		FVector Bottom2nd(0, 0, BIG_NUMBER);
		for (int i = 0; i < Lines.Num(); ++i) {
			const Line& L = Lines[i];

			const FVector& Lower = L.P1.Z < L.P2.Z ? L.P1 : L.P2;
			const FVector& Higher = L.P1.Z < L.P2.Z ? L.P2 : L.P1;

			if (Lower.Z <= Bottom.Z && Higher.Z <= Bottom2nd.Z) {
				Bottom = Lower;
				Bottom2nd = Higher;
			}
		}
		B = Bottom;
		B2 = Bottom2nd;
	}
};


/**
 * 
 */
class DIVIDED_API DividedMathUtility
{
public:
	DividedMathUtility();
	~DividedMathUtility();

	static void IntersectBetweenLines(FVector PA1, FVector PA2, FVector PB1, FVector PB2, bool* Intersects, FVector* IntersectPoint);


	static uint64 GetKey(const FVector& Vec) {
		return Morton(Vec.X, Vec.Y, Vec.Z);
	}

	static FVector2D FVectorTo2D(const FVector& Vec, const Face& Face);

	static uint32 GetLineKey(const Line& Line) {
		uint32 x = static_cast<uint32>((Line.N.X + 1.0f) * 127.5f);
		uint32 y = static_cast<uint32>((Line.N.Y + 1.0f) * 127.5f);
		uint32 z = static_cast<uint32>((Line.N.Z + 1.0f) * 127.5f);

		uint32 key = (x << 16) | (y << 8) | z;
		return key;
	}

	static float PointDistanceToLine(FVector Point, Line Line) {
		FVector PDir1 = Point - Line.P1;
		FVector PDir2 = Point - Line.P2;
		if (PDir1.Dot(PDir2) > 0)
			return BIG_NUMBER;

		FVector LineDir = Line.P2 - Line.P1;
		LineDir.Normalize();
		FVector PointDir = Point - Line.P1;
		FVector Projection = PointDir.Dot(LineDir) * LineDir;

		return (Point - (Line.P1 + Projection)).Size();
	}

private:
	static uint64 Morton(uint32 x, uint32 y, uint32 z);
};
