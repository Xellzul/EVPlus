/* shipactions.h -- small ShipObj steps that the player and the AI code share word for word */
#pragma once

#include "gameconst.h"
#include "resources.h"
#include "shipobj.h"
#include "player.h"

/* ionization wears off; while it lasts, the ship is slowed toward its reduced top speed */
inline void ShipObj::DecayIonization()
{
    float limit;

    if (ionization > 0.0f) {
        ionization -= DeionizationRate() * gSpeedMult;
        limit = IonizationFactor();
        if (limit > 0.7)
            limit = 0.7f;
        limit = MaxSpeed() * (1.0f - limit);
        if (vel.x > limit)
            vel.x -= gSpeedMult * 0.025;
        if (vel.x < -limit)
            vel.x += gSpeedMult * 0.025;
        if (vel.y > limit)
            vel.y -= gSpeedMult * 0.025;
        if (vel.y < -limit)
            vel.y += gSpeedMult * 0.025;
    } else {
        ionization = 0;
    }
}

/* after weapon w fired: if it is exclusive, every other weapon's reload timer is raised to at least w's + 2 frames */
inline void ShipObj::LockOutOtherWeapons(short w)
{
    short i;

    if ((weaponStats[w].flags3 & kWeapExclusive) == 0)
        return;
    for (i = 0; i < kMaxWeapTypes; i++) {
        if (i != w && weap[i].reloadTimer < weap[w].reloadTimer + 2.0f)
            weap[i].reloadTimer = weap[w].reloadTimer + 2.0f;
    }
}

/* a disabled ship repairing itself: armor back to just above its disable level */
inline void ShipObj::SelfRepairArmor()
{
    if (shipClass[type].flags & kShipArmorDisableTenth)
        armor = ArmorCapacity() * 0.1 + 1.0;
    else
        armor = ArmorCapacity() * 0.3333 + 1.0;
}
