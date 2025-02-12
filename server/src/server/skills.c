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

// we have 3 calls : from ph auto attack, manuelly triggered skills and monster behavior
// validate or search a target in direction and call do_skill_attack when allowed
void skill_attack(object_t *target, object_t *op, int dir)
{
    if (!dir)
    {
        dir = op->facing;
    }

    if (!target)
    {
        target = TargetInDirection(op, dir);
    }
    else
    {
        target = IsValidTarget(target, op);
    }

    if (!target || (target && get_friendship(op, target) < FRIENDSHIP_HELP))
    {
        do_skill_attack(target, op);
    }

    return;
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

// called only by skill_attack
void do_skill_attack(object_t *target, object_t *op)
{
    object_t *targets[3] = { NULL, target, NULL };

    if (op->type == PLAYER)
    {
        player_t *pl = CONTR(op);
        if (!pl->selected_weapon) // no selected weapon
        {
            if (pl->skill_weapon)
            {
                if (!change_skill(op, pl->skill_weapon->stats.sp))
                {
                    LOG(llevBug, "BUG: do_skill_attack() could'nt give new hth skill to %s\n", STRING_OBJ_NAME(op));
                    return;
                }
            }
            else
            {
                LOG(llevBug, "BUG: do_skill_attack(): no hth skill in player %s\n", STRING_OBJ_NAME(op));
                return;
            }
        }
        /* if we have 'ready weapon' but no 'melee weapons' skill readied
         * this will flip to that skill. This is only window dressing for
         * the players--no need to do this for monsters. */
        if (QUERY_FLAG(op, FLAG_READY_WEAPON)
             && (!op->chosen_skill || op->chosen_skill->stats.sp != pl->set_skill_weapon))
        {
            change_skill(op, pl->set_skill_weapon);
        }

        // Face the target.
        rv_t dir;
        int tmp_dir;

        if (!targets[1])
        {
            tmp_dir = op->facing;
        }
        else
        {
            if (targets[1] && RV_GET_OBJ_TO_OBJ(op, targets[1], &dir, RV_FLAG_DIAGONAL_D))
            {
                if (op->head)
                {
                    op->head->anim_enemy_dir = dir.direction;
                    op->head->facing = dir.direction;
                }
                else
                {
                    op->anim_enemy_dir = dir.direction;
                    op->facing = dir.direction;
                }
            }

            tmp_dir = dir.direction;
        }

        // Polearm weapons hit the targeted foe (or direction), plus 1 on either side of it
        // Fixed : Polearm no longer hit multitiles twice, when used diagonal

        if (op->chosen_skill->stats.sp >= SK_MELEE_CLEAVE &&
            op->chosen_skill->stats.sp <= SK_MELEE_SLASH &&
            pl->selected_weapon->subtype >= WEAP_POLE_IMPACT)
        {
            if (!targets[1])
            {
                // Manually used the skill in a direction, but no mob in that direction.
                targets[1] = TargetInDirection(op, tmp_dir);
            }

            tmp_dir--;
            while (tmp_dir < 1)
            {
                tmp_dir += 8;
            }

            targets[0] = TargetInDirection(op, tmp_dir);
            if (targets[0] == targets[1]) targets[0] = NULL; // don't hit a same mob again (multitile)

            tmp_dir += 2;
            while (tmp_dir > 8)
            {
                tmp_dir -= 8;
            }

            targets[2] = TargetInDirection(op, tmp_dir);
            if (targets[2] == targets[1]) targets[2] = NULL; // don't hit a same mob again (multitile)
        }
    }

    int delay = 0;
    int i;
    for (i = 0; i < 3; i++)
    {
        if (targets[i])
        {
            int val = attack_ob(targets[i], op, NULL); // returns positiv when hit and negativ when fumbled
            if (val < 0)
            {
              // only increase once the delay, if players fumbles more times with a polearm swing
              if (val < delay) delay = val; // take the worst delay
            }
        }
    }

    // adjust the skill delay (cooldown)
    if (op->type == PLAYER)
    {
        float ticks = ABS(op->weapon_speed);
        if (delay)
        {
            // delay is in negativ percent
            // -0.01f would be the full fumble time, this feels really hard on ph, I half the fumble to -0.005f
            ticks += -0.005f * delay * ticks;
        }
        set_action_time(op, ticks);
    }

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