#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/ShipInit.hpp"

extern "C" {
#include "overlays/actors/ovl_Bg_Breakwall/z_bg_breakwall.h"
#include "overlays/actors/ovl_Bg_Ice_Shelter/z_bg_ice_shelter.h"

extern PlayState* gPlayState;
}

static ColliderQuadInit sIceArrowQuadInit = {
    {
        COLTYPE_NONE,
        AT_NONE,
        AC_ON | AC_TYPE_PLAYER | AC_TYPE_OTHER,
        OC1_NONE,
        OC2_TYPE_2,
        COLSHAPE_QUAD,
    },
    {
        ELEMTYPE_UNK0,
        { 0x00000048, 0x00, 0x00 },
        { 0x00001048, 0x00, 0x00 },
        TOUCH_NONE,
        BUMP_ON,
        OCELEM_NONE,
    },
    { { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } } },
};

static ColliderCylinderInit sIceArrowCylinderInit = {
    {
        COLTYPE_NONE,
        AT_NONE,
        AC_ON | AC_TYPE_OTHER | AC_TYPE_PLAYER,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_2,
        COLSHAPE_CYLINDER,
    },
    {
        ELEMTYPE_UNK0,
        { 0x00000000, 0x00, 0x00 },
        { 0xFFCFFFFF, 0x00, 0x00 },
        TOUCH_NONE,
        BUMP_ON,
        OCELEM_ON,
    },
    { 0, 0, 0, { 0, 0, 0 } },
};

static ColliderCylinderInit sCylinder2Init = {
    {
        COLTYPE_HARD,
        AT_NONE,
        AC_ON | AC_HARD | AC_TYPE_PLAYER,
        OC1_NONE,
        OC2_TYPE_2,
        COLSHAPE_CYLINDER,
    },
    {
        ELEMTYPE_UNK0,
        { 0x00000000, 0x00, 0x00 },
        { 0x4FC1FFF6, 0x00, 0x00 },
        TOUCH_NONE,
        BUMP_ON,
        OCELEM_NONE,
    },
    { 0, 0, 0, { 0, 0, 0 } },
};

static void UpdateBlueFireCollidersBgBreakwall(void* actorPtr) {
    BgBreakwall* thisx = (BgBreakwall*)actorPtr;

    Collider_SetQuad(gPlayState, &thisx->collider, &thisx->dyna.actor, &sIceArrowQuadInit);
}

static void UpdateBlueFireCollidersBgIceShelter(void* actorPtr) {
    BgIceShelter* thisx = (BgIceShelter*)actorPtr;

    static s16 cylinderRadii[] = { 47, 33, 44, 41, 100 };
    static s16 cylinderHeights[] = { 80, 54, 90, 60, 200 };

    Collider_SetCylinder(gPlayState, &thisx->cylinder1, &thisx->dyna.actor, &sIceArrowCylinderInit);
    Collider_UpdateCylinder(&thisx->dyna.actor, &thisx->cylinder1);

    s32 type = (thisx->dyna.actor.params >> 8) & 7;
    thisx->cylinder1.dim.radius = cylinderRadii[type];
    thisx->cylinder1.dim.height = cylinderHeights[type];

    if (type == RED_ICE_LARGE || type == RED_ICE_SMALL || type == RED_ICE_KING_ZORA) {
        Collider_SetCylinder(gPlayState, &thisx->cylinder2, &thisx->dyna.actor, &sCylinder2Init);
        Collider_UpdateCylinder(&thisx->dyna.actor, &thisx->cylinder2);
        thisx->cylinder2.dim.radius = cylinderRadii[type];
        thisx->cylinder2.dim.height = cylinderHeights[type];
    }

    if (type == RED_ICE_KING_ZORA) {
        thisx->cylinder1.dim.pos.z += 30;
        thisx->cylinder2.dim.pos.z += 30;
    }
}

static bool CheckAC(Actor* ac) {
    return ac != NULL && ac->id == ACTOR_EN_ARROW && ac->child != NULL && ac->child->id == ACTOR_ARROW_ICE;
}

void RegisterBlueFireArrowsHooks() {
    bool shouldRegister =
        CVarGetInteger(CVAR_ENHANCEMENT("BlueFireArrows"), 0) || (IS_RANDO && RAND_GET_OPTION(RSK_BLUE_FIRE_ARROWS));

    COND_ID_HOOK(OnActorInit, ACTOR_BG_BREAKWALL, shouldRegister, UpdateBlueFireCollidersBgBreakwall);
    COND_ID_HOOK(OnActorInit, ACTOR_BG_ICE_SHELTER, shouldRegister, UpdateBlueFireCollidersBgIceShelter);

    COND_VB_SHOULD(VB_BG_BREAKWALL_BREAK, shouldRegister, {
        BgBreakwall* thisx = va_arg(args, BgBreakwall*);

        if (CheckAC(thisx->collider.base.ac)) {
            *should = true;
        }
    });

    COND_VB_SHOULD(VB_BG_ICE_SHELTER_MELT, shouldRegister, {
        BgIceShelter* thisx = va_arg(args, BgIceShelter*);

        if (CheckAC(thisx->cylinder1.base.ac) || CheckAC(thisx->cylinder2.base.ac)) {
            *should = true;
        }
    });
}

static RegisterShipInitFunc initFunc(RegisterBlueFireArrowsHooks, { "IS_RANDO", CVAR_ENHANCEMENT("BlueFireArrows") });
