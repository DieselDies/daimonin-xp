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
/* TODO: The generic name for (wizard) spells and (divine) prayers is
 * castables, so the filenames/prefixes will be changed accordingly.
 *
 * -- Smacky 20140815 */

#include <global.h>

/* Should really just replace all calls to cast_mana_storm to call
 * cast_magic_storm directly. */
void cast_mana_storm(object_t *op, int lvl)
{
    object_t *tmp = get_archetype("loose_magic");

    cast_magic_storm(op, tmp, lvl);
}


void cast_magic_storm(object_t *op, object_t *tmp, int lvl)
{
    if (!tmp)
        return; /* error */
    tmp->level = SK_level(op);
    tmp->x = op->x;tmp->y = op->y;
    tmp->stats.hp += lvl / 5;  /* increase the area of destruction */
    tmp->stats.dam = lvl; /* nasty recoils! */
    tmp->stats.maxhp = tmp->count; /*??*/
    insert_ob_in_map(tmp, op->map, op, 0);
}

int probe(object_t *op)
{
    msp_t *msp = MSP_KNOWN(op);
    object_t   *this,
             *next;

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        object_t *head = (this->head) ? this->head : this,
               *owner;

        if ((head->type == PLAYER ||
             head->type == MONSTER) &&
            (owner = get_owner(op)) &&
            owner->type == PLAYER)
        {
#ifdef DEBUG_PROBE_IS_CHARM
            /* Temporarily made probe into charm to test pet code */
            if (add_pet(owner, head, 0) == 0)
            {
                ndi(NDI_UNIQUE, 0, owner, "Your probe charms %s.",
                    QUERY_SHORT_NAME(head, owner));
            }

#else
            ndi(NDI_UNIQUE, 0, owner, "Your probe analyses %s.",
                QUERY_SHORT_NAME(head, owner));
            examine(owner, head, 1);
#endif
            return 1;
        }
    }

    return 0;
}

int cast_invisible(object_t *op, object_t *caster, int spell_type)
{
    /* object_t *tmp; */

    /*
    if(op->invisible>1000) {
      ndi(NDI_UNIQUE, 0,op,"You are already as invisible as you can get.");
      return 0;
    }
    */
    switch (spell_type)
    {
        case SP_INVIS:
          CLEAR_FLAG(op, FLAG_UNDEAD);
          break;
        case SP_INVIS_UNDEAD:
          SET_FLAG(op, FLAG_UNDEAD);
          break;
        case SP_IMPROVED_INVIS:
          break;
    }
    ndi(NDI_UNIQUE, 0, op, "You can't see your hands!");
    OBJECT_UPDATE_UPD(op, UPD_FACE);
    return 1;
}

int perceive_self(object_t *op)
{
    char*cp = describe_object(op);
    archetype_t              *at  = find_archetype("depletion");
    object_t                 *tmp;
    int                     i;

    tmp = find_god(determine_god(op));
    if (tmp)
        ndi(NDI_UNIQUE, 0, op, "You worship %s", tmp->name);
    else
        ndi(NDI_UNIQUE, 0, op, "You worship no god");

    tmp = present_arch_in_ob(at, op);

    if (*cp == '\0' && tmp == NULL)
        ndi(NDI_UNIQUE, 0, op, "You feel very mundane");
    else
    {
        ndi(NDI_UNIQUE, 0, op, "You have:\n%s", cp);
        if (tmp != NULL)
        {
            for (i = 0; i < STAT_NROF; i++)
            {
                if (get_stat_value(&tmp->stats, i) < 0)
                {
                    ndi(NDI_UNIQUE, 0, op, "Your %s is depleted by %d",
                                  stat_name[i],
                                  -(get_stat_value(&tmp->stats, i)));
                }
            }
        }
    }
    return 1;
}

int cast_heal(object_t *op, int level, object_t *target, int spell_type)
{
    sint32    heal = 0;
    uint8     success = 0;
    object_t *sparkly;
    object_t *sparkly_at;

    /*object_t *tmp;*/

    /*LOG(llevNoLog,"dir: %d (%s -> %s)\n", dir, op?op->name:"<no op>",tmp?tmp->name:"<no tmp>");*/

    if (!op || !target)
    {
        LOG(llevBug, "BUG: cast_heal(): target or caster NULL (op: %s target: %s)\n", STRING_OBJ_NAME(op), STRING_OBJ_NAME(target));
        return 0;
    }

    switch (spell_type)
    {
        case SP_MINOR_HEAL:
          success = 1;

          heal = spell_damage_adjust(op, level, spell_type);

          if (op->type == PLAYER)
          {
              if (heal > 0)
                  ndi(NDI_UNIQUE, 0, op, "The prayer heals %s for %d hp!",
                      (op == target) ? "you" : QUERY_SHORT_NAME(target, op), heal);
              else
                  ndi(NDI_UNIQUE, 0, op, "The healing prayer fails!");
          }

          if (op != target && target->type == PLAYER)
          {
              if (heal > 0)
                  ndi(NDI_UNIQUE, 0, target, "%s casts minor healing on you healing %d hp!",
                      QUERY_SHORT_NAME(target, op), heal);
              else
                  ndi(NDI_UNIQUE, 0, target, "%s casts minor healing on you but it fails!",
                      QUERY_SHORT_NAME(target, op));
          }

          break;

        case SP_CURE_DISEASE:
          if (cure_disease(target, op))
              success = 1;
          break;

        case SP_REMOVE_DEPLETION:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_DEPLETE)) ? 1 : 0;

          break;

        case SP_RESTORATION:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_DRAIN)) ? 1 : 0;

          break;

        case SP_REMOVE_SLOW:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_SLOWED)) ? 1 : 0;

          break;

        case SP_REMOVE_FEAR:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_FEAR)) ? 1 : 0;

          break;

        case SP_REMOVE_SNARE:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_SNARE)) ? 1 : 0;

          break;

        case SP_REMOVE_PARALYZE:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_PARALYZE)) ? 1 : 0;

          break;

        case SP_REMOVE_CONFUSED:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_CONFUSED)) ? 1 : 0;

          break;

        case SP_REMOVE_BLIND:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_BLIND)) ? 1 : 0;

          break;

        case SP_CURE_POISON:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_POISON)) ? 1 : 0;

          break;

        case SP_REMOVE_DEATHSICK:
          success = (cure_what_ails_you(target, SUBTYPE_FORCE_DEATHSICK)) ? 1 : 0;

          break;

          /*
            case SP_MED_HEAL:
              heal=RANDOM_ROLL_roll(3, 6)+4;
              ndi(NDI_UNIQUE, 0,tmp, "Your wounds start to fade.");
              break;
            case SP_MAJOR_HEAL:
              ndi(NDI_UNIQUE, 0,tmp, "Your skin looks as good as new!");
              heal=RANDOM_ROLL_roll(4, 8)+8;
              break;
            case SP_HEAL:
              heal=tmp->stats.maxhp;
              ndi(NDI_UNIQUE, 0,tmp, "You feel just fine!");
              break;
            */
    }

    if (heal > 0)
    {
        if (reduce_symptoms(target, heal))
            success = 1;
        if (target->stats.hp < target->stats.maxhp)
        {
            success = 1;
            target->stats.hp += heal;
            if (target->stats.hp > target->stats.maxhp)
                target->stats.hp = target->stats.maxhp;
        }

        // update target->last_damage
        // this is for the visuel effect, showing the damage on objects or tiles(if objects died)
        // it adds all damage to last damage coming in this ptick
        if (target->damage_round_tag != pticks)
        {
            // update timestamp and reset last_damage
            target->last_damage = 0;
            target->damage_round_tag = pticks;
        }
        target->last_damage -= heal; // and add our "damage", in this situation the heal.
        // This could look strange, when we get a heal and a real damage in same ptick on same target.
    }

    if (success)
    {
        op->speed_left = -ABS(op->speed) * 3;
    }

    sparkly = sparkly_create(archetype_global._meffect, target, -1, spells[spell_type].sound, SOUND_SPELL);

    if (sparkly)
    {
        sparkly_at = get_archetype(spells[spell_type].archname);
        sparkly->animation_id = sparkly_at->animation_id;
    }

    if (insert_spell_effect(spells[spell_type].archname, target->map, target->x, target->y))
        LOG(llevDebug, "insert_spell_effect() failed: spell:%d, obj:%s target:%s\n", spell_type, STRING_OBJ_NAME(op),
            STRING_OBJ_NAME(target));
    return success;
}

int cast_summon_skeleton_warrior(object_t *op, int level, int spell_type)
{
    object_t *mob;

    if (!(mob = setup_summon(archetype_global._skel_fighter1, archetype_global._ai_minion_melee)))
    {
        return 0;
    }

    SET_FLAG(mob, FLAG_LIFELINKED);
    mob->stats.food = 100;
    mob->level = op->chosen_skill->level;

    if (!(mob = insert_summon(mob, op)))
    {
        return 0;
    }

    return 1;
}

int cast_hallowed_ground(object_t *op, int level, int spell_type)
{
    object_t *trap;
    object_t *sparkly;
    char msg[SMALL_BUF];
    const char *god;
    map_t *tmp_map;
    int i, nr, success = 0;

    god = determine_god(op);
    sprintf(msg, "You have tread upon hallowed ground! %s smites you for your heresy!", god ? god : "A God");

    // Radius of 5x5, 4x4, or 3x3 depending on level
    if (level > 100)
    {
        nr = 25;
    }
    else if (level > 75)
    {
        nr = 16;
    }
    else
    {
        nr = 9;
    }

    for (i = 0; i < nr; i++)
    {
        trap = arch_to_object(archetype_global._trap_hallowed_ground);

        if (!trap)
        {
            ndi(NDI_UNIQUE, 0, op, "%s does not seem to be listening.", god ? god : "A God");
            return 0;
        }

        if (present_arch(trap->arch, op->map, op->x + OVERLAY_X(i), op->y + OVERLAY_Y(i)))
        {
            continue;
        }

        SHSTR_FREE_AND_ADD_STRING(trap->msg, msg);
        trap->layer = MSP_SLAYER_SYSTEM;
        trap->x = op->x + OVERLAY_X(i);
        trap->y = op->y + OVERLAY_Y(i);
        trap->subtype = SUBTYPE_TRAP_HALLOWED_GROUND;
        trap->owner = op;
        trap->owner_count = op->count;
        SHSTR_FREE_AND_ADD_REF(trap->egoname, op->name);

        if (op->type == PLAYER)
        {
            // used as a backup to ensure that if a player logs out, their traps don't become "neutral" and
            // spring on innocent players.
            SET_FLAG(trap, FLAG_IS_MAGICAL);

            trap->chosen_skill = CONTR(op)->skill_ptr[SK_DIVINE_PRAYERS];
        }

        trap->stats.dam = spell_damage_adjust(op, level, SP_HALLOWED_GROUND);

        // Ensure this tile is valid prior to trying to place an object there
        tmp_map = op->map;
        if (MSP_GET(tmp_map, trap->x, trap->y) == NULL)
        {
            continue;
        }

        insert_ob_in_map(trap, tmp_map, NULL, 0);
        success = 1;
    }

    if (success)
    {
        sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_MAGIC_AVATAR, SOUND_SPELL);

        if (sparkly)
        {
            sparkly->animation_id = find_animation("meffect_green");
        }
    }

    return 1;
}

/* Determine if HG should be activated on op. This may be better off moving to rune.c
 * and made a generic function when subtype is something like TRAP_NOT_GROUP
 */
int spring_hallowed_ground(object_t *op, object_t *trap)
{
    if (!op || !trap)
    {
        return 1;
    }

    if (OBJECT_VALID(trap->owner, trap->owner_count))
    {
        // covers mob vs. player and PvP-checking
        if (get_friendship(trap->owner, op) >= FRIENDSHIP_NEUTRAL)
        {
            return 1;
        }
    }
    else
    {
        // Trap's owner logged out, so don't let their traps affect players
        if (QUERY_FLAG(trap, FLAG_IS_MAGICAL) &&
            op->type == PLAYER)
        {
            return 1;
        }
    }

    // Reset food and state since they will now be used for the animation.
    trap->stats.food = trap->arch->clone.stats.food;
    trap->state = 0;
    return 0;
}

// op is the living entity, in this case a player/npc, caster can be also a device, where the level comes from, target is where we want to cast
// strength self is also doing an auto self target before the cast
int cast_buff_force(object_t *op, object_t *caster, object_t *target, int dir, int spell_type)
{
    if (target == NULL || caster == NULL)
        return 0;

    int casting_level = SK_level(caster);

    object_t *force = NULL;
    int       is_refresh = 0, // flag if force needs an insert_ob_in_ob
              need_fix = 0; // flag if force needs a fix call

    // search player inv for a matching buff force
    object_t *tmp;
    for (tmp = target->inv; tmp; tmp = tmp->below)
    {
        if (tmp->type == FORCE)
        {
            if (tmp->weight_limit == spell_type)
            {
                force = tmp; // take existing force
                is_refresh = 1;
                break;
            }
        }
    }

    // create a new force if necessary
    if (force == NULL)
    {
        force = get_archetype("force");
        force->weight_limit = spell_type;
    }

    switch (spell_type)
    {
        case SP_STRENGTH:
            if (target->type != PLAYER)
            {
                if (op->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, op, "You can't cast this kind of spell on your target.");
                return 0;
            }

            if (target != op)
            {
                ndi(NDI_UNIQUE, 0, target, "%s casts strength on you!", op->name ? op->name : "someone");
                if (op->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, op, "You cast strength on %s!", target->name);
            }
            else
                ndi(NDI_UNIQUE, 0, target, "You cast strength on yourself!");

            int buff = 1 + casting_level / 15; // 1-14 str + 1, 15-29 str + 2, ... 105-110 str + 8
            if (force->stats.Str < buff)
            {
                force->stats.Str = buff;
                need_fix = 1;
                ndi(NDI_UNIQUE, 0, target, "You get stronger.");
                if (target != op && op->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, op, "%s gets stronger.", target->name);
            }

            if (insert_spell_effect(spells[SP_STRENGTH].archname, target->map, target->x, target->y))
                LOG(llevDebug, "insert_spell_effect() failed: spell:%d, obj:%s caster:%s target:%s\n", spell_type,
                    STRING_OBJ_NAME(op), STRING_OBJ_NAME(caster), STRING_OBJ_NAME(target));

            break;

        case SP_MANA_SHIELD:
            if (target->type != PLAYER)
            {
                if (op->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, op, "You can't cast this kind of spell on your target.");
                return 0;
            }

            if (target != op)
            {
                ndi(NDI_UNIQUE, 0, target, "%s casts mana shield level %d on you!", op->name ? op->name : "someone", casting_level);
                if (op->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, op, "You cast mana shield level %d on %s!", casting_level, target->name);
            }
            else
                ndi(NDI_UNIQUE, 0, target, "You cast mana shield level %d on yourself!", casting_level);

            if (force->manashield_level < casting_level)
            {
                if (force->manashield_level == 0)
                {
                    ndi(NDI_UNIQUE, 0, target, "A shimmering blue barrier surrounds you.");
                    if (target != op && op->type == PLAYER)
                        ndi(NDI_UNIQUE, 0, op, "A shimmering blue barrier surrounds %s.", target->name);
                }
                else
                {
                    ndi(NDI_UNIQUE, 0, target, "Your mana shield shines brighter.");
                    if (target != op && op->type == PLAYER)
                        ndi(NDI_UNIQUE, 0, op, "%s's mana shield shines brighter.", target->name);
                }

                force->manashield_level = casting_level;
                need_fix = 1;
            }

            if (insert_spell_effect(spells[SP_MANA_SHIELD].archname, target->map, target->x, target->y))
                LOG(llevDebug, "insert_spell_effect() failed: spell:%d, obj:%s caster:%s target:%s\n", spell_type,
                    STRING_OBJ_NAME(op), STRING_OBJ_NAME(caster), STRING_OBJ_NAME(target));

            break;
    }

    float duration = -0.1f * casting_level; // this is a little more than 1 minute each 10 levels
    // lvl 1 buffs for 6 seconds, lvl 110 buffs around 11 minutes 30 seconds
    // don't change to a duration shortening a previous higher cast
    if (is_refresh)
    {
        if (duration < force->speed_left)
        {
            force->speed_left = -0.1f * casting_level;
            ndi(NDI_UNIQUE, 0, target, "Your spell is refreshed.");
            if (target != op && op->type == PLAYER)
                ndi(NDI_UNIQUE, 0, op, "%s's spell is refreshed.", target->name);
        }
        else
        {
            ndi(NDI_UNIQUE, 0, op, "The existing spell is more powerful.");
        }
    }
    else
    {
        force->speed_left = -0.1f * casting_level;
    }

    force = check_obj_stat_buffs(force, target);
    SET_FLAG(force, FLAG_IS_USED_UP);

    if (!is_refresh)
    {
        SET_FLAG(force, FLAG_APPLIED);
        force = insert_ob_in_ob(force, target);
    }
    if (need_fix)
    {
        FIX_OBJECT(force, target, "cast_buff_force");
    }

    return 1;
}

/* Neutralises effects like poisoning, blindness, and confusion. */
object_t *cure_what_ails_you(object_t *op, uint8 st1)
{
    object_t *tmp = op->inv;

    for (; tmp; tmp = tmp->below)
    {
        if (tmp->type == FORCE &&
            tmp->subtype == st1)
        {
            SET_FLAG(tmp, FLAG_IS_USED_UP);
            if (!QUERY_FLAG(tmp, FLAG_IN_ACTIVELIST))
            {
                activelist_insert(tmp);
                tmp->speed = 1;
            }
            tmp->stats.food = 1;
            return tmp;
        }
    }

    return NULL;
}

/* if we are here, the arch (spell) we check was able to move
 * to this place. Wall() has failed include reflection.
 * now we look for a target.
 */
void check_fired_arch(object_t *op)
{
    msp_t    *msp;
    object_t *this,
             *next,
             *owner;
    tag_t     op_tag;
    uint8     deflected = 0;

    /* we return here if we have NOTHING blocking here */
    if (!msp_blocked(op, op->map, op->x, op->y))
    {
        return;
    }

    if (op->other_arch)
    {
        explode_object(op);
        return;
    }

    if (op->stats.sp == SP_PROBE &&
        op->type == BULLET)
    {
        probe(op);
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    if (!(owner = get_owner(op)))
    {
        owner = op;
    }

    op_tag = op->count;
    msp = MSP_KNOWN(op);

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        object_t *head = (this->head) ? this->head : this;
        tag_t   this_tag;
        int     dam = op->stats.dam;

        if (this == op)
        {
            continue;
        }

        /* Verify something which can be damaged is here.
        * In the future there could be some other object which can
        * be damaged (see FLAG_TEAR_DOWN for a fun idea), but it will
        * have to be added here.
        */
        if (!(head->type == PLAYER || head->type == MONSTER))
        {
            continue;
        }

        /* we need a extra check for pets & golems here later
         * but atm player & npc can't hit other friendly npc */
        if (get_friendship(owner, head) >= FRIENDSHIP_HELP)
        {
            continue;
        }

        if (op->type == ARROW)
        {
            if (head->deflect_missile)
            {
                dam = (int)((float)op->stats.dam * (1.0f - ((float)head->deflect_missile / 100.0f)));
                deflected = 1;
            }
        }
        else
        {
            if (head->deflect_castable)
            {
                dam = (int)((float)op->stats.dam * (1.0f - ((float)head->deflect_castable / 100.0f)));
                deflected = 1;
            }
        }

        this_tag = this->count;
        dam = damage_ob(this, dam, op, ENV_ATTACK_CHECK);

        if (!OBJECT_VALID(op, op_tag) ||
            OBJECT_VALID(this, this_tag) ||
            (op->stats.dam -= dam) < 0)
        {
            if (deflected)
            {
                if (RANDOM() % 2)
                {
                    OBJECT_TURN(op, absdir(op->direction + RANDOM_ROLL(1, 3)));
                }
                else
                {
                    OBJECT_TURN(op, absdir(op->direction + RANDOM_ROLL(5, 7)));
                }
            }
            else if (!QUERY_FLAG(op, FLAG_REMOVED))
            {
                remove_ob(op);
                move_check_off(op, NULL, MOVE_FLAG_VANISHED);
                return;
            }
        }
    }
}

void move_fired_arch(object_t *op)
{
    sint8   dir = op->direction;
    map_t  *m = op->map;
    sint16  x = op->x + OVERLAY_X(dir);
    sint16  y = op->y + OVERLAY_Y(dir);
    msp_t  *msp = MSP_GET2(m, x, y);
    tag_t   op_tag  = op->count;

    /* the spell has reached a wall and/or the end of its moving points */
    if (msp &&
        (!op->last_sp-- ||
         (!dir ||
          MSP_IS_RESTRICTED(msp))))
    {
        if (op->other_arch)
        {
            explode_object(op);
            return;
        }

        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    remove_ob(op);
    move_check_off(op, NULL, MOVE_FLAG_VANISHED);

    if (!msp)
    {
        return;
    }

    op->x = x;
    op->y = y;

    if (!insert_ob_in_map(op, m, op, 0))
    {
        return;
    }

    if (op->stats.sp == SP_PROBE)
    {
        if ((msp->flags & (MSP_FLAG_MONSTER | MSP_FLAG_PLAYER)))
        {
            probe(op);
            remove_ob(op);
            move_check_off(op, NULL, MOVE_FLAG_VANISHED);
            return;
        }
    }

    if (msp->flags & MSP_FLAG_REFL_CASTABLE)
    {
        dir = absdir(dir + 4);
        OBJECT_TURN(op, dir);
    }
    else
    {
        check_fired_arch(op);
    }
}
