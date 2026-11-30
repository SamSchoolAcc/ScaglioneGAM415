// Copyright Epic Games, Inc. All Rights Reserved.

#include "GAM415ScaglioneProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Components/SphereComponent.h"
#include "Components/DecalComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "PerlinProcTerrain.h"

AGAM415ScaglioneProjectile::AGAM415ScaglioneProjectile() 
{
	// Use a sphere as a simple collision representation
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	CollisionComp->InitSphereRadius(5.0f);
	CollisionComp->BodyInstance.SetCollisionProfileName("Projectile");
	CollisionComp->OnComponentHit.AddDynamic(this, &AGAM415ScaglioneProjectile::OnHit);		// set up a notification for when this component hits something blocking

	// Players can't walk on it
	CollisionComp->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
	CollisionComp->CanCharacterStepUpOn = ECB_No;

	ballMesh = CreateDefaultSubobject<UStaticMeshComponent>("Ball Mesh");

	// Set as root component
	RootComponent = CollisionComp;

	ballMesh->SetupAttachment(CollisionComp);

	// Use a ProjectileMovementComponent to govern this projectile's movement
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileComp"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->InitialSpeed = 3000.f;
	ProjectileMovement->MaxSpeed = 3000.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;

	// Die after 3 seconds by default
	InitialLifeSpan = 3.0f;
}

void AGAM415ScaglioneProjectile::BeginPlay()
{
	Super::BeginPlay();

	//Randomizes color
	randColor = FLinearColor(UKismetMathLibrary::RandomFloatInRange(0.f, 1.f), UKismetMathLibrary::RandomFloatInRange(0.f, 1.f), 1.f);

	//Null check for projMat to prevent crash
	if (projMat)
	{
		dmiMat = UMaterialInstanceDynamic::Create(projMat, this);

		if (dmiMat && ballMesh)
		{
			//Applies 2D texture/material to 3D mesh
			ballMesh->SetMaterial(0, dmiMat);
			dmiMat->SetVectorParameterValue(FName("DiffuseColor"), randColor);
		}
	}
}

void AGAM415ScaglioneProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Only add impulse and destroy projectile if we hit a physics
	if ((OtherActor != nullptr) && (OtherActor != this) && (OtherComp != nullptr) && OtherComp->IsSimulatingPhysics())
	{
		OtherComp->AddImpulseAtLocation(GetVelocity() * 100.0f, GetActorLocation());
		Destroy();
		return; //Exits early if we hit a physics object to avoid double-logic
	}

	if (OtherActor != nullptr && OtherActor != this)
	{
		//Improved Particle Logic for Outcome
		if (colorP)
		{
			//Uses SpawnSystemAtLocation instead of Attached to prevent crashes if the projectile is destroyed
			UNiagaraComponent* particleComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), colorP, Hit.Location);

			if (particleComp)
			{
				//Ensures "Random Color" matches the parameter name in your Niagara System
				particleComp->SetVariableLinearColor(FName("Random Color"), randColor);
			}

			//Hides the mesh instead of destroying the component to keep the logic stable
			if (ballMesh)
			{
				ballMesh->SetVisibility(false);
			}

			//Disables collision so it doesn't hit twice
			if (CollisionComp)
			{
				CollisionComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}

		//Creates decal with randomized splat frame
		float frameNum = UKismetMathLibrary::RandomFloatInRange(0.f, 3.f);

		//Ensures baseMat is assigned in the Editor or this will crash
		if (baseMat)
		{
			auto Decal = UGameplayStatics::SpawnDecalAtLocation(GetWorld(), baseMat, FVector(UKismetMathLibrary::RandomFloatInRange(20.f, 40.f)), Hit.Location, Hit.Normal.Rotation(), 10.0f);

			if (Decal)
			{
				auto MatInstance = Decal->CreateDynamicMaterialInstance();
				if (MatInstance)
				{
					MatInstance->SetVectorParameterValue("Color", randColor);
					MatInstance->SetScalarParameterValue("Frame", frameNum);
				}
			}
		}

		//Procedural Terrain alteration via raytrace
		APerlinProcTerrain* procTerrain = Cast<APerlinProcTerrain>(OtherActor);
		if (procTerrain)
		{
			procTerrain->AlterMesh(Hit.ImpactPoint);
		}

		//Final cleanup
		Destroy();
	}
}