// Fill out your copyright notice in the Description page of Project Settings.


#include "Portals.h"
#include "GAM415ScaglioneCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"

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

	sceneCapture->bCaptureEveryFrame = true;
	sceneCapture->bCaptureOnMovement = true;
	sceneCapture->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;

}

// Called when the game starts or when spawned
void APortals::BeginPlay()
{
	Super::BeginPlay();

	//Calls OnOverlapBegin when overlapping
	boxComp->OnComponentBeginOverlap.AddDynamic(this, &APortals::OnOverlapBegin);
	mesh->SetHiddenInSceneCapture(true);
	
	//Checks if material is valid
	if (!renderTarget)
	{
		renderTarget = NewObject<UTextureRenderTarget2D>(this);
		renderTarget->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8;
		renderTarget->InitAutoFormat(1024, 1024);
		renderTarget->UpdateResourceImmediate(true);
	}

	if (sceneCapture && renderTarget)
	{
		sceneCapture->TextureTarget = renderTarget;
	}

	if (mat && mesh)
	{
		portalDMI = UMaterialInstanceDynamic::Create(mat, this);
		mesh->SetMaterial(0, portalDMI);

		if (portalDMI && OtherPortal)
		{
			if (!OtherPortal->renderTarget)
			{
				OtherPortal->renderTarget = NewObject<UTextureRenderTarget2D>(OtherPortal);
				OtherPortal->renderTarget->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA8;
				OtherPortal->renderTarget->InitAutoFormat(1024, 1024);
				OtherPortal->renderTarget->UpdateResourceImmediate(true);
			}
			portalDMI->SetTextureParameterValue(FName("Texture"), OtherPortal->renderTarget);
		}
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
	if (!OtherPortal || !sceneCapture)
	{
		return;
	}

	APlayerCameraManager* CamManager = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0);
	if (!CamManager)
	{
		return;
	}

	const FVector camLocation = CamManager->GetTransformComponent()->GetComponentLocation();
	const FRotator camRotation = CamManager->GetTransformComponent()->GetComponentRotation();

	const FTransform OtherTransform = OtherPortal->GetActorTransform();
	const FTransform ThisTransform = this->GetActorTransform();

	// Keep the capture camera positioned right on the front face of the exit portal so walls behind it never block the view
	const FVector WorldCapturePos = ThisTransform.GetLocation() + (ThisTransform.GetRotation().GetForwardVector() * 15.0f);

	// Match the player's look direction relative to the portal
	const FRotator LocalCamRot = OtherTransform.InverseTransformRotation(camRotation.Quaternion()).Rotator();
	const FRotator AdjustedLocalRot(LocalCamRot.Pitch, LocalCamRot.Yaw + 180.0f, LocalCamRot.Roll);
	const FRotator WorldCaptureRot = ThisTransform.TransformRotation(AdjustedLocalRot.Quaternion()).Rotator();

	sceneCapture->SetWorldLocationAndRotation(WorldCapturePos, WorldCaptureRot);
}

