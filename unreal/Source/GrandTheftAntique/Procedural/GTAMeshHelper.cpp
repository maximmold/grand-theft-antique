#include "Procedural/GTAMeshHelper.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	void PushOutwardTri(
		TArray<int32>& Tris,
		const TArray<FVector>& Verts,
		int32 I0, int32 I1, int32 I2,
		const FVector& OutwardHint)
	{
		const FVector E1 = Verts[I1] - Verts[I0];
		const FVector E2 = Verts[I2] - Verts[I0];
		// In UE left-handed coords, Cross(E2, E1) points outward for CW front-facing triangles
		const FVector N = FVector::CrossProduct(E2, E1);
		if (FVector::DotProduct(N, OutwardHint) >= 0.0f)
		{
			Tris.Add(I0);
			Tris.Add(I1);
			Tris.Add(I2);
		}
		else
		{
			Tris.Add(I0);
			Tris.Add(I2);
			Tris.Add(I1);
		}
	}

	void ComputeSmoothNormals(const TArray<FVector>& Verts, const TArray<int32>& Tris, TArray<FVector>& OutNormals)
	{
		OutNormals.Init(FVector::ZeroVector, Verts.Num());
		for (int32 i = 0; i + 2 < Tris.Num(); i += 3)
		{
			const int32 A = Tris[i];
			const int32 B = Tris[i + 1];
			const int32 C = Tris[i + 2];
			const FVector FaceN = FVector::CrossProduct(Verts[C] - Verts[A], Verts[B] - Verts[A]);
			OutNormals[A] += FaceN;
			OutNormals[B] += FaceN;
			OutNormals[C] += FaceN;
		}
		for (FVector& N : OutNormals)
		{
			if (!N.Normalize())
			{
				N = FVector::UpVector;
			}
		}
	}
}

UMaterialInstanceDynamic* FGTAMeshHelper::CreateMaterial(UObject* Outer, const FLinearColor& Color, float EmissiveBoost)
{
	UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (!BaseMat)
	{
		BaseMat = UMaterial::GetDefaultMaterial(MD_Surface);
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, Outer);
	if (MID)
	{
		const float Mult = 1.0f + FMath::Max(0.0f, EmissiveBoost);
		const FLinearColor HDR(Color.R * Mult, Color.G * Mult, Color.B * Mult, Color.A);
		MID->SetVectorParameterValue(TEXT("Color"), HDR);
	}
	return MID;
}

UStaticMesh* FGTAMeshHelper::GetCubeMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
}

UStaticMesh* FGTAMeshHelper::GetSphereMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
}

UStaticMesh* FGTAMeshHelper::GetCylinderMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
}

UStaticMesh* FGTAMeshHelper::GetConeMesh()
{
	return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
}

UStaticMeshComponent* FGTAMeshHelper::AddShape(
	AActor* Owner, USceneComponent* Parent, UStaticMesh* Mesh,
	const FVector& RelLocation, const FRotator& RelRotation, const FVector& RelScale,
	UMaterialInterface* Material, bool bCollision, const FName& Name)
{
	if (!Owner || !Parent || !Mesh)
	{
		return nullptr;
	}
	const FName CompName = Name.IsNone() ? MakeUniqueObjectName(Owner, UStaticMeshComponent::StaticClass(), TEXT("Shape")) : Name;
	UStaticMeshComponent* SMC = NewObject<UStaticMeshComponent>(Owner, CompName);
	SMC->SetStaticMesh(Mesh);
	if (Material)
	{
		SMC->SetMaterial(0, Material);
	}
	SMC->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bCollision)
	{
		SMC->SetCollisionProfileName(TEXT("BlockAll"));
	}
	SMC->SetRelativeLocation(RelLocation);
	SMC->SetRelativeRotation(RelRotation);
	SMC->SetRelativeScale3D(RelScale);
	SMC->SetupAttachment(Parent);
	SMC->RegisterComponent();
	return SMC;
}

UStaticMeshComponent* FGTAMeshHelper::AddBox(
	AActor* Owner, USceneComponent* Parent,
	const FVector& SizeCm, const FVector& RelLocation, const FRotator& RelRotation,
	UMaterialInterface* Material, bool bCollision, const FName& Name)
{
	return AddShape(Owner, Parent, GetCubeMesh(), RelLocation, RelRotation, SizeCm / 100.0f, Material, bCollision, Name);
}

UStaticMeshComponent* FGTAMeshHelper::AddSphere(
	AActor* Owner, USceneComponent* Parent,
	float RadiusCm, const FVector& RelLocation, const FVector& ScaleMult,
	UMaterialInterface* Material, bool bCollision, const FName& Name)
{
	const float UnitScale = RadiusCm / 50.0f;
	return AddShape(Owner, Parent, GetSphereMesh(), RelLocation, FRotator::ZeroRotator, ScaleMult * UnitScale, Material, bCollision, Name);
}

UStaticMeshComponent* FGTAMeshHelper::AddCylinder(
	AActor* Owner, USceneComponent* Parent,
	float RadiusCm, float HeightCm, const FVector& RelLocation, const FRotator& RelRotation,
	UMaterialInterface* Material, bool bCollision, const FName& Name)
{
	const FVector S(RadiusCm / 50.0f, RadiusCm / 50.0f, HeightCm / 100.0f);
	return AddShape(Owner, Parent, GetCylinderMesh(), RelLocation, RelRotation, S, Material, bCollision, Name);
}

UStaticMeshComponent* FGTAMeshHelper::AddCone(
	AActor* Owner, USceneComponent* Parent,
	float RadiusCm, float HeightCm, const FVector& RelLocation, const FRotator& RelRotation,
	UMaterialInterface* Material, bool bCollision, const FName& Name)
{
	const FVector S(RadiusCm / 50.0f, RadiusCm / 50.0f, HeightCm / 100.0f);
	return AddShape(Owner, Parent, GetConeMesh(), RelLocation, RelRotation, S, Material, bCollision, Name);
}

UProceduralMeshComponent* FGTAMeshHelper::AddLoftedProfile(
	AActor* Owner, USceneComponent* Parent,
	const TArray<FVector2D>& ProfileXZ,
	float HalfWidthYCm, float BevelCm,
	const FVector& RelLocation,
	UMaterialInterface* Material,
	bool bCollision,
	const FName& Name)
{
	if (!Owner || !Parent || ProfileXZ.Num() < 3)
	{
		return nullptr;
	}

	const FName CompName = Name.IsNone() ? MakeUniqueObjectName(Owner, UProceduralMeshComponent::StaticClass(), TEXT("Loft")) : Name;
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner, CompName);
	PMC->SetRelativeLocation(RelLocation);
	PMC->SetupAttachment(Parent);

	FVector2D Center = FVector2D::ZeroVector;
	for (const FVector2D& Pt : ProfileXZ) Center += Pt;
	Center /= static_cast<float>(ProfileXZ.Num());

	TArray<float> SliceY;
	TArray<float> SliceInset;
	if (BevelCm > 0.5f && HalfWidthYCm > BevelCm * 1.5f)
	{
		SliceY = { -HalfWidthYCm, -HalfWidthYCm + BevelCm, HalfWidthYCm - BevelCm, HalfWidthYCm };
		SliceInset = { BevelCm * 0.85f, 0.0f, 0.0f, BevelCm * 0.85f };
	}
	else
	{
		SliceY = { -HalfWidthYCm, HalfWidthYCm };
		SliceInset = { 0.0f, 0.0f };
	}

	const int32 N = ProfileXZ.Num();
	const int32 NumSlices = SliceY.Num();
	TArray<FVector> Verts;
	TArray<FVector2D> UVs;
	TArray<int32> Tris;

	for (int32 s = 0; s < NumSlices; ++s)
	{
		for (int32 i = 0; i < N; ++i)
		{
			FVector2D Pt = ProfileXZ[i];
			const FVector2D ToC = Center - Pt;
			const float Len = ToC.Size();
			if (SliceInset[s] > 0.0f && Len > 0.1f)
			{
				Pt += (ToC / Len) * FMath::Min(SliceInset[s], Len * 0.35f);
			}
			Verts.Add(FVector(Pt.X, SliceY[s], Pt.Y));
			UVs.Add(FVector2D(static_cast<float>(i) / N, static_cast<float>(s) / FMath::Max(1, NumSlices - 1)));
		}
	}

	const FVector BodyCenter(Center.X, 0.0f, Center.Y);
	for (int32 s = 0; s < NumSlices - 1; ++s)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const int32 j = (i + 1) % N;
			const int32 A = s * N + i;
			const int32 B = s * N + j;
			const int32 C = (s + 1) * N + i;
			const int32 D = (s + 1) * N + j;
			const FVector Mid = (Verts[A] + Verts[B] + Verts[C] + Verts[D]) * 0.25f;
			const FVector OutHint = (Mid - BodyCenter).GetSafeNormal();
			PushOutwardTri(Tris, Verts, A, C, D, OutHint);
			PushOutwardTri(Tris, Verts, A, D, B, OutHint);
		}
	}

	// Left cap (-Y) and Right cap (+Y)
	const int32 LeftCenterIdx = Verts.Add(FVector(Center.X, SliceY[0], Center.Y));
	UVs.Add(FVector2D(0.5f, 0.5f));
	const int32 RightCenterIdx = Verts.Add(FVector(Center.X, SliceY.Last(), Center.Y));
	UVs.Add(FVector2D(0.5f, 0.5f));

	for (int32 i = 0; i < N; ++i)
	{
		const int32 j = (i + 1) % N;
		PushOutwardTri(Tris, Verts, LeftCenterIdx, i, j, FVector(0.0f, -1.0f, 0.0f));
		const int32 BaseR = (NumSlices - 1) * N;
		PushOutwardTri(Tris, Verts, RightCenterIdx, BaseR + i, BaseR + j, FVector(0.0f, 1.0f, 0.0f));
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Verts, Tris, Normals);

	PMC->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, {}, {}, bCollision);
	if (Material)
	{
		PMC->SetMaterial(0, Material);
	}
	PMC->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	PMC->RegisterComponent();
	return PMC;
}

UProceduralMeshComponent* FGTAMeshHelper::AddLathe(
	AActor* Owner, USceneComponent* Parent,
	const TArray<FVector2D>& ProfileRZ,
	int32 Segments,
	const FVector& RelLocation,
	const FVector& ScaleVec,
	UMaterialInterface* Material,
	bool bCollision,
	const FName& Name)
{
	if (!Owner || !Parent || ProfileRZ.Num() < 2)
	{
		return nullptr;
	}

	const FName CompName = Name.IsNone() ? MakeUniqueObjectName(Owner, UProceduralMeshComponent::StaticClass(), TEXT("Lathe")) : Name;
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner, CompName);
	PMC->SetRelativeLocation(RelLocation);
	PMC->SetRelativeScale3D(ScaleVec);
	PMC->SetupAttachment(Parent);

	TArray<FVector> Verts;
	TArray<FVector2D> UVs;
	TArray<int32> Tris;
	const int32 Rings = ProfileRZ.Num();

	for (int32 r = 0; r < Rings; ++r)
	{
		const float Rad = ProfileRZ[r].X;
		const float Z = ProfileRZ[r].Y;
		for (int32 s = 0; s <= Segments; ++s)
		{
			const float Ang = (static_cast<float>(s) / Segments) * TWO_PI;
			Verts.Add(FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, Z));
			UVs.Add(FVector2D(static_cast<float>(s) / Segments, static_cast<float>(r) / FMath::Max(1, Rings - 1)));
		}
	}

	const int32 Stride = Segments + 1;
	for (int32 r = 0; r < Rings - 1; ++r)
	{
		for (int32 s = 0; s < Segments; ++s)
		{
			const int32 BL = r * Stride + s;
			const int32 BR = r * Stride + s + 1;
			const int32 TL = (r + 1) * Stride + s;
			const int32 TR = (r + 1) * Stride + s + 1;
			const FVector Mid = (Verts[BL] + Verts[BR] + Verts[TL] + Verts[TR]) * 0.25f;
			const FVector OutHint = FVector(Mid.X, Mid.Y, 0.0f).GetSafeNormal(0.001f, FVector::UpVector);
			PushOutwardTri(Tris, Verts, BL, TL, TR, OutHint);
			PushOutwardTri(Tris, Verts, BL, TR, BR, OutHint);
		}
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Verts, Tris, Normals);

	PMC->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, {}, {}, bCollision);
	if (Material)
	{
		PMC->SetMaterial(0, Material);
	}
	PMC->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	PMC->RegisterComponent();
	return PMC;
}

UProceduralMeshComponent* FGTAMeshHelper::AddTorus(
	AActor* Owner, USceneComponent* Parent,
	float MajorRadiusCm, float MinorRadiusCm,
	int32 MajorSegs, int32 MinorSegs,
	const FVector& RelLocation, const FRotator& RelRotation,
	UMaterialInterface* Material,
	const FName& Name)
{
	if (!Owner || !Parent)
	{
		return nullptr;
	}

	const FName CompName = Name.IsNone() ? MakeUniqueObjectName(Owner, UProceduralMeshComponent::StaticClass(), TEXT("Torus")) : Name;
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner, CompName);
	PMC->SetRelativeLocation(RelLocation);
	PMC->SetRelativeRotation(RelRotation);
	PMC->SetupAttachment(Parent);

	TArray<FVector> Verts;
	TArray<FVector2D> UVs;
	TArray<int32> Tris;

	for (int32 i = 0; i <= MajorSegs; ++i)
	{
		const float U = static_cast<float>(i) / MajorSegs;
		const float Phi = U * TWO_PI;
		const float CosP = FMath::Cos(Phi);
		const float SinP = FMath::Sin(Phi);
		for (int32 j = 0; j <= MinorSegs; ++j)
		{
			const float V = static_cast<float>(j) / MinorSegs;
			const float Theta = V * TWO_PI;
			const float R = MajorRadiusCm + MinorRadiusCm * FMath::Cos(Theta);
			Verts.Add(FVector(R * CosP, R * SinP, MinorRadiusCm * FMath::Sin(Theta)));
			UVs.Add(FVector2D(U, V));
		}
	}

	const int32 Stride = MinorSegs + 1;
	for (int32 i = 0; i < MajorSegs; ++i)
	{
		const float Phi = (static_cast<float>(i) + 0.5f) / MajorSegs * TWO_PI;
		const FVector RingCenter(MajorRadiusCm * FMath::Cos(Phi), MajorRadiusCm * FMath::Sin(Phi), 0.0f);
		for (int32 j = 0; j < MinorSegs; ++j)
		{
			const int32 A = i * Stride + j;
			const int32 B = (i + 1) * Stride + j;
			const int32 C = (i + 1) * Stride + (j + 1);
			const int32 D = i * Stride + (j + 1);
			const FVector Mid = (Verts[A] + Verts[B] + Verts[C] + Verts[D]) * 0.25f;
			const FVector OutHint = (Mid - RingCenter).GetSafeNormal();
			PushOutwardTri(Tris, Verts, A, B, C, OutHint);
			PushOutwardTri(Tris, Verts, A, C, D, OutHint);
		}
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Verts, Tris, Normals);
	PMC->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, {}, {}, false);
	if (Material)
	{
		PMC->SetMaterial(0, Material);
	}
	PMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PMC->RegisterComponent();
	return PMC;
}

UProceduralMeshComponent* FGTAMeshHelper::AddBoulder(
	AActor* Owner, USceneComponent* Parent,
	float RadiusCm, const FVector& ScaleVec, int32 Seed,
	const FVector& RelLocation,
	UMaterialInterface* Material,
	bool bCollision,
	const FName& Name)
{
	if (!Owner || !Parent)
	{
		return nullptr;
	}

	const FName CompName = Name.IsNone() ? MakeUniqueObjectName(Owner, UProceduralMeshComponent::StaticClass(), TEXT("Boulder")) : Name;
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner, CompName);
	PMC->SetRelativeLocation(RelLocation);
	PMC->SetupAttachment(Parent);

	const int32 LatSteps = 8;
	const int32 LonSteps = 12;
	TArray<FVector> Verts;
	TArray<FVector2D> UVs;
	TArray<int32> Tris;

	for (int32 la = 0; la <= LatSteps; ++la)
	{
		const float Phi = (static_cast<float>(la) / LatSteps) * PI;
		for (int32 lo = 0; lo <= LonSteps; ++lo)
		{
			const float Theta = (static_cast<float>(lo) / LonSteps) * TWO_PI;
			const FVector Dir(FMath::Sin(Phi) * FMath::Cos(Theta), FMath::Sin(Phi) * FMath::Sin(Theta), FMath::Cos(Phi));
			const float Disp = FMath::Sin(Dir.X * 3.2f + Seed) * FMath::Cos(Dir.Y * 2.8f - Seed * 0.5f) * 0.19f
				+ FMath::Sin(Dir.Z * 4.1f + Seed * 1.6f) * 0.11f;
			const float R = RadiusCm * (1.0f + Disp);
			FVector P(Dir.X * R * ScaleVec.X, Dir.Y * R * ScaleVec.Y, Dir.Z * R * ScaleVec.Z);
			if (P.Z < -RadiusCm * ScaleVec.Z * 0.52f)
			{
				P.Z = -RadiusCm * ScaleVec.Z * 0.52f;
			}
			Verts.Add(P);
			UVs.Add(FVector2D(static_cast<float>(lo) / LonSteps, static_cast<float>(la) / LatSteps));
		}
	}

	const int32 Stride = LonSteps + 1;
	for (int32 la = 0; la < LatSteps; ++la)
	{
		for (int32 lo = 0; lo < LonSteps; ++lo)
		{
			const int32 A = la * Stride + lo;
			const int32 B = la * Stride + lo + 1;
			const int32 C = (la + 1) * Stride + lo;
			const int32 D = (la + 1) * Stride + lo + 1;
			const FVector Mid = (Verts[A] + Verts[B] + Verts[C] + Verts[D]) * 0.25f;
			const FVector OutHint = Mid.GetSafeNormal();
			PushOutwardTri(Tris, Verts, A, B, D, OutHint);
			PushOutwardTri(Tris, Verts, A, D, C, OutHint);
		}
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Verts, Tris, Normals);
	PMC->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, {}, {}, bCollision);
	if (Material)
	{
		PMC->SetMaterial(0, Material);
	}
	PMC->SetCollisionEnabled(bCollision ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	PMC->RegisterComponent();
	return PMC;
}

UProceduralMeshComponent* FGTAMeshHelper::AddRollingHillRing(
	AActor* Owner, USceneComponent* Parent,
	float InnerClearX, float InnerClearY,
	float ExtentX, float ExtentY,
	int32 GridX, int32 GridY,
	float MaxHillHeightCm,
	const FVector& RelLocation,
	UMaterialInterface* Material)
{
	if (!Owner || !Parent)
	{
		return nullptr;
	}
	const FName CompName = MakeUniqueObjectName(Owner, UProceduralMeshComponent::StaticClass(), TEXT("BlueRidgeHills"));
	UProceduralMeshComponent* PMC = NewObject<UProceduralMeshComponent>(Owner, CompName);
	PMC->SetRelativeLocation(RelLocation);
	PMC->SetupAttachment(Parent);

	TArray<FVector> Verts;
	TArray<FVector2D> UVs;
	TArray<int32> Tris;

	for (int32 iy = 0; iy <= GridY; ++iy)
	{
		const float Ty = static_cast<float>(iy) / GridY;
		const float Y = FMath::Lerp(-ExtentY, ExtentY, Ty);
		for (int32 ix = 0; ix <= GridX; ++ix)
		{
			const float Tx = static_cast<float>(ix) / GridX;
			const float X = FMath::Lerp(-ExtentX, ExtentX, Tx);

			// Keep interior valley floor flat at Z = -12cm (just under playable road/grass) and rise smoothly into scenic Blue Ridge mountains!
			const float OverX = FMath::Max(0.0f, FMath::Abs(X) - InnerClearX);
			const float OverY = FMath::Max(0.0f, FMath::Abs(Y) - InnerClearY);
			const float EdgeDist = FMath::Sqrt(OverX * OverX + OverY * OverY);
			float Z = -25.0f;
			if (EdgeDist > 10.0f && X < InnerClearX * 0.98f) // Keep far East open for coastal ocean horizon!
			{
				const float Ramp = FMath::Clamp(EdgeDist / 16000.0f, 0.0f, 1.0f);
				const float Wave = 0.55f + 0.45f * (FMath::Sin(X * 0.00018f) * FMath::Cos(Y * 0.00021f) + 0.4f * FMath::Sin((X + Y) * 0.00035f));
				Z = -20.0f + Ramp * Ramp * MaxHillHeightCm * FMath::Max(0.25f, Wave);
			}
			Verts.Add(FVector(X, Y, Z));
			UVs.Add(FVector2D(Tx * 14.0f, Ty * 14.0f));
		}
	}

	const int32 Stride = GridX + 1;
	for (int32 iy = 0; iy < GridY; ++iy)
	{
		for (int32 ix = 0; ix < GridX; ++ix)
		{
			const int32 A = iy * Stride + ix;
			const int32 B = iy * Stride + ix + 1;
			const int32 C = (iy + 1) * Stride + ix;
			const int32 D = (iy + 1) * Stride + ix + 1;
			PushOutwardTri(Tris, Verts, A, C, D, FVector::UpVector);
			PushOutwardTri(Tris, Verts, A, D, B, FVector::UpVector);
		}
	}

	TArray<FVector> Normals;
	ComputeSmoothNormals(Verts, Tris, Normals);
	PMC->CreateMeshSection_LinearColor(0, Verts, Tris, Normals, UVs, {}, {}, false);
	if (Material)
	{
		PMC->SetMaterial(0, Material);
	}
	PMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PMC->RegisterComponent();
	return PMC;
}

void FGTAMeshHelper::BuildAntiqueVisual(AActor* Owner, USceneComponent* Parent, const FString& AntiqueId, float UniformScale)
{
	if (!Owner || !Parent)
	{
		return;
	}
	UMaterialInstanceDynamic* BrassMat = CreateMaterial(Owner, FLinearColor(0.92f, 0.74f, 0.25f), 0.45f);
	UMaterialInstanceDynamic* CreamMat = CreateMaterial(Owner, FLinearColor(0.95f, 0.92f, 0.82f));
	UMaterialInstanceDynamic* WalnutMat = CreateMaterial(Owner, FLinearColor(0.36f, 0.20f, 0.10f));
	UMaterialInstanceDynamic* TealGlow = CreateMaterial(Owner, FLinearColor(0.16f, 0.82f, 0.80f), 1.4f);
	UMaterialInstanceDynamic* VWBlue = CreateMaterial(Owner, FLinearColor(0.10f, 0.36f, 0.80f), 0.75f);
	UMaterialInstanceDynamic* PurpleCrystal = CreateMaterial(Owner, FLinearColor(0.55f, 0.24f, 0.94f), 1.8f);
	UMaterialInstanceDynamic* FlameGlow = CreateMaterial(Owner, FLinearColor(1.0f, 0.82f, 0.28f), 2.8f);

	const float S = UniformScale;

	if (AntiqueId == TEXT("atomic_starburst_clock_1958"))
	{
		AddTorus(Owner, Parent, 26.0f * S, 4.0f * S, 20, 10, FVector(0, 0, 58.0f * S), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
		AddCylinder(Owner, Parent, 23.0f * S, 8.0f * S, FVector(0, 0, 58.0f * S), FRotator(90.0f, 0.0f, 0.0f), CreamMat);
		for (int32 i = 0; i < 12; ++i)
		{
			const float Ang = (static_cast<float>(i) / 12.0f) * TWO_PI;
			const float RayLen = (i % 2 == 0 ? 54.0f : 38.0f) * S;
			const float MidR = 26.0f * S + RayLen * 0.46f;
			const FVector Pos(0.0f, FMath::Cos(Ang) * MidR, 58.0f * S + FMath::Sin(Ang) * MidR);
			AddCylinder(Owner, Parent, 2.2f * S, RayLen, Pos, FRotator(0.0f, 0.0f, FMath::RadiansToDegrees(Ang) - 90.0f), BrassMat);
			const float TipR = 26.0f * S + RayLen * 0.95f;
			AddSphere(Owner, Parent, 4.8f * S, FVector(0.0f, FMath::Cos(Ang) * TipR, 58.0f * S + FMath::Sin(Ang) * TipR), FVector::OneVector, i % 3 == 0 ? TealGlow : WalnutMat);
		}
	}
	else if (AntiqueId == TEXT("tiffany_dragonfly_lamp_1912"))
	{
		TArray<FVector2D> BaseP = { {0, 0}, {20 * S, 0}, {16 * S, 8 * S}, {6 * S, 36 * S}, {8 * S, 52 * S}, {0, 54 * S} };
		AddLathe(Owner, Parent, BaseP, 18, FVector::ZeroVector, FVector::OneVector, WalnutMat);
		TArray<FVector2D> ShadeP = { {40 * S, 46 * S}, {38 * S, 60 * S}, {26 * S, 74 * S}, {12 * S, 82 * S}, {0, 84 * S} };
		AddLathe(Owner, Parent, ShadeP, 20, FVector::ZeroVector, FVector::OneVector, TealGlow);
		AddTorus(Owner, Parent, 40 * S, 2.5f * S, 20, 8, FVector(0, 0, 46 * S), FRotator::ZeroRotator, BrassMat);
	}
	else if (AntiqueId == TEXT("grandfather_clock_1895"))
	{
		AddBox(Owner, Parent, FVector(40, 58, 150) * S, FVector(0, 0, 75 * S), FRotator::ZeroRotator, WalnutMat);
		AddCylinder(Owner, Parent, 19 * S, 5 * S, FVector(21 * S, 0, 126 * S), FRotator(90.0f, 0.0f, 0.0f), CreamMat);
		AddTorus(Owner, Parent, 19 * S, 2.2f * S, 18, 8, FVector(22 * S, 0, 126 * S), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
		AddCylinder(Owner, Parent, 8 * S, 4 * S, FVector(21 * S, 0, 62 * S), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
	}
	else if (AntiqueId == TEXT("vw_porcelain_dealership_sign_1961"))
	{
		AddCylinder(Owner, Parent, 54 * S, 10 * S, FVector(0, 0, 60 * S), FRotator(90.0f, 0.0f, 0.0f), VWBlue);
		AddTorus(Owner, Parent, 48 * S, 3.8f * S, 22, 10, FVector(5 * S, 0, 60 * S), FRotator(90.0f, 0.0f, 0.0f), CreamMat);
		AddBox(Owner, Parent, FVector(6, 9, 40) * S, FVector(6 * S, -10 * S, 68 * S), FRotator(0, 0, 22), CreamMat);
		AddBox(Owner, Parent, FVector(6, 9, 40) * S, FVector(6 * S, 10 * S, 68 * S), FRotator(0, 0, -22), CreamMat);
		AddBox(Owner, Parent, FVector(6, 9, 38) * S, FVector(6 * S, -18 * S, 50 * S), FRotator(0, 0, -18), CreamMat);
		AddBox(Owner, Parent, FVector(6, 9, 38) * S, FVector(6 * S, 18 * S, 50 * S), FRotator(0, 0, 18), CreamMat);
	}
	else if (AntiqueId == TEXT("brass_miners_lantern_1888"))
	{
		AddCylinder(Owner, Parent, 22 * S, 18 * S, FVector(0, 0, 9 * S), FRotator::ZeroRotator, BrassMat);
		AddCylinder(Owner, Parent, 15 * S, 34 * S, FVector(0, 0, 35 * S), FRotator::ZeroRotator, FlameGlow);
		AddCone(Owner, Parent, 22 * S, 20 * S, FVector(0, 0, 62 * S), FRotator::ZeroRotator, BrassMat);
	}
	else if (AntiqueId == TEXT("blue_ridge_amethyst_geode"))
	{
		AddBoulder(Owner, Parent, 34 * S, FVector(1.1f, 0.9f, 0.85f), 7, FVector(0, 0, 30 * S), CreateMaterial(Owner, FLinearColor(0.28f, 0.26f, 0.25f)));
		AddCone(Owner, Parent, 11 * S, 48 * S, FVector(0, -10 * S, 56 * S), FRotator(0, 0, 16), PurpleCrystal);
		AddCone(Owner, Parent, 12 * S, 56 * S, FVector(5 * S, 8 * S, 62 * S), FRotator(12, 0, -14), TealGlow);
		AddCone(Owner, Parent, 9 * S, 40 * S, FVector(-8 * S, 15 * S, 50 * S), FRotator(-14, 0, -24), PurpleCrystal);
	}
	else
	{
		// Lockbox, Jukebox, Ship Telegraph, Tapestry, etc.
		AddBox(Owner, Parent, FVector(44, 62, 38) * S, FVector(0, 0, 22 * S), FRotator::ZeroRotator, CreamMat);
		AddBox(Owner, Parent, FVector(46, 64, 4) * S, FVector(0, 0, 28 * S), FRotator::ZeroRotator, BrassMat);
		AddTorus(Owner, Parent, 8 * S, 2.0f * S, 16, 8, FVector(0, 0, 44 * S), FRotator(90.0f, 0.0f, 0.0f), BrassMat);
	}
}
