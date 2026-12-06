// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

//coreDS Unreal
#include "coreDS_BPVariant.h"

#include "FirstPersonShootCPPGameMode.generated.h"

UCLASS(minimalapi)
class AFirstPersonShootCPPGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AFirstPersonShootCPPGameMode();

	//Added for coreDS Unreal
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:

	//List of discovered entities: weak pointers, since Unreal can destroy the actors
	TMap<FString, TWeakObjectPtr<AActor>> mDiscoveredObject;
	FCriticalSection mDiscoveredObjectMutex;

	//Callback when the actor of a discovered entity is destroyed
	UFUNCTION()
		void discoveredActorDestroyed(AActor* DestroyedActor);

	UFUNCTION()
		void printErrorDelegate(FString Message, int Errorcode);

	UFUNCTION()
		void gunUpdated(FCoreDSVariant Values, FString ObjectName);

	UFUNCTION()
		void bulletUpdated(FCoreDSVariant Values, FString ObjectName);

	UFUNCTION()
		void shotFiredMessageReceived(FCoreDSVariant Values);

	UFUNCTION()
		void objectRemoved(FString ObjectName);

	//The default object of the default pawn class, for its projectile class and fire sound
	const class AFirstPersonShootCPPCharacter* getDefaultCharacter() const;

	//Helper function to spawn objects
	void  spawnActorBasedOntype(TSubclassOf<AActor> ActorType, FCoreDSVariant Values, FString ObjectName);

	UcoreDSEngine *Engine;
};



