#include <core/egg/Math/Math.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <KAE/KAEMath.hpp>
#include <KAE/KMPAREAExpander.hpp>


// Wind [BlueLeopard]
// Make it work with POTI
namespace MKWG {
namespace Race {

void Wind(Kart::Physics& physics, u8 playerId) {
    KMP::Manager* kmp = KMP::Manager::sInstance;
    KMPAREAExpander& KAE = KMPAREAExpand[playerId];

    if (KAE.wind < -1) {
        const AREA* area = kmp->areaSection->GetHolder(KAE.wind)->raw;
        
        KAE.windPower = area->setting2 / 100.0f;
        KAE.windDir = area->rotation;
        KAE.windDir.Normalize();
    }
        
    physics.engineSpeed = AddVec(physics.engineSpeed, MultiplyVecByFloat(KAE.windDir, KAE.windPower));
}

} // Race
} // MKWG