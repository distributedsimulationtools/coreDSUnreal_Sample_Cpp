// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "FirstPersonShootCPPGameMode.h"
#include "FirstPersonShootCPPHUD.h"
#include "FirstPersonShootCPPCharacter.h"
#include "FirstPersonShootCPPProjectile.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/MovementComponent.h"

//coreDS Unreal
#include "coreDSSettingsClass.h"
#include "coreDSEngine.h"
#include "coreDS_BPCoordinateConversion.h"

AFirstPersonShootCPPGameMode::AFirstPersonShootCPPGameMode()
	: Super()
{
	// set default pawn class to our Blueprinted character
	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnClassFinder(TEXT("/Game/FirstPersonCPP/Blueprints/FirstPersonCharacter"));
	DefaultPawnClass = PlayerPawnClassFinder.Class;

	// use our custom HUD class
	HUDClass = AFirstPersonShootCPPHUD::StaticClass();

	// coreDS Unreal
	// declare the objects and messages the sample sends and receives, so they can be mapped in the coreDS
	// configuration window. They are also in Config/DefaultcoreDS.ini; you can declare them in
	// Edit > Project Settings > Plugins > coreDS instead. The other settings, such as the reference point,
	// are only in the project settings.
	UcoreDSSettings* lSettings = const_cast<UcoreDSSettings*>(GetDefault<UcoreDSSettings>());

	//Object your simulator can accept 
	lSettings->SupportedOutputObjects.AddUnique("Gun.Location.x");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Location.y");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Location.z");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Orientation.psi");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Orientation.theta");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Orientation.phi");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Velocity.x");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Velocity.y");
	lSettings->SupportedOutputObjects.AddUnique("Gun.Velocity.z");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Location.x");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Location.y");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Location.z");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Velocity.x");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Velocity.y");
	lSettings->SupportedOutputObjects.AddUnique("Bullet.Velocity.z");

	//Message your simulator can accept
	lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.x");
	lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.y");
	lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.z");

	//Object your simulator can send 
	lSettings->SupportedInputObjects.AddUnique("Gun.Location.x");
	lSettings->SupportedInputObjects.AddUnique("Gun.Location.y");
	lSettings->SupportedInputObjects.AddUnique("Gun.Location.z");
	lSettings->SupportedInputObjects.AddUnique("Gun.Orientation.psi");
	lSettings->SupportedInputObjects.AddUnique("Gun.Orientation.theta");
	lSettings->SupportedInputObjects.AddUnique("Gun.Orientation.phi");
	lSettings->SupportedInputObjects.AddUnique("Gun.Velocity.x");
	lSettings->SupportedInputObjects.AddUnique("Gun.Velocity.y");
	lSettings->SupportedInputObjects.AddUnique("Gun.Velocity.z");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Location.x");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Location.y");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Location.z");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Velocity.x");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Velocity.y");
	lSettings->SupportedInputObjects.AddUnique("Bullet.Velocity.z");

	//Message your simulator can send
	lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.x");
	lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.y");
	lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.z");

	// enable tick
	PrimaryActorTick.bCanEverTick = true;

}

void AFirstPersonShootCPPGameMode::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();

	Engine = GetGameInstance()->GetSubsystem<UcoreDSEngine>();
	if (Engine == nullptr)
	{
		return;
	}

	//create our delegates that will handle received informations from the distributed simulation backend
	//Error handler
	FErrorReceivedHandler lErrorHandler;
	lErrorHandler.BindUFunction(this, "printErrorDelegate");

	//New gun position received
	FObjectUpdateHandler lObjectUpdateHandlerForGuns;
	lObjectUpdateHandlerForGuns.BindUFunction(this, "gunUpdated");

	//New bullet position received
	FObjectUpdateHandler lObjectUpdateHandlerForBullets;
	lObjectUpdateHandlerForBullets.BindUFunction(this, "bulletUpdated");

	// An object has been removed
	FObjectRemovedHandler lObjectRemovedHandler;
	lObjectRemovedHandler.BindUFunction(this, "objectRemoved");
	
	// WeaponFire message received
	FMessageUpdateHandler lMessageUpdateHandlerWeaponFire;
	lMessageUpdateHandlerWeaponFire.BindUFunction(this, "shotFiredMessageReceived");


	//register the required callbacks to received information for HLA or DIS
	///Register a callback to report an error
	Engine->registerErrorReceivedHandler(lErrorHandler);

	///Register a callback to an update object event
	Engine->registerObjectUpdateHandler("Gun", lObjectUpdateHandlerForGuns);
	Engine->registerObjectUpdateHandler("Bullet", lObjectUpdateHandlerForBullets);

	///Register a callback to an object removed
	Engine->registerObjectRemovedHandler("Gun", lObjectRemovedHandler);
	Engine->registerObjectRemovedHandler("Bullet", lObjectRemovedHandler);

	///Register a callback to a message is received
	Engine->registerMessageUpdateHandler("ShotFired", lMessageUpdateHandlerWeaponFire);
}

void AFirstPersonShootCPPGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Call the base class  
	Super::EndPlay(EndPlayReason);

	// coreDS Unreal
	if (Engine) Engine->disconnect();
}

void AFirstPersonShootCPPGameMode::printErrorDelegate(FString Message, int Errorcode)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, *Message);
	UE_LOG(LogClass, Log, TEXT("coreDS: %s"), *Message);
}

// Values are received in a list of value-pair. Each pair consists of the value name, as defined in the mapping and the value as a string
// ObjectName is the unique object identifier
void  AFirstPersonShootCPPGameMode::gunUpdated(FCoreDSVariant Values, FString ObjectName)
{
	spawnActorBasedOntype(DefaultPawnClass, Values, ObjectName);
}

void  AFirstPersonShootCPPGameMode::bulletUpdated(FCoreDSVariant Values, FString ObjectName)
{
	//the projectile of the default pawn: there may be no local pawn (not spawned yet, or dead)
	const AFirstPersonShootCPPCharacter* lDefaultCharacter = getDefaultCharacter();
	if (lDefaultCharacter == nullptr || lDefaultCharacter->ProjectileClass == nullptr)
	{
		return;
	}

	spawnActorBasedOntype(lDefaultCharacter->ProjectileClass, Values, ObjectName);
}

const AFirstPersonShootCPPCharacter* AFirstPersonShootCPPGameMode::getDefaultCharacter() const
{
	return DefaultPawnClass ? Cast<AFirstPersonShootCPPCharacter>(DefaultPawnClass->GetDefaultObject()) : nullptr;
}

void AFirstPersonShootCPPGameMode::discoveredActorDestroyed(AActor* DestroyedActor)
{
	FScopeLock lock(&mDiscoveredObjectMutex);

	//forget the actor, so the next update of its object spawns a new one
	for (auto lIterator = mDiscoveredObject.CreateIterator(); lIterator; ++lIterator)
	{
		if (lIterator.Value().Actor == DestroyedActor)
		{
			lIterator.RemoveCurrent();
			break;
		}
	}
}

void  AFirstPersonShootCPPGameMode::spawnActorBasedOntype(TSubclassOf<AActor> ActorType, FCoreDSVariant Values, FString ObjectName)
{
	//check if we have all valid values
	if (!Values.exists("Location.x") || !Values.exists("Location.y") || !Values.exists("Location.z"))
	{
		printErrorDelegate("Missing values when receiving data - please check your mapping", 0);
		return;
	}

	//the Bullets have no orientation
	const bool lHasOrientation = Values.exists("Orientation.psi") && Values.exists("Orientation.theta") && Values.exists("Orientation.phi");

	//UE_LOG(LogClass, Log, TEXT("coreDS: Received position %g, %g, %g"), Values["Location.x"].toFloat(), Values["Location.y"].toFloat(), Values["Location.z"].toFloat());

	double xEnu = 0, yEnu = 0, zEnu = 0;
	UcoreDSSettings* lSettings = const_cast<UcoreDSSettings*>(GetDefault<UcoreDSSettings>());

	UCoreDSCoordinateConversion::EcefToEnu(Values["Location.x"].toDouble(), Values["Location.y"].toDouble(), Values["Location.z"].toDouble(),
		lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
		xEnu, yEnu, zEnu);

	// The velocity, when the update has one, in geocentric (ECEF) metres per second: the difference
	// between the position one second later and the position, in east, north and up metres per second
	FVector lVelocity = FVector::ZeroVector;
	if (Values.exists("Velocity.x") && Values.exists("Velocity.y") && Values.exists("Velocity.z"))
	{
		double xEnuLater = 0, yEnuLater = 0, zEnuLater = 0;
		UCoreDSCoordinateConversion::EcefToEnu(Values["Location.x"].toDouble() + Values["Velocity.x"].toDouble(),
			Values["Location.y"].toDouble() + Values["Velocity.y"].toDouble(),
			Values["Location.z"].toDouble() + Values["Velocity.z"].toDouble(),
			lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
			xEnuLater, yEnuLater, zEnuLater);

		// Meters to Unreal centimeters. Unreal X is north and Y is east, as for the heading
		lVelocity = FVector(yEnuLater - yEnu, xEnuLater - xEnu, zEnuLater - zEnu) * 100;
	}

	// Meters to Unreal centimeters
	xEnu = xEnu * 100;
	yEnu = yEnu * 100;
	zEnu = zEnu * 100;

	FRotator lRot(0, 0, 0);
	if (lHasOrientation)
	{
		double pitch = 0, roll = 0, yaw = 0;
		UCoreDSCoordinateConversion::EulerToHeadingPitchRoll(
			FMath::DegreesToRadians(lSettings->ReferenceLatitude),
			FMath::DegreesToRadians(lSettings->ReferenceLongitude),
			Values["Orientation.psi"].toDouble(), Values["Orientation.theta"].toDouble(), Values["Orientation.phi"].toDouble(),
			yaw, pitch, roll);

		lRot = FRotator(FMath::RadiansToDegrees(pitch), FMath::RadiansToDegrees(yaw), FMath::RadiansToDegrees(roll));
	}

	// Unreal X is north and Y is east, as for the heading
	FVector lNewLocation(yEnu, xEnu, zEnu);

	FTransform lTransform(lRot, lNewLocation);

	AActor *lActor = NULL;
	
	FScopeLock lock(&mDiscoveredObjectMutex);

	//an actor destroyed without telling us (when its level is unloaded, for example) is spawned again
	if (const FDiscoveredObject* lKnownObject = mDiscoveredObject.Find(ObjectName))
	{
		if (!lKnownObject->Actor.IsValid())
		{
			mDiscoveredObject.Remove(ObjectName);
		}
	}

	if (!mDiscoveredObject.Contains(ObjectName))
	{
		//not yet discovered
		lActor = Cast<AActor>(UGameplayStatics::BeginDeferredActorSpawnFromClass(GetWorld(), ActorType, lTransform));
		if (lActor != nullptr)
		{
			//we need to add the tag before the object is created to prevent a ping-pong effect
			lActor->Tags.Add("coreDSCreated");

			if (IsValid(lActor))
			{
				lActor->SetActorEnableCollision(false);
				lActor->DisableComponentsSimulatePhysics();

				//check if the object was already discovered
				if (!mDiscoveredObject.Contains(ObjectName))
				{
					//spawn the object
					mDiscoveredObject.Emplace(ObjectName, FDiscoveredObject{ lActor, lVelocity });

					//forget the actor when it is destroyed, by us, by its life span or by Unreal
					lActor->OnDestroyed.AddDynamic(this, &AFirstPersonShootCPPGameMode::discoveredActorDestroyed);
				}
			}

			UGameplayStatics::FinishSpawningActor(lActor, lTransform);

			if (IsValid(lActor))
			{
				//the received updates move the actor: its movement components would make it fall (Gun) or fly
				//away (Bullet) between two updates
				TInlineComponentArray<UMovementComponent*> lMovementComponents(lActor);
				for (UMovementComponent* lMovementComponent : lMovementComponents)
				{
					lMovementComponent->StopMovementImmediately();
					lMovementComponent->Deactivate();
				}

				//the actor lives until its object is removed (objectRemoved), not for the life span of a local one
				lActor->SetLifeSpan(0.f);

#if WITH_EDITOR
				FString lFinaleName = ObjectName;
				lFinaleName.Append(" (coreDS)");
				lActor->SetActorLabel(lFinaleName);
#endif
			}
			else
			{
				printErrorDelegate("Could not create actor", 0);
				return;
			}
		}
	}
	else
	{
		//update the position and the velocity
		FDiscoveredObject& lDiscoveredObject = mDiscoveredObject[ObjectName];
		lDiscoveredObject.Velocity = lVelocity;
		lActor = lDiscoveredObject.Actor.Get();

		if (IsValid(lActor))
		{
			//make sure the object is within the scene, otherwise it will get destroyed
			if (lHasOrientation)
			{
				lActor->SetActorLocationAndRotation(lNewLocation, lRot, false, nullptr, ETeleportType::ResetPhysics);
			}
			else
			{
				lActor->SetActorLocation(lNewLocation, false, nullptr, ETeleportType::ResetPhysics);
			}
		}
		else
		{
			return;
		}
	}
}

//Play a sound when the ShotFired message is received
void  AFirstPersonShootCPPGameMode::shotFiredMessageReceived(FCoreDSVariant Values)
{
	//the fire sound of the default pawn
	const AFirstPersonShootCPPCharacter* lDefaultCharacter = getDefaultCharacter();
	if (lDefaultCharacter == nullptr || lDefaultCharacter->FireSound == nullptr)
	{
		return;
	}

	//played at the local pawn when there is one (there may be none: not spawned yet, or dead)
	const APlayerController* lPlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* lPawn = lPlayerController ? lPlayerController->GetPawn() : nullptr;
	if (lPawn != nullptr)
	{
		UGameplayStatics::PlaySoundAtLocation(this, lDefaultCharacter->FireSound, lPawn->GetActorLocation());
	}
	else
	{
		UGameplayStatics::PlaySound2D(this, lDefaultCharacter->FireSound);
	}
}

void  AFirstPersonShootCPPGameMode::objectRemoved(FString ObjectName)
{
	FScopeLock lock(&mDiscoveredObjectMutex);

	if (mDiscoveredObject.Contains(ObjectName))
	{
		AActor *lActor = mDiscoveredObject[ObjectName].Actor.Get();

		mDiscoveredObject.Remove(ObjectName);

		//remove the object from the scene
		if (IsValid(lActor))
		{
			lActor->Destroy();
		}
	}
}

void  AFirstPersonShootCPPGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// coreDS Unreal
	// Move the discovered entities along their velocity since their last update
	deadReckonDiscoveredObjects(DeltaSeconds);

	// Process the received data. The sample calls step itself, so Enable Automatic Step is off in DefaultcoreDS.ini;
	// with it on, coreDS Unreal would also call step at each tick and process the received data twice.
	if (Engine)
	{
		Engine->step();
	}
}

void AFirstPersonShootCPPGameMode::deadReckonDiscoveredObjects(float DeltaSeconds)
{
	FScopeLock lock(&mDiscoveredObjectMutex);

	// First order dead reckoning (DIS and RPR FPW): each update gives the position and the velocity, and the
	// entity moves at that velocity until the next update.
	for (const TPair<FString, FDiscoveredObject>& lPair : mDiscoveredObject)
	{
		AActor* lActor = lPair.Value.Actor.Get();
		if (IsValid(lActor) && !lPair.Value.Velocity.IsZero())
		{
			lActor->AddActorWorldOffset(lPair.Value.Velocity * DeltaSeconds, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}
