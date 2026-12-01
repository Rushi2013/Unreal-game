#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;

/**
 * Accumulates triangles for UProceduralMeshComponent sections.
 * Every quad is emitted with BOTH windings so faces are visible regardless of
 * the rasterizer's front-face convention (the flat-color materials we use are
 * one-sided, and normals are unused for unlit rendering).
 */
struct FProcMeshData
{
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FLinearColor> Colors;

	/** Quad centered at Center, facing Normal, width along TangentX. */
	void AddQuad(const FVector& Center, const FVector& Normal, const FVector& TangentX, float HalfWidth, float HalfHeight, const FLinearColor& Color);

	/** Axis-aligned box (yaw only), centered at Center. */
	void AddBox(const FVector& Center, const FVector& Extents, float YawDeg, const FLinearColor& Color);

	/** Vertical cylinder/cone: base at BaseCenter, growing upward along +Z. */
	void AddCylinder(const FVector& BaseCenter, float BottomRadius, float TopRadius, float Height, int32 Segments, const FLinearColor& Color);

	bool IsEmpty() const { return Vertices.Num() == 0; }
};

/**
 * Resolves a flat vertex-color material that is guaranteed-ish to exist in a
 * cooked build with zero project content. Falls back gracefully.
 */
UMaterialInterface* GetVertexColorMaterial();
