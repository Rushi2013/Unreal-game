#include "ProcMeshBuilder.h"

#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectGlobals.h"

void FProcMeshData::AddQuad(const FVector& Center, const FVector& Normal, const FVector& TangentX, float HalfWidth, float HalfHeight, const FLinearColor& Color)
{
	const FVector N = Normal.GetSafeNormal();
	const FVector X = TangentX.GetSafeNormal();
	const FVector Y = FVector::CrossProduct(N, X).GetSafeNormal();

	const FVector V0 = Center - X * HalfWidth - Y * HalfHeight;
	const FVector V1 = Center + X * HalfWidth - Y * HalfHeight;
	const FVector V2 = Center + X * HalfWidth + Y * HalfHeight;
	const FVector V3 = Center - X * HalfWidth + Y * HalfHeight;

	const int32 Base = Vertices.Num();
	for (const FVector& V : { V0, V1, V2, V3 })
	{
		Vertices.Add(V);
		Normals.Add(N);
		UVs.Add(FVector2D::ZeroVector);
		Colors.Add(Color);
	}

	// Both windings so the face shows with either front-face convention.
	Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
	Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
	Triangles.Add(Base + 2); Triangles.Add(Base + 1); Triangles.Add(Base + 0);
	Triangles.Add(Base + 3); Triangles.Add(Base + 2); Triangles.Add(Base + 0);
}

void FProcMeshData::AddBox(const FVector& Center, const FVector& Extents, float YawDeg, const FLinearColor& Color)
{
	const FRotationMatrix Rot(FRotator(0.0, YawDeg, 0.0));
	const FVector X = Rot.GetUnitAxis(EAxis::X);
	const FVector Y = Rot.GetUnitAxis(EAxis::Y);
	const FVector Z = Rot.GetUnitAxis(EAxis::Z);

	const float EX = Extents.X, EY = Extents.Y, EZ = Extents.Z;

	// +X, -X faces
	AddQuad(Center + X * EX, X, Y, EY, EZ, Color);
	AddQuad(Center - X * EX, -X, Y, EY, EZ, Color);
	// +Y, -Y faces
	AddQuad(Center + Y * EY, Y, X, EX, EZ, Color);
	AddQuad(Center - Y * EY, -Y, X, EX, EZ, Color);
	// +Z, -Z faces
	AddQuad(Center + Z * EZ, Z, X, EX, EY, Color);
	AddQuad(Center - Z * EZ, -Z, X, EX, EY, Color);
}

void FProcMeshData::AddCylinder(const FVector& BaseCenter, float BottomRadius, float TopRadius, float Height, int32 Segments, const FLinearColor& Color)
{
	const int32 Seg = FMath::Max(Segments, 3);
	const FVector Top = BaseCenter + FVector(0.f, 0.f, Height);

	for (int32 i = 0; i < Seg; ++i)
	{
		const float A0 = 2.f * PI * i / Seg;
		const float A1 = 2.f * PI * (i + 1) / Seg;
		const float C0 = FMath::Cos(A0), S0 = FMath::Sin(A0);
		const float C1 = FMath::Cos(A1), S1 = FMath::Sin(A1);

		const FVector B0 = BaseCenter + FVector(C0 * BottomRadius, S0 * BottomRadius, 0.f);
		const FVector B1 = BaseCenter + FVector(C1 * BottomRadius, S1 * BottomRadius, 0.f);
		const FVector T0 = Top + FVector(C0 * TopRadius, S0 * TopRadius, 0.f);
		const FVector T1 = Top + FVector(C1 * TopRadius, S1 * TopRadius, 0.f);

		const int32 Base = Vertices.Num();
		const FVector SideN0 = FVector(C0, S0, 0.f);
		const FVector SideN1 = FVector(C1, S1, 0.f);

		const FVector Quad[4] = { B0, B1, T1, T0 };
		const FVector QuadN[4] = { SideN0, SideN1, SideN1, SideN0 };
		for (int32 v = 0; v < 4; ++v)
		{
			Vertices.Add(Quad[v]);
			Normals.Add(QuadN[v]);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(Color);
		}
		// Both windings.
		Triangles.Add(Base + 0); Triangles.Add(Base + 1); Triangles.Add(Base + 2);
		Triangles.Add(Base + 0); Triangles.Add(Base + 2); Triangles.Add(Base + 3);
		Triangles.Add(Base + 2); Triangles.Add(Base + 1); Triangles.Add(Base + 0);
		Triangles.Add(Base + 3); Triangles.Add(Base + 2); Triangles.Add(Base + 0);

		// Top cap fan (flat normal +Z), skip degenerate caps.
		if (TopRadius > 0.5f)
		{
			const int32 TB = Vertices.Num();
			Vertices.Add(Top);
			Normals.Add(FVector::UpVector);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(Color);
			Vertices.Add(T0); Normals.Add(FVector::UpVector); UVs.Add(FVector2D::ZeroVector); Colors.Add(Color);
			Vertices.Add(T1); Normals.Add(FVector::UpVector); UVs.Add(FVector2D::ZeroVector); Colors.Add(Color);
			Triangles.Add(TB + 0); Triangles.Add(TB + 1); Triangles.Add(TB + 2);
			Triangles.Add(TB + 0); Triangles.Add(TB + 2); Triangles.Add(TB + 1);
		}
		// Bottom cap fan.
		if (BottomRadius > 0.5f)
		{
			const int32 BB = Vertices.Num();
			Vertices.Add(BaseCenter);
			Normals.Add(-FVector::UpVector);
			UVs.Add(FVector2D::ZeroVector);
			Colors.Add(Color);
			Vertices.Add(B1); Normals.Add(-FVector::UpVector); UVs.Add(FVector2D::ZeroVector); Colors.Add(Color);
			Vertices.Add(B0); Normals.Add(-FVector::UpVector); UVs.Add(FVector2D::ZeroVector); Colors.Add(Color);
			Triangles.Add(BB + 0); Triangles.Add(BB + 1); Triangles.Add(BB + 2);
			Triangles.Add(BB + 0); Triangles.Add(BB + 2); Triangles.Add(BB + 1);
		}
	}
}

UMaterialInterface* GetVertexColorMaterial()
{
	static const TCHAR* Candidates[] =
	{
		// Opaque text material: multiplied by vertex color; cooked into every build
		// because TextRenderComponent depends on it.
		TEXT("/Engine/EngineMaterials/DefaultTextMaterialOpaque.DefaultTextMaterialOpaque"),
		// Editor view-mode material (pure vertex color). Present in some cooked builds.
		TEXT("/Engine/EngineMaterials/VertexColorViewMode_ColorOnly.VertexColorViewMode_ColorOnly"),
		// Widget 3D material (vertex color, possibly translucent).
		TEXT("/Engine/EngineMaterials/WidgetVertexColorMaterial.WidgetVertexColorMaterial"),
	};

	static TWeakObjectPtr<UMaterialInterface> Cached;
	if (Cached.IsValid())
	{
		return Cached.Get();
	}

	for (const TCHAR* Path : Candidates)
	{
		if (UMaterialInterface* Mat = LoadObject<UMaterialInterface>(nullptr, Path))
		{
			UE_LOG(LogTemp, Log, TEXT("CarDemo: using vertex-color material %s"), Path);
			Cached = Mat;
			return Mat;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("CarDemo: no vertex-color material found, falling back to default material (world will be grey)"));
	UMaterialInterface* Fallback = UMaterial::GetDefaultMaterial(MD_Surface);
	Cached = Fallback;
	return Fallback;
}
