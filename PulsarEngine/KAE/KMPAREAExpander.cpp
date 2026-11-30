#include <kamek.hpp>
#include <runtimeWrite.hpp>
#include <MarioKartWii/Input/ControllerHolder.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Kart/KartValues.hpp>
#include <MarioKartWii/Kart/Hitbox.hpp>
#include <MarioKartWii/KCL/Collision.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <MarioKartWii/RKNet/RKNetController.hpp>
#include <PulsarSystem.hpp>
#include <KAE/KMPAREAExpander.hpp>
#include <core/rvl/OS/OS.hpp>

// KMP AREA Expander [BlueLeopard]

/*
Air boost Beta. Could use adjustments but not high priority in my opinion
Anti-gravity v1.5. Doesn't work awesomely since like items and camera, but pure physics is good
Conditional Objects v2.0. Works great. Will add one more feature where only the collision is disabled for if you want to use it simply to cause less lag in a track
Glider v2.0. Works great. May need minor adjustments in the future but overall I'm happy
Pointgravity Alpha. Never tested, but the structure is set up.
Railride v2.0. Should add some effects to it, but other than that it works phenomenally, especially with the ignoring of the y value and just using groundNormal for the 3d direction
Teleportation v1.0. Works like it should work. Could definitely use a camera change so that the POV is right behind the vehicle at all times, but that's a minor adjustment and is not a high priority
Wind Alpha. Never tested, but the structure is set up.
*/
namespace MKWG {
namespace Race {


kmRuntimeUse(0x808B5AE8); //wheelie steepness changer, used for anti-gravity [Gab]
KMPAREAExpander KMPAREAExpand[12];
float speedFactor = 1.0f;

KMPAREAExpander::KMPAREAExpander() {
    Reset();
}

void KMPAREAExpander::Reset() {
    // Shared Gravity values
    upDown = 0.0f;
    camera = false;

    // Conditional objects (AREA 0x0C)
    conditionalObject = -1;
    condObj = false;
    prevCondObj = false;

    // Configurable gravity (AREA 0x0D)
    configurableGravity = -1;
    configGrav = false;
    configGravMode = 0;
    configGravCnptIndex = 0;
    configGravStrength = 0.0f;
    configGravVec.x = configGravVec.y = configGravVec.z = 0.0f;

    // Anti-gravity (AREA 0x0E)
    antiGravity = -1;
    antiGrav = false;
    prevAntiGrav = false;
    antiGravVec.x = antiGravVec.y = antiGravVec.z = 0.0f;

    // Point gravity (AREA 0x0F)
    pointGravity = -1;
    pointGrav = false;
    pointGravCnptIndex = 0;
    pointGravFalloff = 0.0f;
    pointGravStrength = 0.0f;
    pointGravVec.x = pointGravVec.y = pointGravVec.z = 0.0f;

    // Glider (AREA 0x10)
    gliding = -1;
    glider = false;
    inGlider = false;
    gliderGravity = 0.0f;
    liftMemory = 0.0f;
    gliderYaw = 0.0f;
    gliderRoll = 0.0f;
    flightDir.x = flightDir.y = flightDir.z = 0.0f;

    // Wind (AREA 0x11)
    wind = -1;
    windy = false;
    windPower = 0.0f;
    windDir.x = windDir.y = windDir.z = 0.0f;

    // Air boost (AREA 0x12)
    airRing = -1;
    airSpeedUp = false;
    prevAirSpeedUp = false;
    airBoosterDuration = 0.0f;

    // Rail ride (AREA 0x13)
    rail = -1;
    onRail = false;
    isRailRiding = false;
    lastPointReached = false;
    routeId = 0;
    nextPoint = 0;
    firstPoint = 0;
    railSpeed = 0.0f;
    jumped = false;
    jumpSpeed = 0.0f;
    upVel.x = upVel.y = upVel.z = 0.0f;
    sideVel.x = sideVel.y = sideVel.z = 0.0f;

    // Teleportation (AREA 0x14)
    teleport = -1;
    portal = false;
    teleported = false;
    tpTimerFrames = 0;
    tpTimer = 0;
    teleportCnptIndex = 0;

    // AREA detection (UpdateAREAFlag, every AREA mechanic)
    memset(flagPermStay, false, sizeof(flagPermStay));
    memset(flagKCLStay, false, sizeof(flagKCLStay));
    memset(flagLatched, false, sizeof(flagLatched));
    memset(latchedArea, -1, sizeof(latchedArea));
    areaPadding = 0;

    // Flags
    accelerate = false;
    brake = false;
    drift = false;
    hop = false;
    wheelie = false;
    mtBoost = false;

    justTricked = false;
    inATrick = false;
    isRespawning = false;

    ground = false;
    boost = false;
    wall = false;
    oob = false;
    air20 = false;
    respawn = false;
    hit = false;

    mushroom = false;
    star = false;
    mega = false;
    tc = false;
    bullet = false;
    feather = false;
    stopped = false;
    shocked = false;

    xInput = 0.0f;
    yInput = 0.0f;
    zInput = 0.0f;

    kclFlag = 0;
    floorNormal.x = floorNormal.y = floorNormal.z = 0.0f;
    floorNormal0.x = floorNormal0.y = floorNormal0.z = 0.0f;

    // Previous-frame copies (filled in PrevPhysicsState)
    prevOnRail = false;
    prevHop = false;
    prevMega = false;
    prevMushroom = false;
    prevShocked = false;
    prevStar = false;
    prevOob = false;

    // Stats
    handling = 0.0f;
    handlingSpeed = 0.0f;
    acceleration = 0.0f;
    baseSpeed = 0.0f;
    hardSpeedLimit = 0.0f;
    statsFound = false;

    kmRuntimeWrite16A(0x808B5AE8, 0x3F00); // normal wheelie steepness (anti-gravity) [Gab]
}

bool UpdateAREAFlag(s16 areaIndex, bool prevFlag, u8 playerId, u8 mechNum) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    const bool canLatch = (mechNum != 0);

    if (areaIndex < 0) {
        KAE.flagPermStay[mechNum] = false;
        KAE.flagKCLStay[mechNum] = false;
    }

    // outside every AREA, a latched mechanic keeps using the padding of the AREA that latched it
    if (areaIndex < 0 && canLatch && KAE.flagLatched[mechNum]) areaIndex = KAE.latchedArea[mechNum];
    if (areaIndex < 0) return false;

    if (areaIndex >= 0) {
        const AREA* area = kmp->areaSection->GetHolder(areaIndex)->raw;

        KAE.areaPadding = area->padding;
    }

    // unlatch AREA
    if (areaIndex >= 0 && canLatch && (KAE.areaPadding & 0x2000)) {
        KAE.flagLatched[mechNum] = false;
        KAE.flagPermStay[mechNum] = false;
        KAE.flagKCLStay[mechNum] = false;
        return false;
    }

    const u8 lowByte = KAE.areaPadding & 0xFF;
    const bool hasKCLFilter = (lowByte != 0xFF);
    const u32 targetKCLFlag = hasKCLFilter ? (1u << (lowByte & 0x1F)) : 0;

    static const u32 KCL_MASK_OFFROAD = 0x4 | 0x8 | 0x10;
    static const u32 KCL_MASK_BOOST   = 0x40 | 0x80;
    static const u32 KCL_MASK_WALL    = 0x1000 | 0x2000 | 0x8000 | 0x100000 | 0x2000000 | 0x40000000 | 0x80000000;

    const bool boostPanel = (KAE.areaPadding & 0x20) != 0 && (KAE.kclFlag & KCL_MASK_BOOST) != 0;
    const bool offRoad    = (KAE.areaPadding & 0x40) != 0 && (KAE.kclFlag & KCL_MASK_OFFROAD) != 0;
    const bool wall       = (KAE.areaPadding & 0x80) != 0 && (KAE.kclFlag & KCL_MASK_WALL) != 0;

    bool flag = false;

    if (KAE.flagPermStay[mechNum]) flag = true;

    else if ((KAE.areaPadding & 0x100) && !KAE.ground) flag = false;                       // only when on ground
    else if ((KAE.areaPadding & 0x200) && (KAE.ground || !KAE.air20)) flag = false;  // only when in air
    else if ((KAE.areaPadding & 0x800) && KAE.justTricked) flag = false;
    else if (prevFlag && KAE.hit) flag = true;
    else if (hasKCLFilter) {
        // if 14th bit is true, mechanic stays activated until a different KCL type is touched
        if (KAE.kclFlag != 0 && (KAE.areaPadding & 0x4000))
            KAE.flagKCLStay[mechNum] = ((KAE.kclFlag & targetKCLFlag) != 0) || offRoad || boostPanel || wall;

        if ((KAE.kclFlag & targetKCLFlag) != 0) {
            if (KAE.areaPadding & 0x8000) KAE.flagPermStay[mechNum] = true;
            flag = true;
        }
        else flag = KAE.flagKCLStay[mechNum] || offRoad || boostPanel || wall;
    }
    else {
        if (KAE.areaPadding & 0x8000) KAE.flagPermStay[mechNum] = true;
        flag = true;
    }

    // only a real hit inside the AREA can set the latch
    if (flag && areaIndex >= 0 && canLatch && (KAE.areaPadding & 0x1000)) {
        KAE.flagLatched[mechNum] = true;
        KAE.latchedArea[mechNum] = areaIndex;
    }

    return flag;
}

void KMPDetector(Kart::Physics* physics, u8 playerId) {
    const Vec3& pos = physics->position;
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KAE.conditionalObject   = kmp->FindAREA(pos, (u32)-1, (u8)0x0C);
    KAE.configurableGravity = kmp->FindAREA(pos, (u32)-1, (u8)0x0D);
    KAE.antiGravity         = kmp->FindAREA(pos, (u32)-1, (u8)0x0E);
    KAE.pointGravity        = kmp->FindAREA(pos, (u32)-1, (u8)0x0F);
    KAE.gliding             = kmp->FindAREA(pos, (u32)-1, (u8)0x10);
    KAE.wind                = kmp->FindAREA(pos, (u32)-1, (u8)0x11);
    KAE.airRing             = kmp->FindAREA(pos, (u32)-1, (u8)0x12);
    KAE.rail                = kmp->FindAREA(pos, (u32)-1, (u8)0x13);
    KAE.teleport            = kmp->FindAREA(pos, (u32)-1, (u8)0x14);

    KAE.condObj    = UpdateAREAFlag(KAE.conditionalObject, KAE.condObj, playerId, 0);
    KAE.configGrav = UpdateAREAFlag(KAE.configurableGravity, KAE.configGrav, playerId, 1);
    KAE.antiGrav   = UpdateAREAFlag(KAE.antiGravity, KAE.antiGrav, playerId, 2);
    KAE.pointGrav  = UpdateAREAFlag(KAE.pointGravity, KAE.pointGrav, playerId, 3);
    KAE.glider     = UpdateAREAFlag(KAE.gliding, KAE.glider, playerId, 4);
    KAE.windy      = UpdateAREAFlag(KAE.wind, KAE.windy, playerId, 5);
    KAE.airSpeedUp = UpdateAREAFlag(KAE.airRing, KAE.airSpeedUp, playerId, 6);
    KAE.onRail     = UpdateAREAFlag(KAE.rail, KAE.onRail, playerId, 7);
    KAE.portal     = UpdateAREAFlag(KAE.teleport, KAE.portal, playerId, 8);
}

void Flags(const Kart::Status& status, u8 playerId) {
    Input::ControllerHolder& controllerHolder = status.link->GetControllerHolder();
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    u32 bitfield0 = status.bitfield0;
    u32 bitfield1 = status.bitfield1;
    u32 bitfield2 = status.bitfield2;

    KAE.accelerate  = (bitfield0 & 0x1) != 0;
    KAE.brake       = (bitfield0 & 0x2) != 0;
    KAE.drift       = (bitfield0 & (0x8 | 0x4)) != 0;
    KAE.hop         = (bitfield0 & 0x80000) != 0;
    KAE.wheelie     = (bitfield0 & 0x20000000) != 0;
    KAE.mtBoost     = (bitfield1 & 0x100000) != 0;

   //KAE.pmtBoost    = movement.driftState == 4;
    
    KAE.justTricked = (bitfield1 & 0x20) != 0;
    KAE.inATrick    = (bitfield1 & 0x40) != 0;

    KAE.ground      = (bitfield0 & (0x400 | 0x800 | 0x1000 | 0x40000)) != 0;
    KAE.boost       = (bitfield0 & 0x100000) != 0;
    KAE.wall        = (bitfield0 & (0x20 | 0x40)) != 0;
    KAE.oob         = (bitfield0 & 0x10) != 0;
    KAE.air20       = (status.airtime > 19);
    KAE.respawn     = (bitfield1 & 0x2000) != 0;
    KAE.hit         = (bitfield1 & 0x1) != 0;

    KAE.mushroom    = (bitfield0 & 0x4000000) != 0;
    KAE.star        = (bitfield1 & 0x80000000) != 0;
    KAE.mega        = (bitfield2 & 0x8000) != 0 || (bitfield2 & 0x20000000) != 0;
    KAE.tc          = (bitfield2 & 0x20000000) != 0;
    KAE.bullet      = (bitfield2 & 0x8000000) != 0;
    KAE.feather     = (bitfield1 & 0x4000) != 0;
    KAE.stopped     = (bitfield2 & 0x40000) != 0;
    KAE.shocked     = (bitfield2 & 0x80) != 0 || (bitfield2 & 0x10000) != 0;

    KAE.xInput = status.stickX;
    KAE.yInput = status.stickY;
    if (status.airtime >= 2 && (!status.bool_0x96 || status.airtime > 19)) KAE.zInput = controllerHolder.inputStates[0].stick.z;
    else KAE.zInput = 0;

    KAE.kclFlag = 0;
    u16 wheelCount = status.link->GetWheelCount0();
    for (u8 i = 0; i < wheelCount; i++) {
        Kart::CollisionData& floorData = status.link->GetWheelPhysicsCollisionData(i);
        KAE.kclFlag |= floorData.closestFloorFlags;
        if (floorData.floorNor.x != 0.0f || floorData.floorNor.y != 0.0f || floorData.floorNor.z != 0.0f) KAE.floorNormal = floorData.floorNor;
    }
    Kart::CollisionData& floorData = status.link->GetWheelPhysicsCollisionData(wheelCount-1);
    if (floorData.floorNor.x != 0.0f || floorData.floorNor.y != 0.0f || floorData.floorNor.z != 0.0f) KAE.floorNormal0 = floorData.floorNor;
}

float GetTargetSpeed(KMPAREAExpander& KAE) {
    float speed = KAE.baseSpeed;

    if (KAE.mega || KAE.tc) speed = 95.0f * speedFactor;
    if (KAE.star) speed = 105.0f * speedFactor;
    if (KAE.feather) speed = 85;
    if (KAE.mushroom) speed *= 1.4f;
    if (!KAE.mushroom && KAE.mtBoost) speed *= 1.2f;
    // purple mt should be *=1.32f
    if (KAE.shocked) speed *= 0.7f;

    return speed;
}

float GetTargetAcceleration(KMPAREAExpander& KAE) {
    float acceleration = KAE.acceleration;
    
    if (KAE.mega || KAE.tc) acceleration *= 7.0f;
    if (KAE.star) acceleration *= 7.0f;
    if (KAE.feather) acceleration = 85.0f;
    if (KAE.mushroom) acceleration *= 7.0f;
    if (!KAE.mushroom && KAE.mtBoost) acceleration *= 7.0f;
    // purple mt should be *=1.32f
    if (KAE.shocked) acceleration *= 0.7f;

    return acceleration;
}

void FindStats(const Kart::Status& status, Kart::Movement* movement, u8 playerId) {
    const Kart::Stats& stats = status.link->GetStats();
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.statsFound) return;

    KAE.handling = stats.manualHandling;
    KAE.handlingSpeed = stats.handlingSpeedMultiplier;
    KAE.acceleration = (stats.standard_acceleration_as[0] + stats.standard_acceleration_as[1] + stats.standard_acceleration_as[2] + stats.standard_acceleration_as[3]) * 0.25f;
    KAE.baseSpeed = stats.baseSpeed;
    KAE.hardSpeedLimit = movement->hardSpeedLimit;
    KAE.statsFound = true;
}

void Safe() {
    for (u8 i = 0; i < 12; i++) {
        KMPAREAExpand[i].Reset();
    }
    ConditionalObjectReset();
}
RaceLoadHook Saver(Safe);

void KMP(Kart::Sub& sub, u8 playerId) {
    Kart::Status* status = sub.kartStatus;
    if (!status) return;
    Kart::Physics* physics = &sub.GetPhysics();
    if (!physics) return;
    Kart::Movement* movement = sub.kartMovement;
    if (!movement) return;
    Kart::Collision* collision = sub.kartCollision;
    if (!collision) return;
    KMP::Manager* kmp = KMP::Manager::sInstance;
    if (!kmp) return;
    Input::State* inputState = &sub.GetControllerHolder().inputStates[0];
    if (!inputState) return;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    Flags(*status, playerId);
    FindStats(*status, movement, playerId);

    KMPDetector(physics, playerId);
}

void KMPAREAs() {
    if (RKNet::Controller::sInstance->roomType == RKNet::ROOMTYPE_VS_WW || RKNet::Controller::sInstance->roomType == RKNet::ROOMTYPE_BT_WW) return;
    Kart::Manager* kartManager = Kart::Manager::sInstance;
    if (!kartManager) return;

    ConditionalObjectFrameUpdate();
    CondObjPrevState();

    for (u8 i = 0; i < kartManager->playerCount; i++) {
        Kart::Player* player = kartManager->GetKartPlayer(i);
        if (player && player->kartSub) {
            KMP(*player->kartSub, i);
        }
    }
}
RaceFrameHook KMPExpander(KMPAREAs);

} // Race
} // MKWG