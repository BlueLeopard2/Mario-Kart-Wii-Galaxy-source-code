#include <kamek.hpp>
#include <runtimeWrite.hpp>
#include <core/egg/Math/Math.hpp>
#include <core/egg/Math/Vector.hpp>
#include <core/egg/Math/Quat.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Input/InputState.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <KAE/KMPAREAExpander.hpp>
#include <core/rvl/OS/OS.hpp>

// Rail Riding [BlueLeopard]

namespace MKWG {
namespace Race {

void RailRideReset(Kart::Movement& movement, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.isRailRiding || KAE.lastPointReached) movement.engineSpeed = KAE.baseSpeed;

    KAE.isRailRiding = false;
    KAE.lastPointReached = false;
    KAE.flagLatched[7] = false;
}

void RailRideEject(Kart::Movement& movement, u8 playerId) {   
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    movement.engineSpeed = KAE.baseSpeed;
    KAE.nextPoint = 0;
    KAE.flagLatched[7] = false;
}

void DetermineNextPoint(Kart::Physics& physics, Kart::Movement& movement, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (!KAE.isRailRiding || KAE.nextPoint == 0) return;

    KMP::Holder<POTI>* holder = kmp->potiSection->GetHolder(KAE.routeId);
    if (!holder) return;

    // start of nextPoint is already detemined in RailRideStart
    Vec3 A = holder->raw->points[KAE.nextPoint - 1].position;
    Vec3 B = holder->raw->points[KAE.nextPoint].position;

    Vec3 dir = SubVec(B, physics.position);

    Vec3 segDir = SubVec(B, A);
    segDir.Normalize();

    if ((Dot(SubVec(physics.position, B), segDir) > 0.0f) || VecLength(dir) < 75.0f) {
        KAE.nextPoint += 1;
    }
    if (KAE.nextPoint == (holder->raw->pointCount) || (holder->raw->points[KAE.nextPoint -1].settings[1] > 0 && KAE.firstPoint != KAE.nextPoint)) {
        RailRideEject(movement, playerId);
        KAE.lastPointReached = true;
        KAE.isRailRiding = false;
    }
}

void RailRideStart(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    for (u16 i = 0; i < kmp->areaSection->pointCount; i++) {
        if (kmp->FindAREA(physics.position, i, (u8)0x13) != i) continue;

        KAE.routeId = kmp->areaSection->GetHolder(i)->raw->routeId;

        KMP::Holder<POTI>* holder = kmp->potiSection->GetHolder(KAE.routeId);
        if (!holder) continue;

        bool pointFound = false;
        float smallestDistance = 250.0f;

        Vec3 bestPoint = Vec3(0,0,0);
        Vec3 bestDirection = Vec3(0,0,0);

        for (u8 j = 0; j < holder->raw->pointCount - 1; j++) {
            Vec3 A = holder->raw->points[j].position;
            Vec3 B = holder->raw->points[j + 1].position;

            Vec3 direction = SubVec(B, A);
            Vec3 closestPoint = FindClosestPoint(A, B, physics.position);
            Vec3 distance = SubVec(Vec3(physics.position.x, physics.position.y, physics.position.z), Vec3(closestPoint.x, closestPoint.y, closestPoint.z));
            
            float length = VecLength(distance);

            if (length < smallestDistance) {
                smallestDistance = length;
                bestPoint = closestPoint;
                bestDirection = direction;
                KAE.firstPoint = j + 1;
                pointFound = true;
                continue;
            }
        }
        if (pointFound) {
            Vec3 up = KAE.floorNormal;
            if (!KAE.ground) up = Vec3(0.0f, 1.0f, 0.0f);

            Vec3 offset = SubVec(physics.position, bestPoint);
            float height = Dot(offset, up);
            physics.position = AddVec(bestPoint, MultiplyVecByFloat(up, height));

            Vec3 railDir = bestDirection;
            railDir.Normalize();

            Vec3 forward = GetForward(physics.mainRot);
            Vec3 flatForward = Vec3(forward.x, 0.0f, forward.z);
            flatForward.Normalize();

            Vec3 flatRail = Vec3(railDir.x, 0.0f, railDir.z);
            float flatLen = VecLength(flatRail);

            float slope = railDir.y;
            if (Dot(flatForward, flatRail) < 0.0f) slope = -slope;

            Vec3 targetForward = AddVec(MultiplyVecByFloat(flatForward, flatLen), Vec3(0.0f, slope, 0.0f));
            targetForward.Normalize();

            Quat correction;
            correction.MakeVectorRotation(forward, targetForward);
            correction.Normalise();

            physics.mainRot = MultiplyQuat(correction, physics.mainRot);
            physics.mainRot.Normalise();

            physics.speed0 = Vec3(0,0,0);

            KAE.isRailRiding = true;
            KAE.nextPoint = KAE.firstPoint;
            KAE.railSpeed = movement.engineSpeed;

            break;
        }
    }
}

void RailRideStop(Kart::Movement& movement, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];
    
    if (KAE.oob) {
        KAE.nextPoint = 0;
        KAE.isRailRiding = false;
        KAE.jumped = false;
        KAE.lastPointReached = false;
    }
}

void RailRidePhysics(Kart::Physics& physics, Kart::Movement& movement, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.bullet || KAE.hit) return;

    KMP::Holder<POTI>* holder = kmp->potiSection->GetHolder(KAE.routeId);
    if (!holder) return;

    movement.engineSpeed = movement.acceleration = 0.0f;

    Vec3 desiredDir = SubVec(holder->raw->points[KAE.nextPoint].position, physics.position);
    desiredDir.Normalize();

    Vec3 floorNormal = KAE.floorNormal;
    if (!KAE.ground) floorNormal = Vec3(0,0,0);

    Vec3 forward = desiredDir - MultiplyVecByFloat(floorNormal, Dot(desiredDir, floorNormal));
    forward.Normalize();

    Vec3 kartForward = GetForward(physics.mainRot);
    kartForward.Normalize();

    float strengthOfAlignment = 0.9f;
    float alignment = Clamp(Dot(kartForward, forward), 0.3f, strengthOfAlignment);
    float targetSpeed = GetTargetSpeed(KAE);
    float maxAcceleration = GetTargetAcceleration(KAE);

    KAE.railSpeed += Clamp(targetSpeed - KAE.railSpeed, -maxAcceleration, maxAcceleration);
    float speed = KAE.railSpeed * alignment;

    float speedMultiplier = holder->raw->points[KAE.nextPoint - 1].settings[0] / 100.0f;
    if (speedMultiplier == 0.0f) speedMultiplier = 1.0f;
    
    if (KAE.ground) physics.speed0 = Vec3(0,0,0);
    physics.speed2 = physics.speed3 = Vec3(0,0,0);
    
    physics.engineSpeed = MultiplyVecByFloat(forward, speed * speedMultiplier);
}

void RailRideCorrection(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (!KAE.isRailRiding || KAE.nextPoint == 0 || KAE.bullet || KAE.hit) return;

    KMP::Holder<POTI>* holder = kmp->potiSection->GetHolder(KAE.routeId);
    if (!holder) return;

    Vec3 A = holder->raw->points[KAE.nextPoint - 1].position;
    Vec3 B = holder->raw->points[KAE.nextPoint].position;

    Vec3 dir = Vec3(B.x - A.x, 0.0f, B.z - A.z);
    if (VecLength(dir) < 1.0f) return;
    dir.Normalize();

    Vec3 offset = Vec3(physics.position.x - A.x, 0.0f, physics.position.z - A.z);
    Vec3 lateral = SubVec(offset, MultiplyVecByFloat(dir, Dot(offset, dir)));

    physics.position.x -= lateral.x;
    physics.position.z -= lateral.z;
}

void RailRideRotation(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KMP::Holder<POTI>* holder = kmp->potiSection->GetHolder(KAE.routeId);
    if (!holder) return;

    Vec3 A = holder->raw->points[KAE.nextPoint - 1].position;
    Vec3 B = holder->raw->points[KAE.nextPoint].position;

    Vec3 desiredDir = SubVec(B, A);
    desiredDir.Normalize();

    Vec3 floorNormal = KAE.floorNormal;
    if (!KAE.ground) floorNormal = Vec3(0,0,0);

    Vec3 dir = desiredDir - MultiplyVecByFloat(floorNormal, Dot(desiredDir, floorNormal));
    dir.Normalize();

    Vec3 forward = GetForward(physics.mainRot);
    forward.Normalize();

    Quat correction;
    correction.MakeVectorRotation(forward, dir);
    correction.Normalise();

    Quat targetRot = MultiplyQuat(correction, physics.mainRot);
    targetRot.Normalise();

    physics.mainRot.SlerpTo(
        targetRot,
        physics.mainRot,
        physics.stabilizationFactor
    );
}

void RailRideJumpStart(Input::State* inputState, Kart::Physics& physics, Kart::Movement& movement, Kart::Status& status, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];
    
    if (inputState->motionControlFlick != 0) {
        RailRideEject(movement, playerId);

        KAE.isRailRiding = false;
        KAE.lastPointReached = false;
        KAE.jumped = true;

        float railRideJumpDir = KAE.xInput;
        status.airtime = 5;
        status.trickableTimer = 0x4;
        
        KAE.jumpSpeed = GetTargetSpeed(KAE);

        Vec3 up = GetUp(physics.mainRot);
        Vec3 right = GetRight(physics.mainRot);

        float rightForce = 4.0f;
        KAE.sideVel = MultiplyVecByFloat(right, -railRideJumpDir * rightForce);
        float upForce = 5.0f;
        KAE.upVel = MultiplyVecByFloat(up, upForce);
    }
}

void RailRideJumpPhysics(Kart::Movement& movement, Kart::Physics& physics, Kart::Status& status, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KAE.upVel = MultiplyVecByFloat(KAE.upVel, 0.8f);
    KAE.sideVel = MultiplyVecByFloat(KAE.sideVel, 0.9f);

    Vec3 addedVel = AddVec(KAE.upVel, KAE.sideVel);

    physics.speed0 = AddVec(physics.speed0, addedVel);
    movement.engineSpeed = KAE.jumpSpeed;

    if (VecLength(KAE.upVel) < 0.8f && KAE.ground) KAE.jumped = false;
}

} // Race
} // MKWG