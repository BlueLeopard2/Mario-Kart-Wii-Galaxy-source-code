#include <core/egg/Math/Math.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/KMP/CNPT.hpp>
#include <KAE/KMPAREAExpander.hpp>

// Teleportation [BlueLeopard]
namespace MKWG {
namespace Race {

void Teleportation(Kart::Movement& movement, Kart::Physics& physics, Kart::Status& status, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.teleport > -1) {
        const AREA* area = GetArea(KAE.teleport);

        KAE.tpTimerFrames = area->setting1;
        KAE.teleportCnptIndex = area->routeId;
    }

    if (KAE.tpTimer < KAE.tpTimerFrames) {
        KAE.tpTimer += 1;
        return;
    }

    KMP::Holder<CNPT>* holder = kmp->GetHolder<CNPT>(KAE.teleportCnptIndex);
    if (!holder || !holder->raw) return;

    u16 wheelCount = KAE.wheelie ? 1 : status.link->GetWheelCount1();
    float wheelOffset = 0.0f;

    Vec3 oldUp = GetUp(physics.mainRot);

    for (u16 i = 0; i < wheelCount; i++) {
        Kart::WheelPhysics& wheelPhysics = status.link->GetWheelPhysics(i);

        Vec3 relativePosition = SubVec(wheelPhysics.position, physics.position);
        wheelOffset -= Dot(relativePosition, oldUp);
        wheelOffset += 2 * wheelPhysics.bspWheel->radius;
    }

    if (wheelCount > 0) wheelOffset /= wheelCount;
    
    physics.position = holder->raw->destPos;

    Vec3 rot = MultiplyVecByFloat(holder->raw->angle, 3.1415926535897932384626433f / 180.0f);
    physics.mainRot.SetRPY(rot.x, rot.y, rot.z);

    Vec3 newUp = GetUp(physics.mainRot);
    physics.position = AddVec(physics.position, MultiplyVecByFloat(newUp, wheelOffset));
    physics.speed0 = Vec3(0,0,0);

    MatchPitchAndRollToGround(physics, rot);
    SnapSpeedToRotation(movement, physics);

    KAE.tpTimer = 0;
    KAE.flagLatched[8] = false;
}

} // Race
} // MKWG