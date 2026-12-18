#include <kamek.hpp>
#include <runtimeWrite.hpp>
#include <core/egg/Math/Math.hpp>
#include <core/egg/Math/Quat.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartSub.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <KAE/KMPAREAExpander.hpp>
#include <core/rvl/OS/OS.hpp>

// anti-gravity [BlueLeopard] 

namespace MKWG {
namespace Race {

kmRuntimeUse(0x808b5ae8); //wheelie steepness changer, used for anti-gravity [Gab]

void ApplyWheelSuspensionAntiGrav(Kart::Physics* physics, const Vec3& suspTop, const Vec3& Flinear, const Vec3& Frot, bool ignoreX) {
    if (physics == nullptr) return;

    const u8 playerId = FindPlayerByPhysics(*physics);
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.antiGrav) physics->normalAcceleration = Frot;
    else physics->normalAcceleration.y += Flinear.y;
    
    Vec3 fBody;
    physics->fullRot.RotateVectorConjugate(Frot, fBody);

    Vec3 r = SubVec(suspTop, physics->position);
    Vec3 rBody;
    physics->fullRot.RotateVectorConjugate(r, rBody);

    Vec3 torque = Cross(rBody, fBody);
    if (ignoreX) torque.x = 0.0f;
    torque.y = 0.0f;

    physics->normalRotVec = AddVec(physics->normalRotVec, torque);
}
kmBranch(0x805b6150, ApplyWheelSuspensionAntiGrav);

void AntiGravity(Kart::Movement& movement, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (!KAE.prevAntiGrav) {
        KAE.antiGravVec = Vec3(0.0f, -1.3f, 0.0f);

        const AREA* area = GetArea(KAE.antiGravity);
        if (!KAE.isRespawning && area != nullptr) {
            SetWheelieSteepness(KAE.antiGravity, playerId);
            KAE.camera = (area->camera == 1);
        } 
    }
    if (KAE.ground) {
        const float antiGravityStrength = 1.3f;
        KAE.antiGravVec = MultiplyVecByFloat(KAE.floorNormal, -antiGravityStrength);
    }
}

void AntiGravPhysics(Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    Vec3 up = KAE.floorNormal;
    up.Normalize();

    physics.gravity = 0.0f;

    if (KAE.hit) {
        const float speed0Length = VecLength(physics.speed0);
        if (speed0Length > 1.0f) {
            Vec3 worldUp = WorldUp();

            Quat rotation;
            rotation.MakeVectorRotation(worldUp, KAE.floorNormal);
            rotation.Normalise();

            Vec3 rotatedSpeed0, rotatedSpeed2, rotatedSpeed3;
            rotation.RotateVector(physics.speed0, rotatedSpeed0);
            rotation.RotateVector(physics.speed2, rotatedSpeed2);
            rotation.RotateVector(physics.speed3, rotatedSpeed3);

            physics.speed0 = rotatedSpeed0;
            physics.speed2 = rotatedSpeed2;
            physics.speed3 = rotatedSpeed3;
        }
    }

    if (KAE.ground && !KAE.hop && !KAE.hit) {
        float alongUp = Dot(physics.normalAcceleration, up);
        physics.normalAcceleration = MultiplyVecByFloat(up, alongUp); // fixes deceleration on weird angles
        physics.speed0 = Vec3(0,0,0); // Stops bouncing
    }
    else if (!KAE.ground) {
        physics.speed0 = AddVec(physics.speed0, KAE.antiGravVec);
        
        if (KAE.air20) physics.rotVec2.x = physics.rotVec2.y = physics.rotVec2.z = 0.0f; // Disables rotations in the air. 
        // TODO: make physics.stabilizationfactor be relative to KAE.floorNormal instead of worldUp in air. Then, remove previous line. 
    }
    MatchPitchAndRollToGround(physics, KAE.floorNormal);
    physics.stabilizationFactor = 0.0f; // Set physics.stabilizationFactor to 0 so Nintendo doesn't change the rotation
}

// fixes accelerating to worldDown [Melg]
void FixSlopes(Kart::Movement& movement, Vec3& dest) {
    movement.GetBodyMatCol2(dest);
    
    u8 playerId = movement.GetPlayerIdx();
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];
    
    if (KAE.antiGrav) {
        dest.y = 0;
        dest.Normalize();
    }
}
kmCall(0x8057b0a4, FixSlopes);

} // Race
} // MKWG