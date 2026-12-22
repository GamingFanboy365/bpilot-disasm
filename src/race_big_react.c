#include "racer.h"

/* A computer racer has run into something */
void react_comp_player(struct Object *obj, struct Object *other)
{
    switch (other->class) {
    case CLASS_PLAYER:
        if (obj->forwardSpeed < 0) {
            if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_INVINCIBLE)) && !bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                comp_hit(obj, RACER_INFO(other)->index, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            }
        } else if (bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
            if (comp_hit(obj, RACER_INFO(other)->index, 0)) {
                voice_hit_victim(other, obj);
                voice_hit_attacker(other, obj);
            }
        }
        break;
    case CLASS_COMPUTER:
        if (obj->forwardSpeed < 0) {
            if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_INVINCIBLE)) && !bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            } else {
                comp_hit(obj, RACER_INFO(other)->index, 0);
                OBJ_TOUCHED(obj) = other;
                RACER_INFO(obj)->flags &= ~RACER_ON_ROUTE;
            }
        } else if (bit_get(RACER_INFO(other)->flags, BIT_OF(RACER_INVINCIBLE))) {
            comp_hit(obj, RACER_INFO(other)->index, 0);
        } else if (bit_get(RACER_INFO(obj)->flags, BIT_OF(RACER_AIMED_AT))) {
            gamesfx_play_at(obj->x, obj->y, obj->z, 0xCE, 0x7F, 0x10000, 2, 10, 0);
        }
        break;
    case 15:
        weaponAllocate(obj);
        break;
    case 20:
        OBJ_TOUCHED(obj) = other;
        comp_start_boost(obj, ((s32 *)other->data)[0], ((s32 *)other->data)[1], 1);
        break;
    case 21:
        if (comp_hit(obj, ((struct WeaponInfo *)other->data)->owner, 0)) {
            other = gRacerObjects[((struct WeaponInfo *)other->data)->owner];
            voice_hit_victim(other, obj);
            voice_hit_attacker(other, obj);
        }
        break;
    case 43:
        comp_on_hit(obj);
        break;
#ifndef VERSION_PROTO
    case 4:
        OBJ_TOUCHED(obj) = other;
        break;
    default:
        OBJ_TOUCHED(obj) = other;
        break;
#endif
    }
}
