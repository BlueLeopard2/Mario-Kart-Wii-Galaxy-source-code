#include <core/egg/Math/Math.hpp>
#include <runtimeWrite.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <KAE/KMPAREAExpander.hpp>

// Glider [BlueLeopard]

namespace MKWG {
namespace Race {

void EnterGlider(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    Kart::MovementBike& bike = static_cast<Kart::MovementBike&>(movement);
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KAE.inGlider = true;
    KAE.flightDir = GetForward(physics.mainRot);

    bike.field_0x2AC = 0;
}

void ExitGlider(Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    KAE.inGlider = false;
    KAE.flagLatched[4] = false;

    KAE.gliderYaw = 0.0f;
    KAE.gliderRoll = 0.0f;
    KAE.gliderPitch = 0.0f;
    KAE.liftMemory = 0.0f;
    
    physics.rotVec1 = Vec3(0, physics.rotVec1.y, 0);
    physics.rotVec0.y = 0;
}

void GliderState(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.gliding < 0 && (KAE.ground || KAE.oob)) KAE.flagLatched[4] = false;

    const bool shouldGlide = KAE.glider && KAE.air20 && !KAE.oob;

    if (shouldGlide && !KAE.inGlider) EnterGlider(movement, physics, playerId);
    else if (!shouldGlide && KAE.inGlider) ExitGlider(physics, playerId);
}

void GliderMovement(Kart::Movement& movement, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    float gliderSpeed = movement.engineSpeed;
    float targetSpeed = GetTargetSpeed(KAE);
    float speedChange = 5.0f/6.0f * KAE.acceleration;
    float gliderBonusSpeed = 0.0f;

    if (KAE.yInput > 0.1) {
        targetSpeed = KAE.hardSpeedLimit;
        speedChange = KAE.hardSpeedLimit / KAE.baseSpeed;
    }
    const float steerSlowdown = 0.9f;   // speed multiplier at full steering
    const float pitchSlowdown = 0.75f;  // speed multiplier at full up-pitch

    if (Abs(KAE.xInput) > 0.1f) {
        const float factor = 1.0f - (1.0f - steerSlowdown) * Abs(KAE.xInput);
        targetSpeed *= factor;
        speedChange *= factor;
    }
    if (KAE.yInput < -0.1f) {
        const float factor = 1.0f - (1.0f - pitchSlowdown) * Abs(KAE.yInput);
        targetSpeed *= factor;
        speedChange *= factor;
    }
     
    if (gliderSpeed <= targetSpeed) {
        if (KAE.accelerate) gliderSpeed += speedChange;

        if (gliderSpeed > targetSpeed) gliderSpeed = targetSpeed;
    }
    else {
        gliderBonusSpeed -= (Abs(KAE.xInput) * gliderSpeed * 0.002) / EGG::Math::Sqrt(KAE.handlingSpeed);
        if (KAE.yInput < -0.05f) gliderBonusSpeed -= (Pow(KAE.yInput, 2)) * gliderSpeed * 0.001; // up deceleration
    }
    if (Abs((gliderSpeed + gliderBonusSpeed) - targetSpeed) < 2.0f) gliderSpeed = targetSpeed;

    movement.engineSpeed = gliderSpeed + gliderBonusSpeed;
}

void UpdateYaw(Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    const float yawAccel = KAE.handling * 0.35f;
    const float maxYawVel = KAE.handling * 0.38f;
    const float targetYawVel = KAE.xInput * maxYawVel;

    if (KAE.gliderYaw < targetYawVel) KAE.gliderYaw = Min(KAE.gliderYaw + yawAccel, targetYawVel);
    else if (KAE.gliderYaw > targetYawVel) KAE.gliderYaw = Max(KAE.gliderYaw - yawAccel, targetYawVel);

    physics.rotVec0.y -= KAE.gliderYaw;
}

void UpdateRoll(Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    float targetRoll = KAE.xInput * 0.18f;
    float damping = 0.98f;

    KAE.gliderRoll += (targetRoll - KAE.gliderRoll) * 0.04f;
    KAE.gliderRoll *= damping;

    physics.rotVec1.z = KAE.gliderRoll;
}

void UpdateFlightDirection(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    Vec3 forward = GetForward(physics.mainRot);

    const float follow = 0.06f;

    KAE.flightDir = AddVec(KAE.flightDir, MultiplyVecByFloat(SubVec(forward, KAE.flightDir), follow));
    KAE.flightDir.Normalize();
    movement.dir.x = KAE.flightDir.x;
    movement.dir.z = KAE.flightDir.z;
    movement.lastDir.x = KAE.flightDir.x;
    movement.lastDir.z = KAE.flightDir.z;
    movement.vel1Dir.x = KAE.flightDir.x;
    movement.vel1Dir.z = KAE.flightDir.z;
    movement.dirDiff.x *= follow;
    movement.dirDiff.z *= follow;
}

void UpdateLift(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.gliding < -1) {
        const AREA* area = kmp->areaSection->GetHolder(KAE.gliding)->raw;
        
        KAE.upDown = (area->routeId == 1) ? 1.0f : -1.0f;
        KAE.gliderGravity = KAE.upDown * area->setting2 / 100.0f;
    }
    
    const float liftCoeff = 0.0003f;
    const float targetSpeed = GetTargetSpeed(KAE);

    float speedCoeff = (movement.engineSpeed / targetSpeed) * 60.0f;
    speedCoeff = Clamp(speedCoeff, 0.0f, 60.0f);

    float targetLift = (liftCoeff * Pow(speedCoeff, 2)) * -KAE.yInput;

    float response = 0.3f;
    if (targetLift * KAE.liftMemory > 0.0f) response = 0.5f;

    KAE.liftMemory += (targetLift - KAE.liftMemory) * response;

    physics.gravity = KAE.gliderGravity + KAE.liftMemory;
}

} // Race
} // MKWG