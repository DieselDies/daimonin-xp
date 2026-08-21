/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001 Michael Toennies

    A split from Crossfire, a Multiplayer game for X-windows.

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

    The author can be reached via e-mail to info@daimonin.org
*/

#include "global.h"

static object_t *IsValidTarget(object_t *what, object_t*who);
static object_t *TargetInDirection(object_t *op, int dir);

static object_t *TargetInDirection(object_t *op, int dir)
{
    map_t    *m = op->map;
    sint16    x = op->x + OVERLAY_X(dir),
              y = op->y + OVERLAY_Y(dir);
    msp_t    *msp = MSP_GET2(m, x, y);
    object_t *this,
             *next;

    if (!msp)
    {
        return NULL;
    }

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        object_t *head = (this->head) ? this->head : this;

        if (IsValidTarget(head, op))
        {
            return head;
        }
    }

    return NULL;
}

/* IsValidTarget() returns what if what is attackable by who or NULL. */
static object_t *IsValidTarget(object_t *what, object_t*who)
{
    /* PvP is not available unless both players are in PvP msps. */
    if ((what->type == PLAYER &&
         (who->type != PLAYER ||
          (MSP_KNOWN(what)->flags & MSP_KNOWN(who)->flags & MSP_FLAG_PVP))) ||
        what->type == MONSTER ||
        QUERY_FLAG(what, FLAG_CAN_ROLL) ||
        what->type == TYPE_DOOR)
    {
        return what;
    }

    return NULL;
}

/**
 * Executes a player weapon or hand-to-hand skill attack.
 *
 * Guaranteed to be called only for valid player entities.
 * Callers:
 * - Direct auto-attack loop (main.c)
 * - Manually triggered skill actions
 *
 * @param target Explicit target object (from auto-attack), or NULL for directional manual attacks.
 * @param player Player object initiating the attack.
 * @param dir    Explicit attack direction override, or 0 to use current player facing.
 *
 * @todo Refactor signature to pass player_t directly once caller interfaces are unified.
 */
void skill_attack(object_t *target, object_t *player, int dir)
{
    int attack_dir = dir ? dir : player->facing;
    int is_polearm = 0;

    /* ========================================================
     * 1. PLAYER PREPARATION & WEAPON / SKILL SWITCH
     * ======================================================== */
    player_t *pl = CONTR(player);

    if (pl->selected_weapon)
    {
        /* WEAPON ATTACK */
        // Sanity Check: Fixplayer should always set a valid skill ID for a weapon
        if (pl->set_skill_weapon == NO_SKILL_READY)
        {
            LOG(llevBug, "BUG: skill_attack(): %s has selected_weapon but set_skill_weapon is NO_SKILL_READY!\n",
                STRING_OBJ_NAME(player));
            return;
        }

        // Check for polearm
        if (pl->selected_weapon->subtype >= WEAP_POLE_IMPACT) // && pl->selected_weapon->subtype <= WEAP_POLE_CLEAVE) // need this if we implement more subtypes
        {
            is_polearm = 1;
        }

        // Only call change_skill if we aren't ALREADY using this skill (prevents redundant packets/logic)
        if (!player->chosen_skill || player->chosen_skill->stats.sp != pl->set_skill_weapon)
        {
            if (!change_skill(player, pl->set_skill_weapon))
            {
                LOG(llevBug, "BUG: skill_attack(): couldn't change weapon skill (%d) for %s\n",
                   pl->set_skill_weapon, STRING_OBJ_NAME(player));
                return;
            }
        }
    }
    else
    {
        /* UNARMED / HAND-TO-HAND ATTACK */
        if (!pl->skill_weapon)
        {
            LOG(llevBug, "BUG: skill_attack(): no hth skill in player %s\n", STRING_OBJ_NAME(player));
            return;
        }

        // Switch to Hand-to-Hand skill if not already active
        if (!player->chosen_skill || player->chosen_skill != pl->skill_weapon)
        {
            if (!change_skill(player, pl->skill_weapon->stats.sp))
            {
                LOG(llevBug, "BUG: skill_attack(): couldn't change hth skill for %s\n", STRING_OBJ_NAME(player));
                return;
            }
        }
    }

    /* Facing direction update with explicit target, */
    if (target)
    {
        rv_t dir;
        if (RV_GET_OBJ_TO_OBJ(player, target, &dir, RV_FLAG_DIAGONAL_D))
        {
            attack_dir = dir.direction;
            object_t *anim_target = player->head ? player->head : player;
            anim_target->anim_enemy_dir = attack_dir;
            anim_target->facing = attack_dir;
        }
    }

     /* ========================================================
     * 2. COMBAT LOGIC & TARGET EXECUTION
     * ======================================================== */
    int worst_fumble_delay = 0;

    if (target)
    {
        /* FAST PATH: AUTO-COMBAT / TARGET LOCKED */
        // If we have target, we are always coming from main.c autocombat logic.
        // Auto combat logic handles target validation, friend checks, and update_npc_knowledge.
        int val = attack_ob(target, player, NULL);
        if (val < 0) worst_fumble_delay = val;
    }
    else if (!is_polearm)
    {
        /* FAST PATH: MANUAL DIRECTION TRIGGER (Non-Polearm) */
        object_t *actual_target = TargetInDirection(player, attack_dir);

        if (actual_target && get_friendship(player, actual_target) < FRIENDSHIP_HELP)
        {
            update_npc_knowledge(actual_target, player, NULL, FRIENDSHIP_TRY_ATTACK, 0);

            int val = attack_ob(actual_target, player, NULL);
            if (val < 0) worst_fumble_delay = val;
        }
        else
        {
            CONTR(player)->anim_flags |= PLAYER_AFLAG_ENEMY; /* do one swing */
            play_sound_map(MSP_KNOWN(player), SOUND_MISS_PLAYER, SOUND_NORMAL);
        }
    }
    else
    {
        /* POLEARM SWING (Multi-Target Arc) */
        // We could change/extend this later to a swing skill and/or a rotate skill
        object_t *targets[3] = { NULL, NULL, NULL };

        int dir_center = attack_dir;
        int dir_left   = (attack_dir == 1) ? 8 : attack_dir - 1;
        int dir_right  = (attack_dir == 8) ? 1 : attack_dir + 1;

        /* 1. DETERMINING GOALS */
        targets[0] = TargetInDirection(player, dir_center);
        targets[1] = TargetInDirection(player, dir_left);
        targets[2] = TargetInDirection(player, dir_right);

        /* 2. Double-Hit and Friendly-Fire Protection */
        int i;
        for (i = 0; i < 3; i++)
        {
            if (targets[i] && get_friendship(player, targets[i]) >= FRIENDSHIP_HELP)
            {
                targets[i] = NULL;
            }
        }

        // Filter double hits (multi-tile heads)
        if (targets[1] && targets[1] == targets[0])
        {
            targets[1] = NULL;
        }

        if (targets[2] && (targets[2] == targets[0] || targets[2] == targets[1]))
        {
            targets[2] = NULL;
        }

        /* 3. ATTACK EXECUTION & STATE VALIDATION */
        int hit_count = 0;
        for (i = 0; i < 3; i++)
        {
            if (targets[i])
            {
                /*
                 * Mid-swing validation checks (for 2nd and 3rd targets):
                 *
                 * a) Abort swing if the polearm broke during a prior hit (condition 0)
                 *    and was un-applied, nulling pl->selected_weapon via fix_player().
                 * b) Skip target if it was destroyed or invalidated by secondary
                 *    effects (e.g. death triggers, life linking, teleportation) from an earlier hit.
                 */
                if (hit_count > 0)
                {
                    if (!pl->selected_weapon)
                        break; /* Abort multi-swing: Weapon broke or was unequipped */
                    if (!OBJECT_INPLAY(targets[i])) // b. pre calced target is no more valid
                        continue;/* Target is no longer active in the game world */
                }

                update_npc_knowledge(targets[i], player, NULL, FRIENDSHIP_TRY_ATTACK, 0);

                // TODO: Consider adding a parameter for split-damage handling across multi-target swings.
                int val = attack_ob(targets[i], player, NULL);
                if (val < 0 && val < worst_fumble_delay) worst_fumble_delay = val;

                hit_count++;
            }
        }

        if (hit_count == 0)
        {
            CONTR(player)->anim_flags |= PLAYER_AFLAG_ENEMY; /* do one swing */
            play_sound_map(MSP_KNOWN(player), SOUND_MISS_PLAYER, SOUND_NORMAL);
        }
    }

    /* ========================================================
     * 3. ACTION TIME / COOLDOWN CALCULATION
     * ======================================================== */
    float ticks = ABS(player->weapon_speed);
    if (worst_fumble_delay < 0)
    {
        // worst_fumble_delay is in negative percent
        // Halve the fumble penalty to -0.005f for better game feel
        ticks += -0.005f * worst_fumble_delay * ticks;
    }
    set_action_time(player, ticks);

    return;
}

// get the skill level
// for player it's the chosen skill if possible, in any other cases its the op level
int SK_level(object_t *op)
{
    object_t *head = op->head ? op->head : op;
    int level;

    if (head->type == PLAYER && head->chosen_skill && head->chosen_skill->level != 0)
    {
        level = head->chosen_skill->level;
    }
    else
    {
        level = head->level;
    }

    if (level <= 0)
    {
        LOG(llevBug, "BUG: SK_level(arch %s, name %s): level <= 0\n", op->arch->name, STRING_OBJ_NAME(op));
        level = 1;   /* safety */
    }

    return level;
}

// Find non container traps in range.
int find_traps(object_t *op, int level)
{
    uint8 i, found = 0;

    /* Search the squares in the 8 directions. */
    for (i = 0; i < 9; i++)
    {
        map_t *m = op->map;
        sint16 x = op->x + OVERLAY_X(i),
               y = op->y + OVERLAY_Y(i);
        msp_t *msp = MSP_GET2(m, x, y);
        object_t *next,
                 *this;

        /* Ensure the square isn't out of bounds. */
        if (msp == NULL)
        {
            continue;
        }

        // check the square
        FOREACH_OBJECT_IN_MSP(this, msp, next)
        {
            if (this == op ||
                this->type == PLAYER ||
                this->type == MONSTER)
            {
                continue;
            }

            // trap, is hidden and not hallowed ground
            if (this->type == RUNE && this->stats.Cha > 1 && this->subtype != SUBTYPE_TRAP_HALLOWED_GROUND)
            {
                if (trap_find(op, this, level))
                {
                    trap_show(this, this);
                    found++;
                }
            }
        }
    }

    if (op->type == PLAYER && CONTR(op))
    {
        if (found == 0)
        {
            ndi(NDI_UNIQUE, 0, op, "You find no new traps this time.");
        }
        else
        {
            ndi(NDI_UNIQUE, 0, op, "You find %d new traps!", found);
        }
    }

    return 0;
}

// Disarm previously discovered non container traps in range, but only one each skill use.
// We don't use direction, but I let this in here, perhaps we want change this skill to a direction used skill later?
int disarm_traps(object_t *op, int dir, int level)
{
    uint8 i;

    for (i = 0; i < 9; i++)
    {
        map_t *m = op->map;
        sint16 x = op->x + OVERLAY_X(i),
               y = op->y + OVERLAY_Y(i);
        msp_t *msp = MSP_GET2(m, x, y);
        object_t *this,
                 *next;

        if (!msp)
        {
            continue;
        }

        FOREACH_OBJECT_IN_MSP(this, msp, next)
        {
            if (this == op ||
                this->type == PLAYER ||
                this->type == MONSTER)
            {
                continue;
            }
            if (this->type == RUNE && this->stats.Cha <= 1)
            {
                trap_disarm(op, this, level);
                return 0;
            }
        }
    }
    if (op->type == PLAYER && CONTR(op))
    {
        ndi(NDI_UNIQUE, 0, op, "You have found no nearby traps to disarm yet!");
    }
    return 0;
}

void rage(object_t *op, int level)
{
    object_t *force = present_arch_in_ob(archetype_global._rage_effect, op);

    if (force != NULL)
    {
        remove_ob(force);
        return;
    }
    else
    {
        force = arch_to_object(archetype_global._rage_effect);
    }

    force->stats.hp *= level;
    force->weapon_speed -= 0.005f * level; // level 110 would be -0.55

    SET_FLAG(force, FLAG_APPLIED);
    insert_ob_in_ob(force, op);

    return;
}