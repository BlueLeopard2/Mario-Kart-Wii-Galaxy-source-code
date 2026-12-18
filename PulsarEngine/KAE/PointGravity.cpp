#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartSub.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <KAE/KMPAREAExpander.hpp>

// Point Gravity [BlueLeopard]
namespace MKWG {
namespace Race {

void PointGravity(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.pointGravity > -1) {
        const AREA* area = GetArea(KAE.pointGravity);
        
        KAE.pointGravFalloff = area->setting1;
        KAE.pointGravCnptIndex = area->routeId;
        KAE.upDown = ((area->enemyRouteId & 0x1) == 1) ? 1.0f : -1.0f;

        KAE.pointGravStrength = area->setting2 / 100.0f;
        KAE.camera = (area->camera == 1) ? true : false;
    }

    KMP::Holder<CNPT>* holder = kmp->GetHolder<CNPT>(KAE.pointGravCnptIndex);
    if (!holder) return;

    static const float FALLOFF_MIN_FACTOR = 0.2f;

    Vec3 toTarget = SubVec(holder->raw->destPos, physics.position);
    float dist = VecLength(toTarget);

    if (dist > 1.0f) {
        Vec3 dir = MultiplyVecByFloat(toTarget, 1.0f / dist);

        if (KAE.pointGravFalloff > 1) {
            float t = Clamp(dist / (float)KAE.pointGravFalloff, 0.0f, 1.0f);
            KAE.pointGravStrength *= 1.0f - t * (1.0f - FALLOFF_MIN_FACTOR);
        }
        KAE.pointGravVec = MultiplyVecByFloat(dir, KAE.pointGravStrength * KAE.upDown);
    }

    if (!KAE.ground) {
        physics.speed0 = AddVec(physics.speed0, KAE.pointGravVec);
        if (KAE.air20) physics.rotVec2.x = physics.rotVec2.y = physics.rotVec2.z = 0.0f;
    } else physics.speed0 = Vec3(0,0,0); // Stops bouncing

    Vec3 normal = MultiplyVecByFloat(KAE.pointGravVec, -1);
    normal.Normalize();

    MatchPitchAndRollToGround(physics, normal);

    physics.stabilizationFactor = 0.0f; // Set physics.stabilizationFactor to 0 so Nintendo doesn't change the rotation
    physics.gravity = 0.0f;
}

} // Race
} // MKWG