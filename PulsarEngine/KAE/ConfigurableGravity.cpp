#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartSub.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <KAE/KMPAREAExpander.hpp>

// Configurable Gravity [BlueLeopard]
namespace MKWG {
namespace Race {

void RespawnInTiltedGravity(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    const Raceinfo *raceInfo = Raceinfo::sInstance;
    const RaceinfoPlayer *player = raceInfo->players[playerId];
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (!KAE.oob && KAE.prevOob) {
        s16 gravityField;
        
        if (KAE.antiGrav) gravityField = KAE.antiGravity;
        else if (KAE.configGrav) gravityField = KAE.configurableGravity;

        if (!KAE.antiGrav && !KAE.configGrav) return;

        u16 checkpoint = player->checkpoint;
        KMP::Holder<CKPT>* ckpt = kmp->GetHolder<CKPT>(checkpoint);
        if (!ckpt) return;

        KMP::Holder<JGPT>* holder = kmp->GetHolder<JGPT>(ckpt->raw->respawn);
        if (!holder) return;

        KAE.isRespawning = true;

        Vec3 rot = MultiplyVecByFloat(holder->raw->rotation, 3.14159265358979323846f / 180.0f);
        physics.mainRot.SetRPY(rot.x, rot.y, rot.z);

        Vec3 up = GetUp(physics.mainRot);
        Vec3 right = GetRight(physics.mainRot);
        Vec3 forward = GetForward(physics.mainRot);

        Vec3 respawnOffset = MultiplyVecByFloat(up, 700.0f);
        physics.position = AddVec(holder->raw->position, respawnOffset);

        u8 respawnPositionZ = playerId % 4;
        u8 respawnPositionX = playerId / 4;
        
        physics.position = AddVec(physics.position, MultiplyVecByFloat(right, respawnPositionZ * 200.0f));
        physics.position = AddVec(physics.position, MultiplyVecByFloat(forward, respawnPositionX * -200.0f));

        KAE.configGravVec = SubVec(holder->raw->position, physics.position);
        KAE.configGravVec.Normalize();
        KAE.configGravVec = MultiplyVecByFloat(KAE.configGravVec, 1.3f);
    }
    if (!KAE.ground && KAE.isRespawning) {      
        physics.speed0 = KAE.configGravVec;
        physics.stabilizationFactor = 0.0f;
    }
    else KAE.isRespawning = false;
}

void ConfigurableGravity(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.configurableGravity > -1) {
        const AREA* area = GetArea(KAE.configurableGravity);
        
        KAE.configGravMode = area->enemyRouteId; // 0 = normal, 1 = direction from CNPT rotation
        KAE.configGravCnptIndex = area->routeId;
        KAE.upDown = (area->routeId == 1) ? 1.0f : -1.0f;

        KAE.configGravStrength = area->setting2 / 100.0f;
        KAE.camera = (area->camera == 1) ? true : false;
    }

    if (KAE.configGravMode == 0) {
        physics.gravity = KAE.upDown * KAE.configGravStrength;
        physics.stabilizationFactor = 0.0f; // Set physics.stabilizationFactor to 0 so Nintendo doesn't change the rotation

        return;
    }

    KMP::Holder<CNPT>* holder = kmp->GetHolder<CNPT>(KAE.configGravCnptIndex);
    if (!holder) return;

    Vec3 rot = MultiplyVecByFloat(holder->raw->angle, 3.1415926535897932384626433f / 180.0f);
    Quat q;
    q.SetRPY(rot.x, rot.y, rot.z);

    Vec3 dir = MultiplyVecByFloat(GetUp(q), -1.0f);   // angle (0,0,0) = normal gravity
    KAE.configGravVec = MultiplyVecByFloat(dir, KAE.configGravStrength);

    if (!KAE.ground) {
        physics.speed0 = AddVec(physics.speed0, KAE.configGravVec);
        if (KAE.air20) physics.rotVec2.x = physics.rotVec2.y = physics.rotVec2.z = 0.0f;
    } else physics.speed0 = Vec3(0,0,0); // Stops bouncing

    Vec3 normal = MultiplyVecByFloat(KAE.configGravVec, -1);
    normal.Normalize();

    MatchPitchAndRollToGround(physics, normal);

    physics.stabilizationFactor = 0.0f; // Set physics.stabilizationFactor to 0 so Nintendo doesn't change the rotation
    physics.gravity = 0.0f;
}

} // Race
} // MKWG