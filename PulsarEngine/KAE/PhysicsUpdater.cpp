#include <MarioKartWii/Input/ControllerHolder.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartSub.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <KAE/KMPAREAExpander.hpp>
#include <core/rvl/OS/OS.hpp>

// This is where most of the mechanics get applied. EarlyPhysicsUpdate runs once per frame for every player (Also CPUs)
namespace MKWG {
namespace Race {

void PrevPhysicsState(u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KAE.prevOnRail = (KAE.onRail && KAE.ground);
    KAE.prevHop = KAE.hop;
    KAE.prevMega = KAE.mega;
    KAE.prevMushroom = KAE.mushroom;
    KAE.prevShocked = KAE.shocked;
    KAE.prevStar = KAE.star;
    KAE.prevOob = KAE.oob;
    KAE.prevAirSpeedUp = KAE.airSpeedUp;
    KAE.prevAntiGrav = KAE.antiGrav;
    KAE.prevGlider = KAE.glider;
    KAE.prevGround = KAE.ground;
}

static void EarlyPhysicsUpdate(Kart::Physics& physics, float dt, float maxSpeed, int air) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    Kart::Manager* kartManager = Kart::Manager::sInstance;
    if (!kmp || !kartManager) return;

    if (!IsExpanderTrack()) {
        physics.Update(false, dt, maxSpeed);
        return;
    }

    const u8 playerId = FindPlayerByPhysics(physics);

    Kart::Player* player = kartManager->GetKartPlayer(playerId);
    if (!player) return;
    Kart::Movement* movement = player->kartSub->kartMovement;
    if (!movement) return;
    Kart::Status* status = player->kartSub->kartStatus;
    Input::State* inputState = &player->kartSub->GetControllerHolder().inputStates[0];
    if (!inputState) return;

    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    GliderState(*movement, physics, playerId);
    if (KAE.inGlider) {
        GliderMovement(*movement, playerId);
        UpdateYaw(physics, playerId);
        UpdateRoll(physics, playerId);
        UpdateFlightDirection(*movement, physics, playerId);
        UpdateLift(*movement, physics, playerId);
    }
    
    if (!KAE.isRespawning) {
        if (KAE.configGrav) ConfigurableGravity(physics, playerId);
        if (KAE.pointGrav) PointGravity(physics, playerId);
        if (KAE.antiGrav) {
            AntiGravity(*movement, playerId);
            AntiGravPhysics(physics, playerId);
        }
    }

    if (!KAE.configGrav && !KAE.pointGrav && !KAE.antiGrav) {
        KAE.camera = false;
        SetWheelieSteepness(false, playerId);
    }
    else RespawnInTiltedGravity(physics, playerId);

    AirBoost(*movement, playerId);
    
    if (KAE.windy) Wind(physics, playerId);

    if (KAE.onRail && KAE.ground && !KAE.isRailRiding && !KAE.lastPointReached && !KAE.jumped) RailRideStart(*movement, physics, playerId);
    if (KAE.isRailRiding && !KAE.lastPointReached && KAE.onRail && !KAE.jumped) {
        RailRidePhysics(physics, *movement, playerId);
        RailRideCorrection(physics, playerId);
        RailRideRotation(physics, playerId);

        RailRideJumpStart(inputState, physics, *movement, *status, playerId);
        RailRideStop(*movement, playerId);

        DetermineNextPoint(physics, *movement, playerId);
    }
    if (KAE.jumped) RailRideJumpPhysics(*movement, physics, *status, playerId);
    if ((!KAE.onRail || (KAE.air20) && !KAE.isRailRiding) && !KAE.jumped) RailRideReset(*movement, playerId);
    if (!KAE.ground) KAE.lastPointReached = false;

    if (KAE.teleported) RotateSpeedAfterTP(*movement, physics, playerId);
    if (KAE.portal) Teleportation(physics, playerId);
    if (!KAE.portal) KAE.tpTimer = 0;
    
    PrevPhysicsState(playerId);

    physics.Update(false, dt, maxSpeed);
}
kmCall(0x8059fb5c, EarlyPhysicsUpdate);

} // Race
} // MKWG