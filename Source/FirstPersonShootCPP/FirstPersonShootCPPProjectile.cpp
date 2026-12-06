// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#include "FirstPersonShootCPPProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"

#include "Containers/Array.h"

//coreDS Unreal include
#include "coreDSEngine.h"
#include "coreDS_BPCoordinateConversion.h"

AFirstPersonShootCPPProjectile::AFirstPersonShootCPPProjectile() 
{
	// Use a sphere as a simple collision representation
	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComp"));
	CollisionComp->InitSphereRadius(5.0f);
	CollisionComp->BodyInstance.SetCollisionProfileName("Projectile");
	CollisionComp->OnComponentHit.AddDynamic(this, &AFirstPersonShootCPPProjectile::OnHit);		// set up a notification for when this component hits something blocking
	
	// Players can't walk on it
	CollisionComp->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.f));
	CollisionComp->CanCharacterStepUpOn = ECB_No;

	// Set as root component
	RootComponent = CollisionComp;

	// Use a ProjectileMovementComponent to govern this projectile's movement
	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileComp"));
	ProjectileMovement->UpdatedComponent = CollisionComp;
	ProjectileMovement->InitialSpeed = 3000.f;
	ProjectileMovement->MaxSpeed = 3000.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bShouldBounce = true;

	// Die after 3 seconds by default
	InitialLifeSpan = 3.0f;

	//coreDS Unreal
	//make this object tickable
	PrimaryActorTick.bCanEverTick = true;

	//Tick sends the bullet position and velocity once a second, so we don't flood the network: the receivers
	//dead reckon the bullet between two updates from its velocity
	PrimaryActorTick.TickInterval = 1.0f;

}

void AFirstPersonShootCPPProjectile::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();

	Engine = GetGameInstance()->GetSubsystem<UcoreDSEngine>();
}

void AFirstPersonShootCPPProjectile::OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	// Only add impulse and destroy projectile if we hit a physics
	if ((OtherActor != NULL) && (OtherActor != this) && (OtherComp != NULL) && OtherComp->IsSimulatingPhysics())
	{
		OtherComp->AddImpulseAtLocation(GetVelocity() * 100.0f, GetActorLocation());

		Destroy();
	}
}

void AFirstPersonShootCPPProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	//if the object was dynamically created, just return
	if (ActorHasTag("coreDSCreated"))
	{
		return;
	}

	//coreDS Unreal
	//Send the Bullet location and velocity
	CVariant lValues;

	FVector ActorLocation = GetRootComponent()->GetComponentLocation();
	FVector ActorVelocity = GetVelocity();

	double x = 0, y = 0, z = 0;
	UcoreDSSettings* lSettings = const_cast<UcoreDSSettings*>(GetDefault<UcoreDSSettings>());
	// Unreal centimeters to meters. Unreal X is north and Y is east, as for the heading
	UCoreDSCoordinateConversion::EnuToEcef(ActorLocation.Y / 100, ActorLocation.X / 100, ActorLocation.Z / 100,
		lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
		x, y, z);

	lValues["Location.x"] = x;
	lValues["Location.y"] = y;
	lValues["Location.z"] = z;

	// The velocity, in geocentric (ECEF) metres per second, for the dead reckoning of the receivers: the
	// difference between the position one second later and the position
	const FVector lLocationInOneSecond = ActorLocation + ActorVelocity;
	double xLater = 0, yLater = 0, zLater = 0;
	UCoreDSCoordinateConversion::EnuToEcef(lLocationInOneSecond.Y / 100, lLocationInOneSecond.X / 100, lLocationInOneSecond.Z / 100,
		lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
		xLater, yLater, zLater);

	lValues["Velocity.x"] = xLater - x;
	lValues["Velocity.y"] = yLater - y;
	lValues["Velocity.z"] = zLater - z;

	//The first argument is the object type, followed a unique identifier, then the values
	if (Engine) Engine->updateObject(GetFName().ToString(), "Bullet", lValues);
}

void AFirstPersonShootCPPProjectile::Destroyed()
{
	// If the object was not created by coreDS Unreal (ie, this is a locally created object)
	// Delete it
	if (!ActorHasTag("coreDSCreated"))
	{
		if (Engine) Engine->deleteObject(GetFName().ToString());
	}

	Super::Destroyed();
}