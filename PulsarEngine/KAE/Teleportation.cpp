#include <core/egg/Math/Math.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/KMP/CNPT.hpp>
#include <KAE/KMPAREAExpander.hpp>

// Teleportation [BlueLeopard]
// This one works really well in my opinion, if I could, I would make it possible to have an animation while teleporting / also making sure the camera angle teleports with the player, but looking at only physics it works really well.
namespace MKWG {
namespace Race {

void Teleportation(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.teleport > -1) {
        const AREA* area = kmp->areaSection->GetHolder(KAE.teleport)->raw;
        
        KAE.tpTimerFrames = area->setting1;
        KAE.teleportCnptIndex = area->routeId;
    }

    if (KAE.tpTimer < KAE.tpTimerFrames) {
        KAE.tpTimer += 1;
        return;
    }

    KMP::Holder<CNPT>* holder = kmp->GetHolder<CNPT>(KAE.teleportCnptIndex);

    if (!holder || !holder->raw) return;

    physics.position = holder->raw->destPos;

    Vec3 rot = MultiplyVecByFloat(holder->raw->angle, 3.14159265358979323846f / 180.0f);
    physics.mainRot.SetRPY(rot.x, rot.y, rot.z);

    KAE.teleported = true;
}

void RotateSpeedAfterTP(Kart::Movement& movement, Kart::Physics& physics, u8 playerId) {
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];
    
    SnapSpeedToRotation(movement, physics);

    KAE.tpTimer = 0;
    KAE.teleported = false;
    KAE.flagLatched[8] = false;
}

} // Race
} // MKWG
