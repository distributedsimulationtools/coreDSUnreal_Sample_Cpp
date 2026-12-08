C++ sample
==========

This is a sample project to be used with `coreDS Unreal <https://www.ds.tools/products/hla-dis-unreal-engine-4/>`__ and `Unreal Engine <https://www.unrealengine.com>`__ 5.2 or later. You can request a free trial at https://www.ds.tools/contact-us/trial-request/

coreDS Unreal must already be installed and activated to use this project. coreDS Unreal is not enabled by default: the sample's ``FirstPersonShootCPP.uproject`` already enables it (``coreDSModule``).

This sample uses C++ instead of Blueprints. You still need the Unreal Editor to manage the coreDS configuration files. The base project is the First Person template, C++ version, provided by Epic Games.

The sample project uses the following coreDS concepts:

- Connect
- Disconnect
- Send Update Object (send EntityStatePDU, or RegisterObjectInstance and UpdateAttributeValues)
- Send Message (send a FirePDU or a WeaponFire interaction)
- Receive Update Object (receive EntityStatePDU, or DiscoverObjectInstance and ReflectAttributeValues)
- Receive Message (receive a FirePDU or a WeaponFire interaction)
- Delete Objects (EntityStatePDU timeout or RemoveObjectInstance)

Getting started
---------------

First, add the required modules to your application. In ``FirstPersonShootCPP.Build.cs``, ``coreDSActorComponentModule``, ``coreDSSettings`` and ``coreDS`` are added to the PublicDependencyModuleNames array:

.. code-block:: csharp

   PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "coreDSActorComponentModule", "coreDSSettings", "coreDS" });

coreDS Unreal must also be enabled in your ``.uproject`` file:

.. code-block:: json

   "Plugins": [
       {
           "Name": "coreDSModule",
           "Enabled": true
       }
   ]

Most functions are declared in these header files:

.. code-block:: cpp

   #include "coreDSSettingsClass.h"
   #include "coreDSEngine.h"
   #include "coreDS_BPCoordinateConversion.h"

The first step is to tell coreDS Unreal which objects, object attributes, messages and message parameters your simulator supports. The names you define are not related to the distributed simulation protocol you plan to use. They are only used internally, from C++, Blueprints or the mapping interface.

You can place this code anywhere. For simplicity, the sample does it in the game mode constructor (``FirstPersonShootCPPGameMode.cpp``):

.. code-block:: cpp

   // coreDS Unreal
   // declare the objects and messages the sample sends and receives, so they can be mapped in the coreDS
   // configuration window. They are also in Config/DefaultcoreDS.ini; you can declare them in
   // Edit > Project Settings > Plugins > coreDS instead. The other settings, such as the reference point,
   // are only in the project settings.
   UcoreDSSettings* lSettings = const_cast<UcoreDSSettings*>(GetDefault<UcoreDSSettings>());

   //Objects your simulator sends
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

   //Messages your simulator sends
   lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.x");
   lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.y");
   lSettings->SupportedOutputMessages.AddUnique("ShotFired.Location.z");

   //Objects your simulator receives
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

   //Messages your simulator receives
   lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.x");
   lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.y");
   lSettings->SupportedInputMessages.AddUnique("ShotFired.Location.z");

The "Output" lists hold what the simulator sends and the "Input" lists what it receives. Here, we send and receive a Gun object with a location, an orientation and a velocity, and a Bullet object with a location and a velocity. The sample also sends and receives a ShotFired message with a location.

The format of object and message names is NAME.PROPERTY. The object or message name is always the part before the first dot.

``UcoreDSEngine``, the coreDS Unreal engine, is a game instance subsystem. The sample gets it in ``BeginPlay`` and keeps it in its ``Engine`` member:

.. code-block:: cpp

   Engine = GetGameInstance()->GetSubsystem<UcoreDSEngine>();

The next step is to configure an actual connection with a distributed simulation protocol. coreDS supports HLA (High-Level Architecture) and DIS (Distributed Interactive Simulation).

You can open the configuration window either by running the game or from Tools > Distributed Simulation > coreDS Unreal > Show coreDS UI.

This sample comes with 5 preconfigured configurations, in ``Content/coreDS``:

- ``DIS.coreDS``: DIS v5
- ``HLA_Player1.coreDS``: HLA 1516e with the RPR FOM 2.0
- ``HLA_Player2.coreDS``: HLA 1516e with the RPR FOM 2.0
- ``CIGI_Host.coreDS``: CIGI 4, host
- ``CIGI_IG.coreDS``: CIGI 4, image generator (see `CIGI`_)

.. image:: Doc/Images/ConfigurationSelection.png
   :alt: Configuration selection window

The FOM files are given by name only: the HLA configurations use the RPR FOM shipped with the sample, ``Content/coreDS/RPR_FOM_v2.0_1516-2010.xml``, next to the configurations, and the DIS configuration uses ``DIS_V5_IEEE_1278.1-1995_expert.xml``, shipped with coreDS Unreal in the plugin's ``ThirdParty/coreDS/bin`` folder (``coreDSModule/ThirdParty/coreDS/bin/VC143/x64/Release`` on Windows).

All the coreDS Unreal samples can run at the same time and see each other's entities. Their DIS configurations are DIS 5 on port 3000, exercise 1, listen on every network adapter (``0.0.0.0``) and broadcast to ``255.255.255.255``; each sample has its own Application Number (Automatic Mode 3010, Model Integration 3020 and 3021, First Person Shooter 3030, C++ 3040, Cesium 3050), since two simulators with the same Site and Application Numbers get their entities mixed up. Their HLA configurations join the ``coreDSUnreal`` federation with the RPR FOM 2.0 through the DLC (Dynamic Link Compatible) 1516e plugin, each with its own federate name.

In this sample, the coordinates are converted in C++ (see `Coordinate conversion`_), so the DIS and HLA mappings use no conversion script.

Let's take a look at each configuration.

DIS
---

Configure the network adapter: click the "Network Interface Address" drop-down list and select your active network adapter. Set the destination address for your network too.

.. image:: Doc/Images/DISConnectionConfiguration.png
   :alt: DIS connection configuration

Receiving
~~~~~~~~~

Even if DIS does not explicitly support subscriptions, coreDS supports incoming filtering. First, we must let coreDS know that we want to receive the EntityStatePDU and the FirePDU.

.. image:: Doc/Images/DIS_Receiver_PubSub.png
   :alt: DIS subscription

Then comes the mapping configuration. To receive, we care about the "Mapping In".

The first step is to map a protocol object or message to a local object or message. The names you defined in the settings are listed in the drop-down list next to each protocol object or message: link Entity State to Gun and to Bullet, and Fire to ShotFired.

.. image:: Doc/Images/DISMappingIn.png
   :alt: DIS Mapping In, object mapping

Then you must map the local properties to the protocol properties. When receiving, we only map the values we are interested in: here, the location, the orientation and the linear velocity, for the dead reckoning (see `Dead reckoning`_).

Gun and Bullet are both mapped from the Entity State PDU, so the mapping alone cannot tell them apart: the EntityType does. The Gun is sent as a life form (``3.1.``) and the Bullet as a munition (``2.1.``). coreDS supports complex filtering with its Lua scripting engine. To filter the Guns, the "On Data Received" script of the EntityType group is ``FilterGun.lua``: it checks the EntityType and tells coreDS to discard the update when it is not a Gun (``3.1.``, a land life form). ``FilterBullet.lua`` does the same for the Bullets. Scripts are located in ``Content/coreDS/Script``.

.. code-block:: lua

   require("__concatenateEntityType")

   function startswith(text, prefix)
       return text:find(prefix, 1, true) == 1
   end

   function FilterGun (value)
      -- Keeps the entity types starting with 3.1 (life forms), discards everything else

      local entitykind = __concatenateEntityType(value)

      if(startswith(entitykind, "3.1.") ~= true) then
         discardUpdate()
      end
   end

Sending
~~~~~~~

Then, we must let coreDS know that we want to send the EntityStatePDU and the FirePDU. They are on the same Publication and Subscription tab as the received PDUs (see the screenshot above).

Then comes the mapping configuration. To send, we care about the "Mapping Out".

The first step is to map a local object or message to a protocol object or message. The names you defined in the settings are listed in the "+" list. Link each local object or message to a protocol object or message with the drop-down list next to its name.

Then you must map the local properties to the protocol properties. When sending, you must fill the complete structure. Static values can be set at this point. Map Location, Orientation and the linear velocity (``Velocity``) to the local properties, and set the dead reckoning algorithm to 2 (FPW), so that the receivers move the Gun and the Bullet between two updates.

.. image:: Doc/Images/DISMappingOut.png
   :alt: DIS Mapping Out

HLA
---

For both configurations, you need a valid FOM file. The sample provides an RPR FOM 2.0 compliant FOM file, ``Content/coreDS/RPR_FOM_v2.0_1516-2010.xml``. Although this sample is configured for the RPR FOM, you can load the FOM file of your choice.

.. image:: Doc/Images/HLAConnectionConfiguration.png
   :alt: HLA federate parameters

coreDS supports a wide range of RTIs, from the legacy DMSO RTI (HLA 1.3) to HLA 1516e compliant RTIs like the Pitch RTI or the MAK RTI. The complete list of supported RTIs can be found at https://www.ds.tools/products/coreds/detailed-features-list/

If you are using the default configuration, you must select an HLA Evolved (1516e) compliant RTI.

.. image:: Doc/Images/HLAConnectionRTISettings.png
   :alt: HLA RTI settings

The HLA configurations of this sample map the Gun and Bullet objects. They do not map the ShotFired message.

Receiving
~~~~~~~~~

First, we must let coreDS know that we want to receive the Spatial attribute of HLAobjectRoot.BaseEntity.PhysicalEntity.Lifeform.Human and HLAobjectRoot.BaseEntity.PhysicalEntity.Munition.

.. image:: Doc/Images/HLA_Receiver_PubSub.png
   :alt: HLA publication and subscription

Then comes the mapping configuration. To receive, we care about the "Mapping In".

The first step is to map a protocol object to a local object: Human to Gun and Munition to Bullet.

Then you must map the local properties to the protocol properties. When receiving, we only map the values we are interested in: here, the location, the orientation and the velocity vector of the Spatial attribute.

.. image:: Doc/Images/HLAMappingIn.png
   :alt: HLA Mapping In

Sending
~~~~~~~

First, we must let coreDS know that we want to send the Spatial attribute of the same object classes (see the publication and subscription screenshot above).

Then comes the mapping configuration. To send, we care about the "Mapping Out": Gun to Human and Bullet to Munition.

Then you must map the local properties to the protocol properties. When sending, you must fill the complete structure. Static values can be set at this point. Map the location, the orientation and the velocity vector (``Velocity``) of the Spatial attribute to the local properties, and set the dead reckoning algorithm to 2 (FPW).

.. image:: Doc/Images/HLAMappingOut.png
   :alt: HLA Mapping Out

CIGI
----

All the coreDS Unreal samples can also run together over CIGI 4 (Common Image Generator Interface, SISO-STD-013-2014), the protocol between a host, which runs the simulation, and the image generators (IGs), which draw it. One host drives every IG: it sends to the multicast group ``239.255.0.1`` on the IG port, 8004, and the IGs answer on the host port, 8005. Each sample can be the host (``CIGI_Host.coreDS``) or an IG (``CIGI_IG.coreDS``); the Cesium sample is an IG only. Run one host at a time, and as many IGs as you want, on the same computer or on other computers of the network: the host does not wait for the IGs (asynchronous, 60 frames per second), so several IGs can share a computer. The host sends nothing until an IG is in Operate mode. If your network does not carry multicast, set the peer address of the connection to the address of the IG, or to ``127.0.0.1`` on a single computer.

CIGI places the entities in latitude and longitude in degrees and altitude in metres, and orients them with a yaw, a pitch and a roll in degrees from north, east and down. It sends the entity type only in the Entity Control packet, and coreDS receives each packet of an entity as an update of its own. ``__CIGIEntityType.lua`` keeps the type of each entity from its Entity Control, so the Entity Position packets that follow get it too; the filter scripts ``FilterCIGIGun.lua`` and ``FilterCIGIBullet.lua`` use it as ``FilterGun.lua`` and ``FilterBullet.lua`` do for DIS. An update without a position, and an entity whose Entity Control has not been received yet, are ignored.

This sample works in geocentric coordinates (see `Coordinate conversion`_), so its CIGI scripts convert between geocentric coordinates and CIGI, with no reference position:

- ``CIGI_Host.coreDS`` sends the Gun (life form, 3.1) and the Bullets (munition, 2.1) as an Entity Control, an Entity Position and a Velocity Control. ``convertECEFPoseToCIGI.lua`` converts the location and the Euler angles (``Orientation.psi``, ``theta`` and ``phi``; a Bullet has none), and ``convertECEFVelocityToCIGI.lua`` the velocity, to north, east and down in metres per second. The host moves the entities with their velocity at each of its frames (extrapolation), so they move smoothly between two updates of the sample.
- ``CIGI_IG.coreDS`` maps the received life forms to ``Gun`` and the munitions to ``Bullet``. The "On Update" scripts of each mapping are its filter, then ``convertPoseFromCIGIToECEF.lua``, which gives the location and the Euler angles the sample expects. Scripts are located in ``Content/coreDS/Script``.

CIGI has no fire packet, so the host sends ShotFired as an event of its own, which an IG that does not know it ignores: a Component Control of class Event (12) and Component ID 1. Its six Component Data words hold the latitude and the longitude in degrees and the altitude in metres of the shot, each a float64 in two words, the most significant first:

- ``CIGI_Host.coreDS`` maps ShotFired to ``CIGImessage.ComponentControl``: the class, the ID and the state (1) are values, and ``convertShotFiredToCIGIEvent.lua`` converts ``Location.x``, ``y`` and ``z`` to the latitude, the longitude and the altitude, and writes them in the Component Data words.
- ``CIGI_IG.coreDS`` maps ``CIGImessage.ComponentControl`` to ShotFired. ``convertShotFiredFromCIGIEvent.lua`` discards the other Component Control messages and gives the location of the shot in geocentric coordinates, as ``Location.x``, ``y`` and ``z``, as DIS does. ``shotFiredMessageReceived`` is called as for a DIS Fire PDU.

Both scripts use ``__CIGIFloat64.lua``, which converts a float64 to two 32-bit words and back.

Coordinate conversion
---------------------

DIS and the RPR FOM use geocentric (ECEF) coordinates in metres. Unreal uses a flat world in centimetres. In this sample, X is north and Y is east. The sample converts the coordinates in C++ with ``UCoreDSCoordinateConversion``, around the reference latitude, longitude and altitude of the Scene settings.

When sending, Unreal centimetres are divided by 100 and the east and north axes are passed to ``EnuToEcef`` (``FirstPersonShootCPPCharacter.cpp``):

.. code-block:: cpp

   UcoreDSSettings* lSettings = const_cast<UcoreDSSettings*>(GetDefault<UcoreDSSettings>());

   // Unreal centimeters to meters. Unreal X is north and Y is east, as for the heading
   UCoreDSCoordinateConversion::EnuToEcef(ActorLocation.Y / 100, ActorLocation.X / 100, ActorLocation.Z / 100,
       lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
       x, y, z);

When receiving, the ``EcefToEnu`` result is multiplied by 100, and its north and east axes become Unreal X and Y (``FirstPersonShootCPPGameMode.cpp``):

.. code-block:: cpp

   UCoreDSCoordinateConversion::EcefToEnu(Values["Location.x"].toDouble(), Values["Location.y"].toDouble(), Values["Location.z"].toDouble(),
       lSettings->ReferenceLatitude, lSettings->ReferenceLongitude, lSettings->ReferenceAltitude,
       xEnu, yEnu, zEnu);

   // Meters to Unreal centimeters
   xEnu = xEnu * 100;
   yEnu = yEnu * 100;
   zEnu = zEnu * 100;

   // ...

   // Unreal X is north and Y is east, as for the heading
   FVector lNewLocation(yEnu, xEnu, zEnu);

The orientation is converted with ``UCoreDSCoordinateConversion::HeadingPitchRollToEuler`` and ``EulerToHeadingPitchRoll``. The Gun sends the resulting Euler angles as ``Orientation.psi``, ``Orientation.theta`` and ``Orientation.phi``, mapped to the ``Psi``, ``Theta`` and ``Phi`` fields of the DIS and HLA orientation.

Connect
-------

At some point, your simulator must connect to the distributed simulation (HLA or DIS). With DIS, a UDP socket is created. With HLA, a connection to the RTI is attempted: if supported by the HLA version you are using, connect() is called, followed by createFederationExecution (this call can be disabled in the HLA configuration) and joinFederationExecution. Once the federation is joined, the required states, such as time management and publication and subscription, are set.

By default, coreDS Unreal connects when the game starts ("Connect On Start" in the Runtime category of the coreDS settings), which is what this sample does. To connect yourself, turn that setting off and call:

.. code-block:: cpp

   Engine->connect();

Step
----

coreDS Unreal processes the received data, and calls your handlers, when its step function runs. By default, it calls it at each tick ("Enable Automatic Step" in the Runtime category of the coreDS settings). This sample calls it itself, in the game mode's ``Tick``, so its ``DefaultcoreDS.ini`` turns that setting off (``EnableAutomaticStep=False``); with both, the received data would be processed twice at each tick:

.. code-block:: cpp

   void  AFirstPersonShootCPPGameMode::Tick(float DeltaSeconds)
   {
       Super::Tick(DeltaSeconds);

       // Move the discovered entities along their velocity since their last update (see "Dead reckoning")
       deadReckonDiscoveredObjects(DeltaSeconds);

       if (Engine)
       {
           Engine->step();
       }
   }

Disconnect
----------

When disconnecting, a DIS configuration closes the socket. HLA calls resignFederationExecution and destroyFederationExecution. The sample disconnects in the game mode's ``EndPlay``:

.. code-block:: cpp

   // coreDS Unreal
   if (Engine) Engine->disconnect();

Send Update Object (send EntityStatePDU or UpdateAttributeValues)
-----------------------------------------------------------------

To send an object update, fill a ``CVariant`` with the values (it converts to the ``FCoreDSVariant`` that ``updateObject`` takes), then call ``updateObject`` with a unique object name, the object type and the values. All names must match the names configured in the coreDS Unreal settings.

With HLA, the first call for an object registers it (registerObjectInstance), and each call sends updateAttributeValues.

With DIS, an EntityStatePDU is sent.

From ``FirstPersonShootCPPProjectile.cpp``:

.. code-block:: cpp

   CVariant lValues;

   // ... x, y, z converted with EnuToEcef, see "Coordinate conversion"

   lValues["Location.x"] = x;
   lValues["Location.y"] = y;
   lValues["Location.z"] = z;

   // ... the velocity, in geocentric metres per second: the difference between the position one second later and the position

   lValues["Velocity.x"] = xLater - x;
   lValues["Velocity.y"] = yLater - y;
   lValues["Velocity.z"] = zLater - z;

   if (Engine) Engine->updateObject(GetFName().ToString(), "Bullet", lValues);

The Bullet sends its update once a second (``PrimaryActorTick.TickInterval = 1.0f``), like the Gun, so it does not flood the network: the receivers move it between two updates from its velocity (see `Dead reckoning`_). The Gun sends its velocity the same way, from ``FirstPersonShootCPPCharacter.cpp``.

Send Message (send a FirePDU or a WeaponFire interaction)
---------------------------------------------------------

Sending a message works the same way: fill the values, then call ``sendMessage``. All names must match the names configured in the coreDS Unreal settings.

With HLA, an interaction is sent.

With DIS, a FirePDU is sent.

From ``FirstPersonShootCPPCharacter.cpp``:

.. code-block:: cpp

   CVariant lValues;

   // ... x, y, z converted with EnuToEcef, see "Coordinate conversion"

   lValues["Location.x"] = x;
   lValues["Location.y"] = y;
   lValues["Location.z"] = z;

   if (Engine) Engine->sendMessage("ShotFired", lValues);

Receive Update Object (receive EntityStatePDU or ReflectAttributeValues)
------------------------------------------------------------------------

To receive object updates, register an object update handler for an object name of the coreDS Unreal settings.

In C++, this is a three-step process:

#. Declare the delegate and bind the callback function.

   .. code-block:: cpp

      //New gun position received
      FObjectUpdateHandler lObjectUpdateHandlerForGuns;
      lObjectUpdateHandlerForGuns.BindUFunction(this, "gunUpdated");

#. Register the callback for the object type.

   .. code-block:: cpp

      Engine->registerObjectUpdateHandler("Gun", lObjectUpdateHandlerForGuns);

#. Define the ``gunUpdated`` function, declared as a ``UFUNCTION()``. The values are received in an ``FCoreDSVariant``, indexed by the names of the mapping. ``ObjectName`` is the unique object identifier.

   .. code-block:: cpp

      void  AFirstPersonShootCPPGameMode::gunUpdated(FCoreDSVariant Values, FString ObjectName)
      {
          spawnActorBasedOntype(DefaultPawnClass, Values, ObjectName);
      }

Then, each time a Gun is received, ``gunUpdated`` is called.

The sample also keeps a map of the discovered objects (``spawnActorBasedOntype``). If the object name is not in the map yet, a new actor is spawned; otherwise, the existing actor is updated. You will most likely need to adapt that part to your requirements. A few points the sample takes care of:

- The map holds weak pointers (``TWeakObjectPtr``), and each spawned actor tells the game mode when it is destroyed (its ``OnDestroyed`` event), so the map forgets it and the next update of its object spawns a new actor.
- The received updates move the actor: the sample turns off its movement components, which would make a Gun fall and a Bullet fly away between two updates, and its life span, so a received Bullet stays until its object is removed.
- A Bullet has no orientation: the orientation is converted only when the update has one, and otherwise the actor is moved without being turned.
- The class of a received Bullet is the projectile class of the default pawn class, so a Bullet can be received while the player has no pawn.

Dead reckoning
~~~~~~~~~~~~~~

The Gun and the Bullet are updated only once a second, so between two updates, the receivers dead reckon them: they move each one along the velocity of its last update (first order, the DIS and RPR FPW algorithm). The sample keeps the velocity of each discovered object, converted from geocentric metres per second to Unreal centimetres per second, and moves the actors at each tick, before ``step`` processes the new updates (``FirstPersonShootCPPGameMode.cpp``):

.. code-block:: cpp

   for (const TPair<FString, FDiscoveredObject>& lPair : mDiscoveredObject)
   {
       AActor* lActor = lPair.Value.Actor.Get();
       if (IsValid(lActor) && !lPair.Value.Velocity.IsZero())
       {
           lActor->AddActorWorldOffset(lPair.Value.Velocity * DeltaSeconds, false, nullptr, ETeleportType::TeleportPhysics);
       }
   }

The updates are sent at a fixed rate, not when the dead reckoned position drifts from the real one: when a player stops or turns, a remote Gun keeps going until the next update, then jumps back. The other coreDS Unreal samples dead reckon the received objects too, with Automatic Mode.

Receive Message (receive a FirePDU or a WeaponFire interaction)
---------------------------------------------------------------

To receive a message, register a message update handler. The strategy is the same:

.. code-block:: cpp

   // WeaponFire message received
   FMessageUpdateHandler lMessageUpdateHandlerWeaponFire;
   lMessageUpdateHandlerWeaponFire.BindUFunction(this, "shotFiredMessageReceived");

.. code-block:: cpp

   ///Register a callback to a message is received
   Engine->registerMessageUpdateHandler("ShotFired", lMessageUpdateHandlerWeaponFire);

.. code-block:: cpp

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

Delete Objects (deleteObjectInstance)
-------------------------------------

With DIS, you must tell coreDS when an object is no longer active; otherwise, coreDS keeps sending its keep-alive updates. With HLA, the object must be deleted from the federation. The sample deletes its objects when the actor is destroyed:

.. code-block:: cpp

   if (Engine) Engine->deleteObject(GetFName().ToString());

Detect Deleted Objects (EntityStatePDU timeout or RemoveObjectInstance)
-----------------------------------------------------------------------

Let's add a handler for objects removed from the distributed simulation. With DIS, this happens when no EntityStatePDU of an object has been received for the remote entity timeout of the configuration (``KeepAliveTimeout``, 10 seconds in ``DIS.coreDS``), whatever the DIS version. With HLA, the handler is called when a removeObjectInstance callback is received.

As before, we first declare a delegate:

.. code-block:: cpp

   // An object has been removed
   FObjectRemovedHandler lObjectRemovedHandler;
   lObjectRemovedHandler.BindUFunction(this, "objectRemoved");

Then we register it for each object type:

.. code-block:: cpp

   ///Register a callback to an object removed
   Engine->registerObjectRemovedHandler("Gun", lObjectRemovedHandler);
   Engine->registerObjectRemovedHandler("Bullet", lObjectRemovedHandler);

Finally, we define the function, declared as a ``UFUNCTION()``:

.. code-block:: cpp

   void  AFirstPersonShootCPPGameMode::objectRemoved(FString ObjectName)

It takes the object out of the map of the discovered objects and destroys its actor (``Destroy()``).

Source code locations
---------------------

Everything related to receiving objects and messages is in ``FirstPersonShootCPPGameMode.cpp``.

Sending the Gun location, orientation and velocity and the ShotFired message is in ``FirstPersonShootCPPCharacter.cpp``.

Sending the Bullet location and velocity is in ``FirstPersonShootCPPProjectile.cpp``.

Most changes are marked with a "coreDS Unreal" comment.

Overriding the error message handler
------------------------------------

By default, errors are displayed in the upper left corner of the screen. Register an error handler to show them in a different UI.

#. Declare the delegate.

   .. code-block:: cpp

      FErrorReceivedHandler lErrorHandler;
      lErrorHandler.BindUFunction(this, "printErrorDelegate");

#. Register the callback with coreDS Unreal.

   .. code-block:: cpp

      ///Register a callback to report an error
      Engine->registerErrorReceivedHandler(lErrorHandler);

#. Define the function, declared as a ``UFUNCTION()``.

   .. code-block:: cpp

      void AFirstPersonShootCPPGameMode::printErrorDelegate(FString Message, int Errorcode)
      {
          GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, *Message);
          UE_LOG(LogClass, Log, TEXT("coreDS: %s"), *Message);
      }

Setting your origin
-------------------

The Unreal world is flat, so its coordinates must be converted for DIS and HLA (RPR FOM). The conversion is centred on a reference location.

To set it, go to Edit > Project Settings > Plugins > coreDS and set "Reference Latitude", "Reference Longitude" and "Reference Altitude" in the Scene category.

.. image:: Doc/Images/ConfigurationSceneLatLon.png
   :alt: Scene settings

The sample uses latitude 46.829853, longitude -71.254028 and altitude 5 m, saved in ``Config/DefaultcoreDS.ini``. Two instances of the sample place each other's actors at the right spot because they use the same reference point and the same level.
