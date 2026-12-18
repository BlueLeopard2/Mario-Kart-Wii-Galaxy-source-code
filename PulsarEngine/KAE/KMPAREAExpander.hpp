#ifndef KMPAREAEXPANDER_HPP
#define KMPAREAEXPANDER_HPP

#include <kamek.hpp>
#include <core/rvl/mtx/mtx.hpp>
#include <MarioKartWii/Math/Vector.hpp>
#include <KAE/KAEMath.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Effect/EffectMgr.hpp>

// This is just a storage room so that everything is connected basically.

namespace Kart {
class Status;
class Physics;
class Movement;
class Sub;
class Collision;
} // Kart                              

namespace Input {
class State;
} // Input

namespace MKWG {
namespace Race {

// Per-player state KAE
struct KMPAREAExpander {
    // Shared Gravity values
    float upDown;
    bool camera;
    bool wheelieModified;

    // Conditional objects (AREA 0x0C)
    s16 conditionalObject;
    bool condObj;
    bool prevCondObj;

    // Configurable gravity (AREA 0x0D)
    s16 configurableGravity;
    bool configGrav;
    u8 configGravMode;
    u8 configGravCnptIndex;
    float configGravStrength;
    Vec3 configGravVec;

    // Anti-gravity (AREA 0x0E)
    s16 antiGravity;
    bool antiGrav;
    bool prevAntiGrav;
    Vec3 antiGravVec;

    // Point gravity (AREA 0x0F)
    s16 pointGravity;
    bool pointGrav;
    u8 pointGravCnptIndex;
    float pointGravFalloff;
    float pointGravStrength;
    Vec3 pointGravVec;

    // Glider (AREA 0x10)
    s16 gliding;
    bool glider;
    bool inGlider;    
    bool prevGlider;
    bool glideWasGrounded;
    float glideBaseSpeed;
    float gliderGravity;
    float liftMemory;
    float gliderYaw;
    float gliderRoll;
    bool glidePending;
    Vec3 flightDir;

    // Wind (AREA 0x11)
    s16 wind;
    bool windy;
    float windPower;
    Vec3 windDir;

    // Air boost (AREA 0x12)
    s16 airRing;
    bool airSpeedUp;
    bool prevAirSpeedUp;
    float airBoosterDuration;

    // Rail ride (AREA 0x13)
    s16 rail;
    bool onRail;
    bool isRailRiding;
    bool prevOnRail;
    bool lastPointReached;
    u8 routeId;
    u16 nextPoint;
    u16 firstPoint;
    float railSpeed;
    bool jumped;
    float jumpSpeed;
    Vec3 upVel;
    Vec3 sideVel;

    // Teleportation (AREA 0x14)
    s16 teleport;
    bool portal;
    bool teleported;
    u16 tpTimerFrames;
    u16 tpTimer;
    u8 teleportCnptIndex;

    // AREA detection (UpdateAREAFlag, every AREA mechanic)
    bool flagPermStay[9];
    bool flagKCLStay[9];
    bool flagLatched[9];
    s16 latchedArea[9];
    u16 areaPadding;

    // Flags
    bool accelerate;
    bool brake;
    bool drift;
    bool hop;
    bool wheelie;
    bool mtBoost;

    bool justTricked;
    bool inATrick;
    bool isRespawning;

    bool ground;
    bool boost;
    bool wall;
    bool oob;
    bool air20;
    bool respawn;
    bool hit;
    bool cannon;
    bool remote;

    bool mushroom;
    bool star;
    bool mega;
    bool tc;
    bool bullet;
    bool feather;
    bool stopped;
    bool shocked;

    float xInput;
    float yInput;
    float zInput;

    u32 kclFlag;
    u32 lastKclFlag;
    Vec3 floorNormal;
    Vec3 floorNormal0;

    // Previous-frame copies (filled in PrevPhysicsState)
    bool prevGround;
    bool prevHop;
    bool prevMega;
    bool prevMushroom;
    bool prevShocked;
    bool prevStar;
    bool prevOob;

    // Stats
    float handling;
    float handlingSpeed;
    float acceleration;
    float baseSpeed;
    float hardSpeedLimit;
    bool statsFound;

    KMPAREAExpander();
    void Reset();
};

extern KMPAREAExpander KMPAREAExpand[12];
extern float speedFactor;

// In FrameRaceHook
// General functions
void KMPDetector(Kart::Physics* physics, u8 playerId);
void Safe();
void KMP(Kart::Sub& sub, u8 playerId);
void KMPAREAs();
// Conditional objects 
void ConditionalObjectFrameUpdate();
void ConditionalObjectReset();
bool ConditionalObjAction(u8 playerId);
void CondObjPrevState();

// In EarlyPhysicsUpdate
// configurable gravity
void RespawnInTiltedGravity(Kart::Physics& physics, u8 playerId);
void ConfigurableGravity(Kart::Physics& physics, u8 playerId);
// rail ride
void RailRideReset(Kart::Movement& movement, u8 playerId);
void DetermineNextPoint(Kart::Physics& physics, Kart::Movement& movement, u8 playerId);
void RailRideStart(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void RailRidePhysics(Kart::Physics& physics, Kart::Movement& movement, u8 playerId);
void RailRideCorrection(Kart::Physics& physics, u8 playerId);
void RailRideRotation(Kart::Physics& physics, u8 playerId);
void RailRideJumpStart(Input::State* inputState, Kart::Physics& physics, Kart::Movement& movement, Kart::Status& status, u8 playerId);
void RailRideJumpPhysics(Kart::Movement& movement, Kart::Physics& physics, Kart::Status& status, u8 playerId);
void RailRideStop(Kart::Movement& movement, u8 playerId);
// anti gravity
void AntiGravity(Kart::Movement& movement, u8 playerId);
void AntiGravPhysics(Kart::Physics& physics, u8 playerId);
// point gravity
void PointGravity(Kart::Physics& physics, u8 playerId);
// teleportation
void Teleportation(Kart::Physics& physics, u8 playerId);
void RotateSpeedAfterTP(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
// airboost
void AirBoost(Kart::Movement& movement, u8 playerId);
// wind
void Wind(Kart::Physics& physics, u8 playerId);
// glider
void GliderState(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void GliderMovement(Kart::Movement& movement, u8 playerId);
void GliderGravity(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void GliderRotation(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void UpdateYaw(Kart::Physics& physics, u8 playerId);
void UpdateRoll(Kart::Physics& physics, u8 playerId);
void UpdateFlightDirection(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void UpdateLift(Kart::Movement& movement, Kart::Physics& physics, u8 playerId);
void ExitGlider(Kart::Physics& physics, u8 playerId);

// Other
bool IsExpanderTrack();
const AREA* GetArea(s16 idx);

float GetTargetSpeed(KMPAREAExpander& KAE);
float GetTargetAcceleration(KMPAREAExpander& KAE);

u8 FindPlayerByPhysics(Kart::Physics& physics);
void SetWheelieSteepness(bool mechanic, u8 playerId);

} // Race
} // MKWG

#endif