#include "KoronaSwiat.h"

#include "PhysicsEngine/BodySetup.h"
#include "StaticMeshResources.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Editor.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"
#endif

AActor* UKoronaSwiatNarzedzia::ZrobTeren(const FString& PlikR16, UMaterialInterface* Material, bool bNanite)
{
#if WITH_EDITOR
	constexpr int32 N = 4033;
	TArray<uint8> Bajty;
	if (!FFileHelper::LoadFileToArray(Bajty, *PlikR16) || Bajty.Num() != N * N * 2) { UE_LOG(LogTemp, Error, TEXT("KROK teren: zly plik %s"), *PlikR16); return nullptr; }
	TArray<uint16> Wys;
	Wys.SetNumUninitialized(N * N);
	FMemory::Memcpy(Wys.GetData(), Bajty.GetData(), Bajty.Num());

	UWorld* W = GEditor->GetEditorWorldContext().World();
	// swiat_teren.py: wartość 32768 to 200 m nad miastem, krok 125/128 cm
	ALandscape* L = W->SpawnActor<ALandscape>(FVector(-403200.0, -403200.0, 20000.0), FRotator::ZeroRotator);
	L->LandscapeMaterial = Material;
	L->SetActorRelativeScale3D(FVector(200.0, 200.0, 125.0));
	if (FBoolProperty* P = FindFProperty<FBoolProperty>(ALandscapeProxy::StaticClass(), TEXT("bEnableNanite"))) P->SetPropertyValue_InContainer(L, bNanite);
	TMap<FGuid, TArray<uint16>> Wysokosci;
	Wysokosci.Add(FGuid(), MoveTemp(Wys));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> Warstwy;
	Warstwy.Add(FGuid(), TArray<FLandscapeImportLayerInfo>());
	L->Import(FGuid::NewGuid(), 0, 0, N - 1, N - 1, 2, 63, Wysokosci, TEXT(""), Warstwy, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());
	L->Tags.Add(TEXT("Ziemia"));
	L->SetActorLabel(TEXT("Teren"));
	if (ULandscapeInfo* I = L->GetLandscapeInfo()) I->UpdateLayerInfoMap(L);
	L->RegisterAllComponents();
	L->PostEditChange();
	return L;
#else
	return nullptr;
#endif
}

UStaticMesh* UKoronaSwiatNarzedzia::ZrobSiatke(const FString& Sciezka, const TArray<FVector>& Punkty, const TArray<FVector2D>& UV, const TArray<int32>& Trojkaty, UMaterialInterface* Material)
{
#if WITH_EDITOR
	UPackage* Paczka = CreatePackage(*Sciezka);
	const FString Nazwa = FPackageName::GetShortName(Sciezka);
	UStaticMesh* M = FindObject<UStaticMesh>(Paczka, *Nazwa);
	if (!M) M = NewObject<UStaticMesh>(Paczka, *Nazwa, RF_Public | RF_Standalone);
	FMeshDescription D;
	FStaticMeshAttributes A(D);
	A.Register();
	const FPolygonGroupID G = D.CreatePolygonGroup();
	A.GetPolygonGroupMaterialSlotNames()[G] = TEXT("Woda");
	TArray<FVertexID> V;
	for (const FVector& P : Punkty) { const FVertexID I = D.CreateVertex(); A.GetVertexPositions()[I] = FVector3f(P); V.Add(I); }
	for (int32 i = 0; i + 2 < Trojkaty.Num(); i += 3)
	{
		TArray<FVertexInstanceID> R;
		for (int32 k = 0; k < 3; ++k)
		{
			const int32 Nr = Trojkaty[i + k];
			const FVertexInstanceID I = D.CreateVertexInstance(V[Nr]);
			A.GetVertexInstanceUVs().Set(I, 0, FVector2f(UV[Nr]));
			A.GetVertexInstanceNormals()[I] = FVector3f(0, 0, 1);
			A.GetVertexInstanceTangents()[I] = FVector3f(1, 0, 0);
			A.GetVertexInstanceBinormalSigns()[I] = 1.f;
			A.GetVertexInstanceColors()[I] = FVector4f(1, 1, 1, 1);
			R.Add(I);
		}
		D.CreatePolygon(G, R);
	}
	M->GetStaticMaterials().Reset();
	M->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("Woda"), TEXT("Woda")));
	UStaticMesh::FBuildMeshDescriptionsParams B;
	B.bBuildSimpleCollision = false;
	B.bCommitMeshDescription = true;
	B.bFastBuild = false;
	M->BuildFromMeshDescriptions({ &D }, B);
	FAssetRegistryModule::AssetCreated(M);
	M->MarkPackageDirty();
	FSavePackageArgs Z;
	Z.TopLevelFlags = RF_Public | RF_Standalone;
	UPackage::SavePackage(Paczka, M, *FPackageName::LongPackageNameToFilename(Sciezka, FPackageName::GetAssetPackageExtension()), Z);
	return M;
#else
	return nullptr;
#endif
}

float UKoronaSwiatNarzedzia::PromienPnia(const UStaticMesh* Siatka)
{
	if (!Siatka || !Siatka->GetRenderData() || Siatka->GetRenderData()->LODResources.IsEmpty()) return 0.f;
	const FPositionVertexBuffer& V = Siatka->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
	TArray<float> R;
	for (uint32 i = 0; i < V.GetNumVertices(); ++i)
	{
		const FVector3f P = V.VertexPosition(i);
		if (P.Z > 60.f && P.Z < 190.f && P.Size2D() < 70.f) R.Add(P.Size2D());
	}
	if (R.Num() < 6) return 0.f;
	R.Sort();
	return R[R.Num() / 2];
}

int32 UKoronaSwiatNarzedzia::ZrobBryle(UStaticMesh* Siatka)
{
#if WITH_EDITOR
	if (!Siatka) return 0;
	FMeshDescription* D = Siatka->GetMeshDescription(0);
	if (!D) return 0;
	const TVertexAttributesConstRef<FVector3f> P = FStaticMeshConstAttributes(*D).GetVertexPositions();
	// skrajne punkty w 60 kierunkach wystarczą na wypukły obrys skały
	TArray<FVector> W;
	for (int32 i = 0; i < 60; ++i)
	{
		const double Z = 1.0 - 2.0 * (i + 0.5) / 60, R = FMath::Sqrt(1.0 - Z * Z), K = i * 2.399963;
		const FVector Kier(R * FMath::Cos(K), R * FMath::Sin(K), Z);
		double Naj = -1e12;
		FVector N = FVector::ZeroVector;
		for (const FVertexID V : D->Vertices().GetElementIDs()) if (const double O = FVector(P[V]) | Kier; O > Naj) { Naj = O; N = FVector(P[V]); }
		if (!W.ContainsByPredicate([&](const FVector& Q) { return Q.Equals(N, 1.5); })) W.Add(N);
	}
	Siatka->CreateBodySetup();
	UBodySetup* B = Siatka->GetBodySetup();
	B->RemoveSimpleCollision();
	FKConvexElem E;
	E.VertexData = W;
	E.UpdateElemBox();
	B->AggGeom.ConvexElems.Add(E);
	B->CollisionTraceFlag = CTF_UseDefault;
	B->InvalidatePhysicsData();
	B->CreatePhysicsMeshes();
	Siatka->bCustomizedCollision = true;
	Siatka->MarkPackageDirty();
	return W.Num();
#else
	return 0;
#endif
}
