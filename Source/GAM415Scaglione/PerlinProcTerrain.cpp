// Fill out your copyright notice in the Description page of Project Settings.


#include "PerlinProcTerrain.h"
#include "ProceduralMeshComponent.h"
#include "KismetProceduralMeshLibrary.h"

// Sets default values
APerlinProcTerrain::APerlinProcTerrain()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

	//Creates default subobject and sets up attachment
	ProcMesh = CreateDefaultSubobject<UProceduralMeshComponent>("Procedural Mesh");
	RootComponent = ProcMesh;
	ProcMesh->bUseAsyncCooking = true;

}

// Called when the game starts or when spawned
void APerlinProcTerrain::BeginPlay()
{
	Super::BeginPlay();

	Vertices.Empty();
	Triangles.Empty();
	UV0.Empty();
	Normals.Empty();
	Tangents.Empty();

	CreateVertices();
	CreateTriangles();
	UKismetProceduralMeshLibrary::CalculateTangentsForMesh(Vertices, Triangles, UV0, Normals, Tangents);
	ProcMesh->CreateMeshSection(sectionID, Vertices, Triangles, Normals, UV0, UpVertexColors, Tangents, true);
	if (Mat)
	{
		ProcMesh->SetMaterial(0, Mat);
	}
	
}

// Called every frame
void APerlinProcTerrain::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

void APerlinProcTerrain::AlterMesh(FVector impactPoint)
{
	if (Vertices.Num() == 0 || !ProcMesh)
	{
		return;
	}

	const FVector localImpact = ActorToWorld().InverseTransformPosition(impactPoint);
	const float radiusSq = radius * radius;
	const float deformZ = (Depth.Z != 0.0f) ? Depth.Z : -50.0f;

	bool bChanged = false;

	for (int32 i = 0; i < Vertices.Num(); i++)
	{
		const float distSq = FVector::DistSquared(Vertices[i], localImpact);
		if (distSq < radiusSq)
		{
			const float falloff = 1.0f - (FMath::Sqrt(distSq) / FMath::Max(radius, 1.0f));
			Vertices[i].Z += deformZ * falloff;
			bChanged = true;
		}
	}

	if (bChanged)
	{
		UKismetProceduralMeshLibrary::CalculateTangentsForMesh(Vertices, Triangles, UV0, Normals, Tangents);
		ProcMesh->CreateMeshSection(sectionID, Vertices, Triangles, Normals, UV0, UpVertexColors, Tangents, true);
	}
}

void APerlinProcTerrain::CreateVertices()
{
	//Loop until X equals XSize
	for (int X = 0; X <= XSize; X++)
	{
		//Loop until Y equals YSize
		for (int Y = 0; Y <= YSize; Y++)
		{
			float Z = FMath::PerlinNoise2D(FVector2D(X * NoiseScale + 0.1, Y * NoiseScale + 0.1)) * ZMultiplier;
			Vertices.Add(FVector(X * Scale, Y * Scale, Z));
			UV0.Add(FVector2D(X * UVScale, Y * UVScale));
		}
	}
}

void APerlinProcTerrain::CreateTriangles()
{
	int Vertex = 0;

	//Adds to Vertex value each cycle
	for (int X = 0; X < XSize; X++)
	{
		for (int Y = 0; Y < YSize; Y++)
		{
			Triangles.Add(Vertex);
			Triangles.Add(Vertex + 1);
			Triangles.Add(Vertex + YSize + 1);
			Triangles.Add(Vertex + 1);
			Triangles.Add(Vertex + YSize + 2);
			Triangles.Add(Vertex + YSize + 1);

			Vertex++;

		}

		Vertex++;
	}
}

