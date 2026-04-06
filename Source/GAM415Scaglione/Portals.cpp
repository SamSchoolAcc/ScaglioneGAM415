// Fill out your copyright notice in the Description page of Project Settings.


#include "Portals.h"
#include "GAM415ScaglioneCharacter.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
APortals::APortals()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//Initialize components
	mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
	boxComp = CreateDefaultSubobject<UBoxComponent>("Box Comp");
	sceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>("Capture");
	rootArrow = CreateDefaultSubobject<UArrowComponent>("Root Arrow");

	//Sets box component as the root, mesh is attached to box component, scene capture is attached to mesh,
	//arrow is attached to root component
	RootComponent = boxComp;
	mesh->SetupAttachment(boxComp);
	sceneCapture->SetupAttachment(mesh);
	rootArrow->SetupAttachment(RootComponent);

	//Disables collision for mesh
	mesh->SetCollisionResponseToAllChannels(ECR_Ignore);

}

// Called when the game starts or when spawned
void APortals::BeginPlay()
{
	Super::BeginPlay();

	//Calls OnOverlapBegin when overlapping
	boxComp->OnComponentBeginOverlap.AddDynamic(this, &APortals::OnOverlapBegin);
	mesh->SetHiddenInSceneCapture(true);
	//mesh->bCastStaticShadow(false);
	//mesh->bCastDynamicShadow(false);

	//Checks if material is valid
	if (mat)
	{
		mesh->SetMaterial(0, mat);
	}
	
}

// Called every frame
void APortals::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UpdatePortals();

}

void APortals::OnOverlapBegin(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AGAM415ScaglioneCharacter* playerChar = Cast<AGAM415ScaglioneCharacter>(OtherActor);

	//Checks if cast to player character is valid
	if (playerChar)
	{
		//Checks if variable OtherPortal is valid
		if (OtherPortal)
		{
			//Checks if player is not currently teleporting
			if (!playerChar->isTeleporting)
			{
				playerChar->isTeleporting = true;
				FVector loc = OtherPortal->rootArrow->GetComponentLocation();
				playerChar->SetActorLocation(loc);
				
				//Calls SetBool after a 1-second timer
				FTimerHandle TimerHandle;
				FTimerDelegate TimerDelegate;
				TimerDelegate.BindUFunction(this, "SetBool", playerChar);
				GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDelegate, 1, false);
			}
		}
	}
}

void APortals::SetBool(AGAM415ScaglioneCharacter* playerChar)
{
	//Sets isTeleporting to false, allows player to teleport again
	if (playerChar)
	{
		playerChar->isTeleporting = false;
	}
}

void APortals::UpdatePortals()
{
	//Calculates difference between portal locations
	FVector Location = this->GetActorLocation() - OtherPortal->GetActorLocation();
	FVector camLocation = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0)->GetTransformComponent()->GetComponentLocation();
	FRotator camRotation = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0)->GetTransformComponent()->GetComponentRotation();
	FVector CombinedLocation = camLocation + Location;

	sceneCapture->SetWorldLocationAndRotation(CombinedLocation, camRotation);
}

