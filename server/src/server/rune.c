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

#include <global.h>

#ifdef NO_ERRNO_H
extern int      errno;
#else
#   include <errno.h>
#endif

#ifdef sequent
/* stoopid sequent includes don't do this like they should */
extern char    *sys_errlist[];
extern int      sys_nerr;
#endif

/*  peterm: rune_attack
 *
 * function handles those runes which detonate but do not cast spells.
 * Remember: at this point we KNOW the trap will hit the victim -
 * so no need for wce.
 * all we need is dam and a attack form */
void rune_attack(object_t *op, object_t *victim)
{
    // arches defined around 8 for the default traps, what is also meaned as real damage if we follow editor description
    // arches for some traps in pagoda are set 100 to 5000 damage, for sure this only works when these values are set on level 1 traps
    // but level 1 traps are easy to find and disarm, on the other side this big damage gives easy exp
    // todo pagoda traps need to be defined with lower base damage but higher trap levels ...
    // same for some maps in halloween maps adjusted directly with map editor

    // we interpret base damage as real damage, as it's said in map editor
    // so there is no need to scale down from raw to real with *0.1f
    int base_dam = op->stats.dam; // save original damage, to restore this later

    // this is partially redundant with monster damage, see fix_monster living.c
    // we should try to build a consistent logic in ALL damage scaling processes
    // traps don't use a normalisation factor like mobs in fix_monster,
    // also traps don't get the level difference bonus from damage_ob attack.c
    float linear_damage = DAMAGE_LEVEL_LINEAR_FACTOR * op->level * base_dam;
    float square_damage = DAMAGE_LEVEL_SQUARE_FACTOR * op->level * op->level * (base_dam / TRAP_BASE_NORMALIZER)  ;
    float final_damage = linear_damage + square_damage;

    op->stats.dam = (sint32)final_damage;

    if (victim)
    {
        tag_t tag = victim->count;
        if (!op->inv || op->inv->type != DISEASE)
        {
            damage_ob(victim, op->stats.dam, op, ENV_ATTACK_CHECK);
            if (!OBJECT_VALID(victim, tag))
            {
                op->stats.dam = base_dam; // restore orginal value
                return;
            }
        }
        /*  if there's a disease in the needle, put it in the player */
        if (op->randomitems != NULL)
            create_treasure_list(op->randomitems, op, 0, op->level ? op->level : victim->map->difficulty, ART_CHANCE_UNSET, 0);
        if (op->inv && op->inv->type == DISEASE)
        {
            object_t *disease = op->inv;
            infect_object(victim, disease, 1);
            remove_ob(disease);
            move_check_off(disease, NULL, MOVE_FLAG_VANISHED);
        }
    }
    else
    {
        tag_t tag = op->count;

        hit_map(op, MSP_KNOWN(op));

        if (!OBJECT_VALID(op, tag))
        {
            // NO restore of op->stats.dam here, extern caller is doing this validation check again and also skips own logic
            return;
        }
    }

    op->stats.dam = base_dam; // restore orginal value
}

// set/unset FLAG_IS_TRAPED in relation to if object has traps in inventory, do a client update if necessary
void set_traped_flag(object_t *op)
{
    // null, player & monsters are not marked
    if (!op || op->type == PLAYER || op->type == MONSTER) return;

    int flag = QUERY_FLAG(op, FLAG_IS_TRAPED);
    object_t *tmp, *next;
    FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
    {
        if (tmp->type == RUNE && tmp->stats.Cha <= 1) // must be a rune and visible
        {
            SET_FLAG(op, FLAG_IS_TRAPED);
            if (!flag) OBJECT_UPDATE_UPD(op, UPD_FLAGS);
            return;
        }
    }
    CLEAR_FLAG(op, FLAG_IS_TRAPED);
    if (flag) OBJECT_UPDATE_UPD(op, UPD_FLAGS);
}

/* This function generalizes attacks by runes/traps. This ought to make
   it possible for runes to attack from the inventory,
   it'll spring the trap on the victim. */
void spring_trap(object_t *trap, object_t *victim)
{
    object_t *env;
    tag_t   trap_tag    = trap->count;

    if (!trap->stats.hp || // prevents recursion
        (GET_GMASTER_MODE(victim) & GMASTER_MODE_SA))
    {
        return;
    }

    if (trap->subtype == SUBTYPE_TRAP_HALLOWED_GROUND && spring_hallowed_ground(victim, trap))
    {
        return;
    }

    /* Only entities can trigger runes that don't cast spells, as
     * doing direct damage to a non-entity doesn't work anyway.
     * Typical example is an arrow attacking a door. */
    if (victim->type != PLAYER &&
        victim->type != MONSTER &&
        !trap->stats.sp)
        return;

    /* Event trigger and quick exit */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, NULL, NULL, 0, 0, 0))
    {
        return;
    }

    if (victim && victim->type == PLAYER && trap->msg)
        ndi(NDI_UNIQUE, 0, victim, "%s", trap->msg);

    /* Flash an image of the trap on the map. */
    for (env = trap; env->env != NULL; env = env->env)
        ;

    if(trap->subtype != SUBTYPE_TRAP_NO_SHOW)
        trap_show(trap, env);
#if 0
    trap->type = MISC_OBJECT; /* make the trap impotent */
    CLEAR_FLAG(trap, FLAG_FLY_ON);
    CLEAR_FLAG(trap, FLAG_WALK_ON);
    SHSTR_FREE(trap->msg);
    trap->stats.food = 20; /* make it stick around until its spells are gone */
    SET_FLAG(trap, FLAG_IS_USED_UP); /* ok, let the trap wear off */
    trap->speed = trap->speed_left = 1.0f;
    update_ob_speed(trap);
#endif

    if (!trap->stats.sp)
    {
        if (trap->race)
        {
            int soundtype = 0;
            int soundid;

            sscanf(trap->race, "%d", &soundtype);

            if (trap->slaying && soundtype)
            {
                if ((soundid = lookup_sound(soundtype - 1, trap->slaying)) >= 0)
                {
                    // Use victim here because trap may be in a container
                    play_sound_map(MSP_KNOWN(victim), soundid, soundtype - 1);
                }
            }
        }

        rune_attack(trap, victim);
        set_traped_flag(env);

        if (!OBJECT_VALID(trap, trap_tag))
        {
            return;
        }
    }
    else
    {
        /* This is necessary if the trap is inside something else */
        remove_ob(trap);
        move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
        set_traped_flag(env);
        trap->x = victim->x;trap->y = victim->y;
        if (!insert_ob_in_map(trap, victim->map, trap, 0))
        {
            return;
        }

        cast_spell(trap, trap, trap->direction, trap->stats.sp - 1, 1, spellNormal, NULL);
    }

    if (trap->stats.hp > 0)
        trap->stats.hp--;

    if (trap->stats.hp == 0)
    {
        trap->type = MISC_OBJECT;  /* make the trap impotent */
        CLEAR_FLAG(trap, FLAG_FLY_ON);
        CLEAR_FLAG(trap, FLAG_WALK_ON);
        SHSTR_FREE(trap->msg);
        trap->stats.food = (trap->stats.food) ? trap->stats.food : 20;  /* make it stick around until its spells are gone */
        SET_FLAG(trap, FLAG_IS_USED_UP);
        trap->speed = trap->speed_left = 1.0f;
        update_ob_speed(trap);
    }
}

/* I changed the use of this function... Now, this function does what the
 * name says: He get a trap and makes them visible and reinsert it.
 * This can be used from trigger but also from detection sources.
 * just be sure you set FLAG_IS_USED_UP in your trigger functions as speed
 * when you want start the auto destroy. MT-2003 */
int trap_show(object_t *trap, object_t *where)
{
    object_t *env;

    if (where == NULL || trap == NULL)
    {
        return 0;
    }

    /* Because we don't want unhide traps by using "see invisible" (because
     * traps are not invisibile - they are hidden) and the normal "see hidden"
     * we put them in as sys_object ... truely invisible for the client.
     * There are only 2 ways to make then visible - fire them by moving/apply them
     * or use a "see/unhide traps" skill/spell.
     * For that, we set sys_object 0 and layer 4. Don't forget to set the player
     * because level 0 is really a special thing. */
    env = trap->env;
    /* FIXME: Not entirely sure we really need do a full remove/insert any
     * more, but certainly careful msp_set_slices()/update_ob() OR
     * esrv_send_item(), depending on if trap->map or trap->env, is needed.
     * -- Smacky 20130228 */
    remove_ob(trap); /* we must remove and reinsert it.. */
    CLEAR_FLAG(trap, FLAG_SYS_OBJECT);
    CLEAR_MULTI_FLAG(trap, FLAG_IS_INVISIBLE);
    trap->stats.Cha = 1; // make it visible

    trap->layer = MSP_SLAYER_ITEMB;

    if (trap->arch != NULL && trap->arch->clone.layer != 0)
    {
        trap->layer = trap->arch->clone.layer;
    }

    if (env && env->type != PLAYER && env->type != MONSTER && env->type != TYPE_DOOR && !QUERY_FLAG(env, FLAG_NO_PASS))
    {
        SET_FLAG(env, FLAG_IS_TRAPED);
        OBJECT_UPDATE_UPD(env, UPD_FLAGS);
        insert_ob_in_ob(trap, env);
    }
    else
        insert_ob_in_map(trap, where->map, NULL, 0);
    return 1;
}

// We use 2 different rolls, one for "see trap" against hiddenness(trap->stats.Cha) of trap, other for "id trap" against trap level.
// Where the logic to reveal the trap is outside by calling trap_show, handling the id flag is inside here.
// Normally this function should not be called for visible traps, but if so we handle this.
// We only grant exp on successfully rolls against hiddenness and level.
// ID roll against trap level is only, when we can see the trap.
// Return is 1, if we can see this trap and 0 if we can't.
int trap_find(object_t *op, object_t *trap, int level)
{
    int see_trap = 0, id_trap = 0, exp_trap = 0;
    int chance, roll;

    // did we see trap?
    // ndi(NDI_UNIQUE, 0, op, "Trap cha : %d lvl : %d dam : %d", trap->stats.Cha, trap->level, trap->stats.dam);
    if (trap->stats.Cha <= 1) // this should normally not happen, but if so we allow to id visible but unidentified traps
    {
        see_trap = 1;
    }
    else
    {
        chance = MAX(MIN(50 + op->stats.Dex + level - trap->stats.Cha, 100), 0);
        roll = RANDOM_ROLL(0, 99);
        // ndi(NDI_UNIQUE, 0, op, "find trap : roll %d < chance %d)?", roll, chance);
        if (roll < chance)
        {
            see_trap = 1;
            // I take the damage adjustments from rune_attack
            // rolling chance against hiddenness is ok, but use hiddenness for exp calculation is to much atm
            // we have 2 20 and one 64 hiddeness trap in fanrir cellar on level 1 traps
            // that would be 1600 exp on the last trap there
            // lets calculate exp against the trap level first
            exp_trap = MAX(1, (trap->level)) * MAX(1, (int)(0.925f * trap->stats.dam * LEVEL_DAMAGE(trap->level)));
        }
    }

    if (see_trap)
    {
        if (!QUERY_FLAG(trap, FLAG_IDENTIFIED))
        {
            // did we id trap?
            chance = MAX(MIN(50 + op->stats.Dex + level - trap->level, 100),0);
            roll = RANDOM_ROLL(0, 99);
            // ndi(NDI_UNIQUE, 0, op, "id trap : roll %d < chance %d)?", roll, chance);

            if (roll < chance)
            {
                id_trap = 1;
                SET_FLAG(trap, FLAG_IDENTIFIED);
                // I take the damage adjustments from rune_attack
                exp_trap += MAX(1, trap->level) * MAX(1, (int)(0.925f * trap->stats.dam * LEVEL_DAMAGE(trap->level)));
            }
        }

        if (op->type == PLAYER)
        {
            if (id_trap)
            {
                ndi(NDI_UNIQUE, 0, op, "You spot a %s (lvl %d)!", trap->name, trap->level);
            }
            else
            {
                ndi(NDI_UNIQUE, 0, op, "You spot a trap, but can't identify it!");
            }

            if (exp_trap > 0)
            {
                exp_adjust(CONTR(op), SK_FIND_TRAPS, exp_trap, EXP_FLAG_CAP );
            }
        }
        return 1;
    }
    return 0;
}

// Trap disarm of unidentified traps is harder, but gives double exp when success.
// Return 1 on success, 0 on fail.
// Calling trap_disarm on a hidden trap, we handle as bug.
int trap_disarm(object_t *op, object_t *trap, int level)
{
    if (trap->stats.Cha > 1) // this should not happen
    {
        LOG(llevBug, "BUG: trap-disarm called for a hidden trap.\n");
        return 0;
    }

    // only to be save
    if (QUERY_FLAG(trap, FLAG_SYS_OBJECT) || QUERY_FLAG(trap, FLAG_IS_INVISIBLE))
    {
        trap_show(trap, trap);
    }

    int id_trap = QUERY_FLAG(trap, FLAG_IDENTIFIED);

    // for identifying traps our base chance "skill level 1 against trap level 1" is 50%
    // for unidentified traps this chance is 0%, so we need for sure higher skill level or good dexterity
    int chance = MAX(MIN((id_trap?50:0) + op->stats.Dex + level - trap->level, 100),0);
    int roll = RANDOM_ROLL(0, 99);
    // ndi(NDI_UNIQUE, 0, op, "disarm trap : roll %d < chance %d)?", roll, chance);

    if (roll<chance)
    {
        // I take the damage adjustments from rune_attack
        int trap_exp = MAX(1, trap->level) * MAX(1, (int) (0.925f * trap->stats.dam * LEVEL_DAMAGE(trap->level)));
        if (!id_trap) trap_exp *= 2; // we grant double exp, if player managed to disarm an unidentified trap

        ndi(NDI_UNIQUE, 0, op, "You successfully disarm the %s (lvl %d)!", trap->name, trap->level);
        object_t *env = trap->env;
        remove_ob(trap);
        move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
        set_traped_flag(env); // clear env flag and update client if necessary
        exp_adjust(CONTR(op), SK_DISARM_TRAPS, trap_exp, EXP_FLAG_CAP );
        return 1;
    }

    ndi(NDI_UNIQUE, 0, op, "You fail to disarm the %s (lvl %d).", trap->name, trap->level);
    spring_trap(trap, op);
    return 0;
}

// Adjusts trap level and trap hiddenness (stats.Cha) in relation to map difficulty
void trap_adjust(object_t *trap, int difficulty)
{
    int tmp; // used to calculate without overflow

    if (difficulty < 1) difficulty = 1;

    int off = difficulty / 5;

    tmp = RANDOM_ROLL(difficulty - off, difficulty + off);
    // above formula can not reach < 1, but can reach > 127
    trap->level = tmp > 127 ? 127 : tmp;

    tmp = RANDOM_ROLL(difficulty - off, difficulty + off);
    // above formula can not reach < 1, but can reach > 127
    trap->stats.Cha = tmp > 127 ? 127 : tmp;
}
