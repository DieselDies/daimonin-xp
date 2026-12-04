/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001-2006 Michael Toennies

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

static void ApplySavebed(player_t *pl, object_t *bed);
static void ApplyPotion(object_t *who, object_t *what);
static void ApplyContainer(object_t *op, object_t *sack);
static void ApplyAltar(object_t *altar, object_t *sacrifice, object_t *originator);
static void ApplyShopMat(object_t *shop_mat, object_t *op);
static void ApplySign(object_t *op, object_t *sign);
static void ApplyBook(object_t *op, object_t *tmp);
static void ApplySpellbook(object_t *op, object_t *tmp);
static void ApplyScroll(object_t *op, object_t *tmp);
static void ApplyTreasure(object_t *op, object_t *tmp);
static void ApplyFood(object_t *op, object_t *tmp);
static void ApplyPoison(object_t *op, object_t *tmp);
static void ApplyLightRefill(object_t *who, object_t *op);
static void ApplyPowerCrystal(object_t *op, object_t *crystal);
static void ApplyAnvil(object_t *op, object_t *anv);
static void ApplyHomestone(object_t *op, object_t *homestone);


// target_value 0 normal poi, where value is coming from arch->clone
// all other use this values. used for cursed pois sending value 1
static int improve_hp(object_t *who, char target_value)
{
    player_t * pl = CONTR(who);

    char check_set_value;
    if (target_value == 0)
        check_set_value = (char) who->arch->clone.stats.maxhp;
    else
        check_set_value = target_value;

    int i;
    for (i = 2; i <= who->level; i++)
    {
        if (pl->levhp[i] != check_set_value)
        {
            // update cache incrementell here. this is speed gain for fixplayer
            pl->levhp_sum += check_set_value - pl->levhp[i]; // new - old
            pl->levhp[i] = check_set_value;
            return 1;
        }
    }
    return 0;
}

static int improve_sp(object_t *who, char target_value)
{
    player_t * pl = CONTR(who);

    char check_set_value;
    if (target_value == 0)
        check_set_value = (char) who->arch->clone.stats.maxsp;
    else
        check_set_value = target_value;

    int i;
    for (i = 2; i <= pl->skillgroup_ptr[SKILLGROUP_MAGIC]->level; i++)
    {
        if (pl->levsp[i] != check_set_value)
        {
            // update cache incrementell here. this is speed gain for fixplayer
            pl->levsp_sum += check_set_value - pl->levsp[i]; // new - old
            pl->levsp[i] = check_set_value;
            return 1;
        }
    }
    return 0;
}

static int improve_grace(object_t *who, char target_value)
{
    player_t * pl = CONTR(who);

    char check_set_value;
    if (target_value == 0)
        check_set_value = (char) who->arch->clone.stats.maxgrace;
    else
        check_set_value = target_value;

    int i;
    for (i = 2; i <= pl->skillgroup_ptr[SKILLGROUP_WISDOM]->level; i++)
    {
        if (pl->levgrace[i] != check_set_value)
        {
            // update cache incrementell here. this is speed gain for fixplayer
            pl->levgrace_sum += check_set_value - pl->levgrace[i]; // new - old
            pl->levgrace[i] = check_set_value;
            return 1;
        }
    }
    return 0;
}

static int improve_random(object_t *who, char target_value)
{
  switch(RANDOM() % 4) // 0 sp, 1 grace, 2-3 hp
  {
      case 0: // 25% chance
          return improve_sp(who, target_value) ||improve_hp(who, target_value) || improve_grace(who, target_value);
      case 1: // 25% chance
          return improve_grace(who, target_value) ||improve_hp(who, target_value) || improve_sp(who, target_value);
      default: // 50% chance
          return improve_hp(who, target_value) || improve_sp(who, target_value) || improve_grace(who, target_value);
  }
}

// the whole code is focused on players, so why let monsters jmp in here? I have removed the call for monsters
static void ApplyPotion(object_t *who, object_t *what)
{
    int i;

    /* some sanity checks */
    if (!who || !what)
    {
        LOG(llevBug, "ApplyPotion() called with invalid objects! who: %s -- what: %s\n", STRING_OBJ_NAME(who), STRING_OBJ_NAME(what));
        return;
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        return;

    if (who->type == PLAYER)
    {
        object_t *sparkly;

        /* set chosen_skill to "magic device" - thats used when we "use" a potion */
        if (!change_skill(who, SK_MAGIC_DEVICES))
            return; /* no skill, no potion use (dust & balm too!) */

        THING_IDENTIFY(what);

        /* special potions. Only players get this */
        if (what->last_eat == -1) /* create a force and copy the effects in */
        {
            object_t *force = arch_to_object(archetype_global._potion_effect);

            SET_FLAG(force, FLAG_IS_USED_UP); /* or it will auto destroyed with first tick */
            force->stats.food += what->stats.food; /* how long this force will stay */
            if (force->stats.food <= 0)
                force->stats.food = 1;

            /* negative effects because cursed or damned */
            if (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED))
            {
                /* now we have a bit work because we change (multiply,...) the
                 * base values of the potion - that can invoke out of bounce
                 * values we must catch here. */

                force->stats.food *= 3; /* effects stays 3 times longer */
                for (i = 0; i < NROFATTACKS; i++)
                {
                    int tmp_r, tmp_a;

                    tmp_r = what->resist[i] > 0 ? -what->resist[i] : what->resist[i];
                    tmp_a = what->attack[i] > 0 ? -what->attack[i] : what->attack[i];

                    /* double bad effect when damned */
                    if (QUERY_FLAG(what, FLAG_DAMNED))
                    {
                        tmp_r *= 2;
                        tmp_a *= 2;
                    }

                    /* we don't want out of bound values ... */
                    if ((int) force->resist[i] + tmp_r > 100)
                        force->resist[i] = 100;
                    else if ((int) force->resist[i] + tmp_r < -100)
                        force->resist[i] = -100;
                    else
                        force->resist[i] += (sint8) tmp_r;

                    if ((int) force->attack[i] + tmp_a > 100)
                        force->attack[i] = 100;
                    else if ((int) force->attack[i] + tmp_a < 0)
                        force->attack[i] = 0;
                    else
                        force->attack[i] += tmp_a;
                }

                sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                sparkly->animation_id = find_animation("meffect_purple");
            }
            else /* all positive (when not on default negative) */
            {
                /* we don't must do the hard way like cursed/damned (no multiplication or sign change). */
                memcpy(force->resist, what->resist, sizeof(what->resist));
                memcpy(force->attack, what->attack, sizeof(what->attack));
                sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
                sparkly->animation_id = find_animation("meffect_purple");
            }

            /* now copy stats values */
            int bonus;
            if (QUERY_FLAG(what, FLAG_DAMNED))
                bonus = -2;
            else if (QUERY_FLAG(what, FLAG_CURSED))
                bonus = -1;
            else bonus = 1;
            force->stats.Str = MIN(what->stats.Str, what->stats.Str * bonus);
            force->stats.Con = MIN(what->stats.Con, what->stats.Con * bonus);
            force->stats.Dex = MIN(what->stats.Dex, what->stats.Dex * bonus);
            force->stats.Int = MIN(what->stats.Int, what->stats.Int * bonus);
            force->stats.Wis = MIN(what->stats.Wis, what->stats.Wis * bonus);
            force->stats.Pow = MIN(what->stats.Pow, what->stats.Pow * bonus);
            force->stats.Cha = MIN(what->stats.Cha, what->stats.Cha * bonus);

            force = check_obj_stat_buffs(force, who);

            /* kick the force in, and apply it to player */
            force->speed_left = -1;

            SET_FLAG(who, FLAG_NO_FIX_PLAYER);  // supress insert_ob_in_ob FIX_PLAYER and decrease_ob_nr fix_player_weight

            SET_FLAG(force, FLAG_APPLIED);
            force = insert_ob_in_ob(force, who); // no FIX_PLAYER

            CLEAR_FLAG(what, FLAG_APPLIED); // why potion has a set FLAG_APPLIED here?
            decrease_ob_nr(what, 1); // no fix_player_weight

            CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
            FIX_PLAYER(who, "ApplyPotion");
            return;
        }

        if (what->last_eat == 1) /* Potion of minor restoration */
        {
            object_t     *depl;
            archetype_t  *at;
            if (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED))
            {
// minor restoration damned/cursed
                SET_FLAG(who, FLAG_NO_FIX_PLAYER); // supress drain FIX_PLAYER and decrease_ob_nr fix_player_weight
                if (QUERY_FLAG(what, FLAG_DAMNED))
                if (QUERY_FLAG(what, FLAG_DAMNED))
                {
                    apply_depletion(who, -1, 4, NULL); /* Drain 4 random stats in 1 fast pass */
                }
                else
                {
                    apply_depletion(who, -1, 2, NULL); /* Drain 2 random stats */
                }

                decrease_ob_nr(what, 1);
                CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                FIX_PLAYER(who, "ApplyPotion - minor restoration - damned");

                sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                sparkly->animation_id = find_animation("meffect_purple");
                return;
            }
// minor restoration non cursed
            if ((at = find_archetype("drain")) == NULL)
            {
                LOG(llevBug, "BUG: Could not find archetype drain");
                return;
            }
            depl = present_arch_in_ob(at, who);
            if (depl != NULL)
            {
                // remove this and use only the ndi from FIX_PLAYER?
                stat_nr_t nr;
                for (nr = 0; nr < STAT_NROF; nr++)
                {
                    if (get_stat_value(&depl->stats, nr))
                        ndi(NDI_UNIQUE, 0, who, "%s", restore_msg[nr]);
                }
                SET_FLAG(who, FLAG_NO_FIX_PLAYER); // supress remove_ob FIX_PLAYER and decrease_ob_nr fix_player_weight
                decrease_ob_nr(what, 1); // no trigger fix_player_weight
                remove_ob(depl); // no trigger FIX_PLAYER
                CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                FIX_PLAYER(who ,"ApplyPotion - minor restoration");
            }
            else // no depletion force in player
            {
                decrease_ob_nr(what, 1); // trigger fix_player_weight
                ndi(NDI_UNIQUE, 0, who, "You feel a great loss...");
            }

            sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
            sparkly->animation_id = find_animation("meffect_yellow");
            return;
        }
        else if (what->last_eat == 2)    /* improvement potion */
        {
// improvement potions
            CLEAR_FLAG(what, FLAG_APPLIED);
            if (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED))
            {
                if (improve_random(who, 1))
                {
                    SET_FLAG(what, FLAG_NO_FIX_OBJECT);
                    decrease_ob_nr(what, 1); // no trigger fix_player_weight
                    CLEAR_FLAG(what, FLAG_NO_FIX_OBJECT);
                    FIX_PLAYER(who ,"ApplyPotion - improvement - cursed"); // full fix here
                    sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                    sparkly->animation_id = find_animation("meffect_purple");
                    ndi(NDI_UNIQUE, 0, who, "The foul potion burns like fire in you!");
                }
                else
                {
                    decrease_ob_nr(what, 1); // trigger fix_player_weight
                    sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                    sparkly->animation_id = find_animation("meffect_pink");
                    ndi(NDI_UNIQUE, 0, who, "The potion was foul but had no effect on your tortured body.");
                }
            }
            else
            {
                if (improve_random(who, 0))
                {
                    SET_FLAG(what, FLAG_NO_FIX_OBJECT);
                    decrease_ob_nr(what, 1); // no trigger fix_player_weight
                    CLEAR_FLAG(what, FLAG_NO_FIX_OBJECT);
                    FIX_PLAYER(who ,"ApplyPotion - improvement");
                    sparkly = sparkly_create(archetype_global._meffect, who, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
                    sparkly->animation_id = find_animation("meffect_green");
                    ndi(NDI_UNIQUE, 0, who, "You feel a little more perfect!");
                }
                else
                {
                    decrease_ob_nr(what, 1); // trigger fix_player_weight
                    ndi(NDI_UNIQUE, 0, who, "The potion had no effect - you are already perfect.");
                    play_sound_map(MSP_KNOWN(who), SOUND_MAGIC_DEFAULT, SOUND_SPELL);
                }
            }
            return;
        }
    }
// spell potions
    if (what->stats.sp == SP_NO_SPELL)
    {
        ndi(NDI_UNIQUE, 0, who, "Nothing happens as you apply it.");
        decrease_ob_nr(what, 1);
        return;
    }
    else // potion that casts a spell
    {
        // potion without delay can spam kill(very bad for pvp)
        // I do this check behind all the non spell based potions
        // I exclude also non combat spells, like cure poison from this delay.

        int delay = 0; // flag (add delay only for valid and non combat spells)
        if (find_spell(what->stats.sp))
        {
            if ((spells[what->stats.sp].flags & SPELL_DESC_TOWN) == 0)
            {
                // stand up here (also when still on timer)
                player_t *pl = CONTR(who);
                if (pl && pl->rest_sitting) pl->rest_sitting = pl->rest_mode = 0;

                if (!check_skill_action_time(who, who->chosen_skill))
                {
                    return;
                }
                delay = 1;
            }
        }

        cast_spell(who, what, 0, what->stats.sp, 1, spellPotion, NULL); /* apply potion ALWAYS fire on the spot the applier stands - good for healing - bad for firestorm */

        if (delay == 1)
        {
            // add the delay
            float ticks = (float)(spells[what->stats.sp].time) * RANGED_DELAY_TIME;
            set_action_time(who, ticks);
        }

        SET_FLAG(what, FLAG_NO_FIX_OBJECT);
        decrease_ob_nr(what, 1);
        CLEAR_FLAG(what, FLAG_NO_FIX_OBJECT);

        /* if youre dead, no point in doing this... */
        if (!QUERY_FLAG(who, FLAG_REMOVED))
            FIX_PLAYER(who ,"ApplyPotion - cast something");
        return;
    }
}

/* Eneq(@csd.uu.se): Handle apply on containers.
 * op is the player, sack is the container the player is opening or closing.
 * return 1 if an object is apllied somehow or another, 0 if error/no apply
 *
 * Reminder - there are three states for any container - closed (non applied),
 * applied (not open, but objects that match get tossed into it), and open
 * (applied flag set, and op->container points to the open container)
 * I added mutiple apply of one container with a player list. MT 07.02.2004 */
static void ApplyContainer(object_t *op, object_t *sack)
{
    player_t *pl;
    object_t *cont;

    /*
     * NOTE / REJECTED IDEA:
     * Do NOT add cursed mechanics to containers (preventing unready/close).
     * Since players can only have one container linked at a time, a locked/cursed
     * container UI state would permanently break interaction with other containers,
     * corpses, and floor objects.
     */

    if (op->type != PLAYER || !(pl = CONTR(op)))
    {
        LOG(llevBug, "BUG: ApplyContainer: called from non player: <%s>!\n", STRING_OBJ_NAME(op));
        return;
    }

    /* Target object MUST be a container */
    if (sack == NULL || sack->type != CONTAINER)
    {
        LOG(llevBug, "BUG: ApplyContainer: object_t *sack = %s is not container !\n", STRING_OBJ_NAME(sack));
        return;
    }

    /*
     * VALIDATION CHECK FIRST:
     * Check container placement BEFORE closing currently open containers.
     *
     * A container can only be applied/opened if:
     * 1) It is directly on the map floor (sack->env == NULL)
     * 2) It is directly in the player's inventory (sack->env == op)
     *
     * Nested containers (containers inside corpses, chests, or other players)
     * cannot be opened directly. They must be picked up first.
     */
    if (sack->env != NULL && sack->env != op)
    {
        ndi(NDI_UNIQUE, 0, op, "You must take %s before opening it.",
            query_name(sack, op, ARTICLE_DEFINITE, 0));
        return;
    }

    cont = pl->container; /* cont is NULL or the player is already linked to an open container */

    /*
     * Close currently opened container (if any).
     * If the player applied the ALREADY opened container, this acts as a toggle to close it.
     * If the player applied a NEW container, we close the old one first and proceed to open the new one.
     */
    if (cont)
    {
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_CLOSE, cont, op, NULL, NULL, 0, 0, 0, NULL))
            return;

        /* container_unlink_player returns 1 if container is now fully closed,
         * or 0 if other players are still viewing it (or link was already cleared). */
        const char *action_verb = container_unlink_player(pl) ? "close" : "leave";

        ndi(NDI_UNIQUE, 0, op, "You %s %s.", action_verb, query_name(cont, op, ARTICLE_DEFINITE, 0));

        /* If we just closed the container we clicked on, we are done (toggle off). */
        if (cont == sack)
            return;
    }

    /* at this point we ready a container OR we open it! */

    /* If the player is trying to open it (which he must be doing if we got here),
     * and it is locked, check to see if player has the equipment to open it.
     */

    if (sack->slaying) /* it's locked or personalized*/
    {
        if (sack->subtype == SUBTYPE_CONTAINER_NORMAL)
        {
            object_t *key = door_find_key(op, sack);

            if (!key)
            {
                ndi(NDI_UNIQUE, 0, op, "You don't have a key to unlock %s.",
                    query_name(sack, op, ARTICLE_DEFINITE, 0));
                return;
            }

            if (!QUERY_FLAG(key, FLAG_SYS_OBJECT))
            {
                ndi(NDI_UNIQUE, 0, op, "You unlock %s with %s.",
                    query_name(sack, op, ARTICLE_DEFINITE, 0),
                    QUERY_SHORT_NAME(key, op));
            }
        }
        else
        {
            if ((sack->subtype == SUBTYPE_CONTAINER_CORPSE_group ||
                sack->subtype == SUBTYPE_CONTAINER_CORPSE_player) &&
                sack->slaying != op->name)
            {
                ndi(NDI_UNIQUE, 0, op, "It is not your bounty.");
                return;
            }
        }
    }

    /* By the time we get here, we have made sure any other container has been closed and
     * if this is a locked container, the player has the key to open it.
     */
    // todo test if this old idea of locked chests is working ...

    /*
     * At this point, sack->env is guaranteed to be either NULL (on the floor)
     * or op (in player inventory).
     */
    if (sack->env == NULL) /* Case A: Container is on the floor */
    {
        ndi(NDI_UNIQUE, 0, op, "You open %s.",
            query_name(sack, op, ARTICLE_DEFINITE, 0));

        // if other players have opened this container, we skip trap checks
        if (sack->attacked_by == NULL)
        {
            if (sack->map) // we skip also here. This should normally not happen here. If so someone before made some bad mistakes.
            {
                if (sack->map->name) // same here, map without a map name? should not happen.
                {
                    int len = strlen(sack->map->name);
                    if (len < 9 || strcmp(sack->map->name + len - 9, "Apartment") != 0)
                    {
                        // we do trap skill checks not in maps, where names end with "Apartment"
                        // todo perhaps find a better solution, like flag containers with traps in

                        // auto find/disarm trap - check for traps in container and trigger skills
                        object_t *skill_find_traps = pl->skill_ptr[SK_FIND_TRAPS];
                        object_t *skill_disarm_traps = pl->skill_ptr[SK_DISARM_TRAPS];

                        int break_opening = 0;
                        object_t *this, *next;
                        FOREACH_OBJECT_IN_OBJECT(this, sack, next)
                        {
                            if (this->type == RUNE)
                            {
                                if (this->stats.Cha > 1)
                                {
                                    if (skill_find_traps)
                                    {
                                        if (trap_find(pl->ob, this, skill_find_traps->level))
                                        {
                                            trap_show(this, sack);
                                            break_opening = 1;
                                        }
                                    }
                                }
                                else // this->stats.Cha <= 1
                                {
                                    if (skill_disarm_traps)
                                    {
                                        ndi(NDI_UNIQUE, 0, pl->ob, "You try to disarm a trap.");
                                        trap_disarm(pl->ob, this, skill_disarm_traps->level);
                                    }
                                }
                            }
                        }

                        if (break_opening)
                        {
                            ndi(NDI_UNIQUE, 0, pl->ob, "You stop opening the %s.", STRING_OBJ_NAME(sack));
                            return;
                        }
                    }
                }
            }
        }

        SET_FLAG(sack, FLAG_BEEN_APPLIED);

        if (sack->subtype & SUBTYPE_CONTAINER_CORPSE)
        {
            msp_t *msp = (sack->map) ? MSP_KNOWN(sack) : NULL;

            if (msp &&
                sack->glow_radius)
            {
                adjust_light_source(msp, -(sack->glow_radius));
                sack->glow_radius = 0;
            }
            SET_FLAG(sack, FLAG_IDENTIFIED);
        }

        if (sack->subtype & SUBTYPE_CONTAINER_TREASURE &&
            sack->randomitems != NULL)
        {
            create_treasure_list(sack->randomitems, sack, 0,
                op->map->difficulty, ART_CHANCE_UNSET, 0);
            unlink_treasurelists(sack->randomitems, 0);
            sack->randomitems = NULL;
        }

        container_link(pl, sack);
    }
    else /* Case B: Container is in player's inventory */
    {
        if (QUERY_FLAG(sack, FLAG_APPLIED)) /* readied sack becoming open */
        {
            ndi(NDI_UNIQUE, 0, op, "You open %s.",
                query_name(sack, op, ARTICLE_DEFINITE, 0));
            SET_FLAG(sack, FLAG_BEEN_APPLIED);
            container_link(pl, sack);
        }
        else
        {
            object_t *tmp,
                   *next;

            /* We don't allow multiple applied containers of the same type (race) */
            /* No need for recursive search, since only top-level containers may be applied */
            FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
            {
                if (QUERY_FLAG(tmp, FLAG_APPLIED) && tmp->type == CONTAINER &&
                        tmp->race == sack->race && tmp != sack)
                {
                    CLEAR_FLAG(tmp, FLAG_APPLIED);
                    ndi(NDI_UNIQUE, 0, op, "You unreadied %s.",
                        query_name(tmp, op, ARTICLE_DEFINITE, 0));
                    OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
                }
            }

            ndi(NDI_UNIQUE, 0, op, "You readied %s.",
                query_name(sack, op, ARTICLE_DEFINITE, 0));
            SET_FLAG(sack, FLAG_APPLIED);
            OBJECT_UPDATE_UPD(sack, UPD_FLAGS);

            // container_trap(op, sack); /* search & explode a rune in the container */
            // this is only the trigger when we apply/ready a container
            // when we apply/open a container we call container_link
            // so when we apply/open in our own inventory we for sure trigger another container_trap looping our inv
            // AND we trigger a loop searching for quest triggers

            // this needs for sure a rework, with addionally flag(s) on the containers
            // for now keep at least this apply/ready container check inactive
            /* Performance Optimization:
             * Deactivated container_trap() for player inventory items.
             * Current Issue: This logic iterates through the entire container
             * content every time a player applies it.
             *
             * In its current state, it lacks proper skill checks (Trap Find/Disarm)
             * and triggers blindly even for master-level players.
             *
             * Note: In container_link(), this is still active for map containers,
             * but it also suffers from performance hits in large player-storage
             * containers (as the check triggers for every 'first' opener).
             *
             * TODO: Implement FLAG_HAS_TRAP on containers to skip the scan.
             * See also: container_link() in container.c. */
        }
    }
}

static void ApplyAltar(object_t *altar, object_t *sacrifice, object_t *originator)
{
    /* Only players can make sacrifices on spell casting altars. */
    if (altar->stats.sp != -1 && (!originator || originator->type != PLAYER))
        return;
    if (operate_altar(altar, &sacrifice))
    {
        /* Simple check.
         * with an altar.  We call it a Potion - altars are stationary - it
         * is up to map designers to use them properly.
        * Change: I changed .sp from 0 = no spell to -1. So we can cast first
        * spell too... No idea why this was not done in crossfire. ;T-2003
         */
        if (altar->stats.sp != -1)
        {
            ndi(NDI_WHITE, 0, originator, "The altar casts %s.", spells[altar->stats.sp].name);
            cast_spell(originator, altar, altar->last_sp, altar->stats.sp, 0, spellPotion, NULL);
            /* If it is connected, push the button.  Fixes some problems with
             * old maps.
             */
            signal_connection(altar, sacrifice, originator, altar->map);
        }
        else
        {
            altar->weight_limit = 1;  /* works only once */
            signal_connection(altar, sacrifice, originator, altar->map);
        }
        return;
    }
    else
    {
        return;
    }
}

static void ApplyShopMat(object_t *shop_mat, object_t *op)
{
    msp_t *msp;

    /* Event trigger and quick exit */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, shop_mat, op, NULL, NULL, 0, 0, 0, NULL))
    {
        return;
    }

    SET_FLAG(op, FLAG_NO_APPLY); // prevent loops

    /* Players who can use a shop mat (either entering a shop or leaving with
     * affordable goods (will be bought by shop_checkout())/nothing). */
    if (op->type == PLAYER &&
        shop_checkout(op, op->inv))
    {
        object_t   *shop;

        msp = MSP_KNOWN(shop_mat);
        MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

        /* When leaving a shop, print the mat msg if any. */
        if (shop &&
            shop_mat->msg)
        {
            ndi(NDI_UNIQUE, 0, op, "%s", shop_mat->msg);
        }

        /* Non-destructively teleported. */
        if (!teleport(shop_mat, op))
        {
            msp = MSP_KNOWN(op);
            MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

            /* When entering a shop, print the floor msg and name if any. */
            if (shop &&
                shop->msg)
            {
                char buf[LARGE_BUF];

                int val = sprintf(buf, "%s", shop->msg);

                if (shop->name)
                {
                    sprintf(buf + val, " %s!\n", shop->name);
                }

                ndi(NDI_UNIQUE, 0, op, "%s", buf);
            }
        }
    }
    /* Players who cannot pass though the shop mat and non-players. */
    else
    {
        msp = MSP_KNOWN(op);
        (void)enter_map(op, msp, shop_mat, OVERLAY_FIXED, 0);
    }

    CLEAR_FLAG(op, FLAG_NO_APPLY);
}

static void ApplySign(object_t *op, object_t *sign)
{
    int raceval = 0;

    if (sign->stats.food)
    {
        if (sign->last_eat >= sign->stats.food)
        {
            if (!QUERY_FLAG(sign, FLAG_WALK_ON) && !QUERY_FLAG(sign, FLAG_FLY_ON))
                ndi(NDI_UNIQUE, 0, op, "You cannot read it anymore.");
            return;
        }
        sign->last_eat++;
    }

    /* Sign or magic mouth?  Do we need to see it, or does it talk to us?
     * No way to know for sure.
     *
     * This check fails for signs with FLAG_WALK_ON/FLAG_FLY_ON.  Checking
     * for FLAG_INVISIBLE instead of FLAG_WALK_ON/FLAG_FLY_ON would fail
     * for magic mouths that have been made visible.
     */
    if (!QUERY_FLAG(sign, FLAG_WALK_ON) &&
        !QUERY_FLAG(sign, FLAG_FLY_ON))
    {
        if (QUERY_FLAG(op, FLAG_BLIND))
        {
            ndi(NDI_UNIQUE, 0, op, "You are unable to read while blind.");
            return;
        }

        /* you has the right skill & language knowledge to read it? */
        else if (sign->msg)
        {
            if (!change_skill(op, SK_LITERACY))
            {
                return;
            }
            else if ((op->chosen_skill->weight_limit & sign->weight_limit) != sign->weight_limit)
            {
                ndi(NDI_UNIQUE, 0, op, "You are unable to decipher %s.\nIt is written in %s.",
                    query_name(sign, op, ARTICLE_DEFINITE, 0), get_language(sign->weight_limit));
                return;
            }
        }
    }

    /* Signs should trigger APPLY events, and magic mouths should trigger TRIGGER events,
     * so we trigger both to be sure... */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, sign, op, NULL, NULL, 0, 0, 0, NULL))
        return;
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, sign, op, NULL, NULL, 0, 0, 0, NULL))
        return;

    /* sign */
    if (sign->race)
        (void)sscanf(sign->race, "%d", &raceval);
    if (!QUERY_FLAG(sign, FLAG_SYS_OBJECT))
    {
        if (!sign->msg)
            ndi(NDI_UNIQUE, 0, op, "Nothing is written on %s.",
                query_name(sign, op, ARTICLE_DEFINITE, 0));
        else
        {
            ndi(NDI_UNIQUE, 0, op, "%s is written in %s.\nYou start reading it.",
                query_name(sign, op, ARTICLE_DEFINITE, 0), get_language(sign->weight_limit));
            ndi(NDI_UNIQUE | NDI_NAVY, 0, op, "%s", sign->msg);
        }
    }
    /* magic mouth */
    else if (sign->msg ||
             (raceval &&
              sign->slaying))
    {
        if (sign->direction == 0 ||
            sign->direction == op->direction ||
            (QUERY_FLAG(sign, FLAG_SPLITTING) &&
             (absdir(sign->direction + 1) == op->direction ||
              absdir(sign->direction - 1) == op->direction)))
        {
            if (sign->msg)
                ndi(NDI_UNIQUE | NDI_NAVY, 0, op, "%s", sign->msg);

            if (raceval && sign->slaying)
            {
                int sid;

                if ((sid = lookup_sound(raceval - 1, sign->slaying)) >= 0)
                    play_sound_player_only(CONTR(op), sid, raceval - 1, 0, 0);
            }
        }
    }
}

/* FIXME: This is already handled by the caller. */
#define MOVEAPPLYBYFLAGS(_O1_, _O2_, _F_) \
    ((!((_F_) & MOVE_FLAG_VANISHED) && \
      ((IS_AIRBORNE((_O2_)) && \
        ((((_F_) & MOVE_FLAG_FLY_ON) && \
          QUERY_FLAG((_O2_), FLAG_FLY_ON)) || \
         (((_F_) & MOVE_FLAG_FLY_OFF) && \
          QUERY_FLAG((_O2_), FLAG_FLY_OFF)))) || \
       (!IS_AIRBORNE((_O1_)) && \
        ((((_F_) & MOVE_FLAG_WALK_ON) && \
          QUERY_FLAG((_O2_), FLAG_WALK_ON)) || \
         (((_F_) & MOVE_FLAG_WALK_OFF) && \
          QUERY_FLAG((_O2_), FLAG_WALK_OFF)))))) \
     ? 1 : 0)

/* 'victim' moves onto 'trap' (trap has FLAG_WALK_ON or FLAG_FLY_ON set) or
 * 'victim' leaves 'trap' (trap has FLAG_WALK_OFF or FLAG_FLY_OFF) set.
 *
 * if victim is a player with gmaster_wizpass, don't trigger the 'trap'.
 *
 * originator: Player, monster or other object that caused 'victim' to move
 * onto 'trap'.  Will receive messages caused by this action.  May be NULL.
 * However, some types of traps require an originator to function.
 *
 * I added the flags parameter to give the single events more information
 * about whats going on:
 * Most important is the "MOVE_FLAG_VANISHED" flag.
 * If set, a object has left a tile but "vanished" and not moved (perhaps
 * it exploded or whatever). This means that some events are not triggered
 * like trapdoors or teleporter traps for example which have a "FLY/MOVE_OFF"
 * set. This will avoid that they touch invalid objects.
 */

void move_apply(object_t *const trap_obj, object_t *const victim, object_t *const originator, const uint16 flags)
{
    object_t *const trap = (trap_obj->head) ? trap_obj->head : trap_obj;
    player_t *pl = NULL;
    static int recursion_depth = 0;

    if (victim->type == PLAYER)
    {
        if (!(pl = CONTR(victim)) ||
            pl->gmaster_wizpass)
        {
            return;
        }
    }
    else if (QUERY_FLAG(trap, FLAG_PLAYER_ONLY))
    {
        return;
    }

    /* If victim is entity and trap is bound to an ego shared by victim, do nothing. */
    // todo we have owner mechanics, do we really need this?
    if (trap->egomode > 0 &&
        (victim->type == PLAYER || victim->type == MONSTER) &&
        egoitem_check(victim, trap, 1) == 0)
    {
        return;
    }

    /* move_apply() is the most likely candidate for causing unwanted and
     * possibly unlimited recursion. */
    /* The following was changed because it was causing perfeclty correct
       maps to fail.  1)  it's not an error to recurse:
       rune detonates, summoning monster.  monster lands on nearby rune.
       nearby rune detonates.  This sort of recursion is expected and
       proper.  This code was causing needless crashes. */
    if (recursion_depth >= 500)
    {
        LOG(llevDebug,
            "WARNING: move_apply(): aborting recursion "
            "[trap arch %s, name %s; victim arch %s, name %s]\n",
            trap->arch->name, trap->name, victim->arch->name, victim->name);
        return;
    }
    recursion_depth++;

    switch (trap->type)
    {
        /* these objects can trigger other objects connected to them.
         * We need to check them at map loading time and other special
         * events to be sure to have a 100% working map state. */
        case BUTTON:
        case PEDESTAL:
            update_button(trap, victim, originator);
            break;

        case TRIGGER_BUTTON:
        case TRIGGER_PEDESTAL:
        case TRIGGER_ALTAR:
            check_trigger(trap, victim, originator);
            break;

        case CHECK_INV:
            if (MOVEAPPLYBYFLAGS(victim, trap, flags) &&
                (victim->type == PLAYER ||
                 victim->type == MONSTER))
            {
                (void)check_inv(victim, trap);
            }
        break;

        /* these objects trigger to but they are "instant".
         * We don't need to check them when loading. */
        case ALTAR:
            ApplyAltar(trap, victim, originator);
            break;

        case PLAYERMOVER:
            /*
             if (trap->attacktype && (trap->level || victim->type!=PLAYER)) {
            if (!trap->stats.maxsp) trap->stats.maxsp=2;
            victim->speed_left = -ABS(trap->stats.maxsp*victim->speed/trap->speed);
            if (victim->speed_left<-50.0) victim->speed_left=-50.0;
             }
            */
            break;

        case SPINNER:
            /* should be walk_on/fly_on only */
            if (victim->direction)
            {
                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, originator, NULL, 0, 0, 0, NULL))
                    break;

              OBJECT_TURN(victim, RANDOM_ROLL(1, 8));
          }
          break;

        case DIRECTOR:
            if (victim->direction)
            {
                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, originator, NULL, 0, 0, 0, NULL))
                    break;

                OBJECT_TURN(victim, trap->direction);
            }
            break;

        case THROWN_OBJ:
            if (trap->inv == NULL)
            {
                break;
            }
        /* fallthrough */
        case ARROW:
            {
                if (!(flags & MOVE_FLAG_VANISHED))
                {
                    object_t *owner = get_owner(trap);
                    if (!owner)
                    {
                        remove_ob(trap);
                        move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                        break;
                    }

                    if (victim->type == PLAYER || victim->type == MONSTER)
                    {
                        /* Prevent self-harm & friendly fire */
                        if (owner != victim && get_friendship(owner, victim) < FRIENDSHIP_HELP)
                        {
                            // we don't want trigger the reflect, if something runs in the projectile
                            // I don't want add an extra parameter to function call, like noreflect
                            // would only slow down code for the normal hit situations, where the missile moves and hit
                            // I simply flag this as FLAG_WAS_REFLECTED here
                            SET_FLAG(trap, FLAG_WAS_REFLECTED);
                            hit_with_arrow(victim, owner, trap);
                        }
                    }
                    else if (QUERY_FLAG(victim, FLAG_NO_PASS))  // e.g. someone push a boulder to block enemy missiles
                    {
                        if (OBJECT_VALID(trap, trap->count) && !QUERY_FLAG(trap, FLAG_REMOVED))
                        {
                            plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, trap, victim, NULL, NULL, 0, 0, 0, NULL);
                            stop_missile(trap);
                        }
                    }
                }
            }
            break;

        case CONE: // storms
        case LIGHTNING: // bolts
            {
                if (!(flags & MOVE_FLAG_VANISHED))
                {
                    object_t *owner = get_owner(trap);
                    if (!owner)
                    {
                        remove_ob(trap);
                        move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                    }

                    if (victim->type == PLAYER || victim->type == MONSTER)
                    {
                        if (owner != victim && get_friendship(owner, victim) < FRIENDSHIP_HELP)
                        {
                            damage_ob(victim, trap->stats.dam, trap);
                        }
                    }
                    else if (QUERY_FLAG(victim, FLAG_NO_PASS)) // e.g. someone push a boulder to block enemy storms/bolts
                    {
                        if (OBJECT_VALID(trap, trap->count) && !QUERY_FLAG(trap, FLAG_REMOVED))
                        {
                            remove_ob(trap);
                            move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                        }
                    }
                }
            }
            break;
        case BULLET:
            {
                if (!(flags & MOVE_FLAG_VANISHED))
                {
                    object_t *owner = get_owner(trap);
                    if (!owner)
                    {
                        remove_ob(trap);
                        move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                    }

                    if (victim->type == PLAYER || victim->type == MONSTER)
                    {
                        if (owner != victim)
                        {
                            if (trap->stats.sp == SP_PROBE)
                            {
                                if (owner->type == PLAYER)
                                {
                                    ndi(NDI_UNIQUE, 0, owner, "You probe %s.", STRING_OBJ_NAME(victim));
                                    examine(owner, victim, 1);
                                }
                            }
                            else if (get_friendship(owner, victim) < FRIENDSHIP_HELP)
                            {
                                damage_ob(victim, trap->stats.dam, trap);
                            }

                            if (OBJECT_VALID(trap, trap->count))
                            {
                                remove_ob(trap);
                                move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                            }
                        }
                    }
                    else if (QUERY_FLAG(victim, FLAG_NO_PASS)) // e.g. someone push a boulder to block enemy storms/bolts
                    {
                        if (OBJECT_VALID(trap, trap->count))
                        {
                            remove_ob(trap);
                            move_check_off(trap, NULL, MOVE_FLAG_VANISHED);
                        }
                    }
                }
            }
            break;

        /* FIXME: this doesn't look correct.
         * This function will be called once for every object on the square (I think),
         * but the code below also goes through the first 100 objects on the square)
         * Gecko 2006-11-14. */
        case TRAPDOOR:
        {
            int       max, sound_was_played;
            object_t   *ab;

            if ((flags & MOVE_FLAG_VANISHED))
                break;

            if (!trap->weight_limit)
            {
                sint32    tot;
                for (ab = trap->above,tot = 0; ab != NULL; ab = ab->above)
                    if (!IS_AIRBORNE(ab))
                        tot += WEIGHT_OVERALL(ab);
                if (!(trap->weight_limit = (tot > trap->weight) ? 1 : 0))
                    break;
                SET_ANIMATION(trap, (NUM_ANIMATIONS(trap) / NUM_FACINGS(trap)) * trap->direction + trap->weight_limit);
                OBJECT_UPDATE_UPD(trap, UPD_ANIM);
            }
            for (ab = trap->above, max = 100, sound_was_played = 0;
                 --max && ab && !IS_AIRBORNE(ab);
                 ab = ab->above)
            {
                if (!sound_was_played)
                {
                    play_sound_map(MSP_KNOWN(trap), SOUND_FALL_HOLE, SOUND_NORMAL);
                    sound_was_played = 1;
                }
                if (ab->type == PLAYER)
                    ndi(NDI_UNIQUE, 0, ab, "You fall into a trapdoor!");
                (void)enter_map_by_exit(ab, trap);
            }
            break;
        }

        case PIT:
            /* Pit not open? */
            if ((flags & MOVE_FLAG_VANISHED) || trap->stats.wc > 0)
                break;
            play_sound_map(MSP_KNOWN(victim), SOUND_FALL_HOLE, SOUND_NORMAL);

            if (enter_map_by_exit(victim, trap))
                if (pl)
                    ndi(NDI_UNIQUE, 0, victim, "You fall through the hole!\n");

            break;

        case EXIT:
            if (pl && !(flags & MOVE_FLAG_VANISHED))
            {
                (void)enter_map_by_exit(victim, trap);
            }

          break;

        case SHOP_MAT:
            if (!(flags & MOVE_FLAG_VANISHED))
                ApplyShopMat(trap, victim);
            break;

        case SIGN:
            if (pl) /* only player should be able read signs */
                ApplySign(victim, trap);
            break;

          /* FIXME: Huh? can containers be WALK_ON??? Gecko 2006-11-14 */
        case CONTAINER:
            if (pl)
            {
                if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, NULL, NULL, 0, 0, 0, NULL))
                    ApplyContainer(victim, trap);
            }
            break;

        case RUNE:
            if (!(flags & MOVE_FLAG_VANISHED))
            {
                spring_trap(trap, victim);
            }
            break;

        default:
            LOG(llevMapbug, "MAPBUG:: %s[%s %d %d]: Type %d with fly/walk on/off not handled!\n",
                STRING_OBJ_NAME(trap), STRING_MAP_PATH(trap->map), trap->x,
                trap->y, trap->type);
            break;
    }

    recursion_depth--;
}


static void ApplyBook(object_t *op, object_t *tmp)
{
    sockbuf_struct *sptr;
    char    buf[HUGE_BUF];
    size_t  len;
    size_t  catlen;

    if (QUERY_FLAG(op, FLAG_BLIND))
    {
        ndi(NDI_UNIQUE, 0, op, "You are unable to read while blind.");
        return;
    }

    /* you has the right skill & language knowledge to read it? */
    if (!change_skill(op, SK_LITERACY))
    {
        return;
    }
    else if((op->chosen_skill->weight_limit & tmp->weight_limit)!=tmp->weight_limit)
    {
        ndi(NDI_UNIQUE, 0, op, "You are unable to decipher %s.\nIts written in %s.",
            query_name(tmp, op, ARTICLE_DEFINITE, 0), get_language(tmp->weight_limit));
        return;
    }

    ndi(NDI_UNIQUE, 0, op, "You open %s and start reading.",
        query_name(tmp, op, ARTICLE_DEFINITE, 0));

    /* Non-zero return value from script means stop here */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0, NULL))
        return;

    if (tmp->msg == NULL)
    {
        ndi(NDI_UNIQUE, 0, op, "You open %s and find it empty.",
            query_name(tmp, op, ARTICLE_DEFINITE, 0));
        return;
    }

    THING_IDENTIFY(tmp);

    /* invoke the new client sided book interface */
    sprintf(buf,"<b t=\"%s%s%s\">", tmp->name?tmp->name:"Book",tmp->title?" ":"",tmp->title?tmp->title:"");
    len = strlen(buf);
    catlen = strlen(tmp->msg);
    if ((len + catlen) >= HUGE_BUF)
        catlen = HUGE_BUF - len - 1;
    strncat(buf, tmp->msg, catlen);
    buf[len + catlen] = '\0';
    len = strlen(buf);
    SOCKBUF_REQUEST_BUFFER(&CONTR(op)->socket, (len > SOCKET_SIZE_MEDIUM) ? SOCKET_SIZE_HUGE : SOCKET_SIZE_MEDIUM);
    sptr = ACTIVE_SOCKBUF(&CONTR(op)->socket);
    SockBuf_AddInt(sptr, tmp->weight_limit);
    SockBuf_AddString(sptr, buf, len);
    SOCKBUF_REQUEST_FINISH(&CONTR(op)->socket, SERVER_CMD_BOOK, SOCKBUF_DYNAMIC);
}


static void ApplySpellbook(object_t *op, object_t *tmp)
{
    if (QUERY_FLAG(op, FLAG_BLIND))
    {
        ndi(NDI_UNIQUE, 0, op, "You are unable to read while blind.");
        return;
    }

    /* artifact_spellbooks have 'slaying' field point to a spell name,
    ** instead of having their spell stored in stats.sp.  We should update
    ** stats->sp to point to that spell */

    if (tmp->slaying != NULL)
    {
        if ((tmp->stats.sp = look_up_spell_name(tmp->slaying)) < 0)
        {
            tmp->stats.sp = -1;
            ndi(NDI_UNIQUE, 0, op, "The book's formula for %s is incomplete", tmp->slaying);
            return;
        }
        /* now clear tmp->slaying since we no longer need it */
        SHSTR_FREE(tmp->slaying);
    }

    /* need a literacy skill to learn spells. Also, having a literacy level
     * lower than the spell will make learning the spell more difficult */
    if (!change_skill(op, SK_LITERACY))
    {
        return;
    }
    if (tmp->stats.sp <0 || tmp->stats.sp> NROFREALSPELLS || spells[tmp->stats.sp].level > (SK_level(op) + 10))
    {
        ndi(NDI_UNIQUE, 0, op, "You are unable to decipher the strange symbols.");
        return;
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0, NULL))
        return;

    ndi(NDI_UNIQUE, 0, op, "The spellbook contains the spell %s (lvl %d).",
        spells[tmp->stats.sp].name,
        spells[tmp->stats.sp].level);

    if (check_spell_known(op, tmp->stats.sp) &&
        tmp->stats.Wis)
    {
        ndi(NDI_UNIQUE, 0, op, "You already know that spell.\n");
        THING_IDENTIFY(tmp);
        return;
    }

    /* I changed spell learning in 3 ways:
     *
     *  1- MU spells use Int to learn, Cleric spells use Wisdom
     *
     *  2- The learner's level (in skills sytem level==literacy level; if no
     *     skills level == overall level) impacts the chances of spell learning.
     *
     *  3 -Automatically fail to learn if you read while confused
     *
     * Overall, chances are the same but a player will find having a high
     * literacy rate very useful!  -b.t.
     */
    if (QUERY_FLAG(op, FLAG_CONFUSED))
    {
        ndi(NDI_UNIQUE, 0, op, "In your confused state you flub the wording of the text!");
    }
    else if (QUERY_FLAG(tmp, FLAG_NO_DROP))
    {
        ndi(NDI_UNIQUE, 0, op, "You succeed in learning the spell!");
        do_learn_spell(op, tmp->stats.sp);
    }
    else
    {
        play_sound_player_only(CONTR(op), SOUND_FUMBLE_SPELL, SOUND_NORMAL, 0, 0);
        ndi(NDI_UNIQUE, 0, op, "You fail to learn the spell.\n");
    }
    decrease_ob_nr(tmp, 1);
}

static void ApplyScroll(object_t *op, object_t *tmp)
{
    /*object_t *old_skill;*/
    int scroll_spell = tmp->stats.sp;

    if (QUERY_FLAG(op, FLAG_BLIND))
    {
        ndi(NDI_UNIQUE, 0, op, "You are unable to read while blind.");
        return;
    }

    if (scroll_spell < 0 || scroll_spell >= NROFREALSPELLS)
    {
        ndi(NDI_UNIQUE, 0, op, "The scroll just doesn't make sense!");
        return;
    }

    if (op->type == PLAYER)
    {
        /*old_skill = op->chosen_skill;*/
        /* players need a literacy skill to read stuff! */
        if (!change_skill(op, SK_LITERACY))
        {
            return;
        }

        /* thats new: literacy for reading but a player need also the
         * right spellcasting spell. Reason: the exp goes then in that
         * skill. This makes scroll different from wands or potions.
         */
        if (!change_skill(op, (spells[scroll_spell].type == SPELL_TYPE_PRIEST ? SK_DIVINE_PRAYERS : SK_WIZARDRY_SPELLS)))
        {
            return;
        }

        // scrolls without delay can spam kill(very bad for pvp)
        if (!check_skill_action_time(op, op->chosen_skill))
        {
            return;
        }
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0, NULL))
        return;

    if (cast_spell(op, tmp, op->facing ? op->facing : 4, scroll_spell, 0, spellScroll, NULL))
    {
        ndi(NDI_WHITE, 0, op, "The scroll of %s turns to dust.", spells[tmp->stats.sp].name);

        // scrolls without delay can spam kill(very bad for pvp)
        float ticks = (float)(spells[tmp->stats.sp].time) * RANGED_DELAY_TIME;
        set_action_time(op, ticks);

        tmp = decrease_ob_nr(tmp, 1); // tmp goes NULL on last scroll
        // Auto-identify remaining scrolls if the read scroll successfully revealed new traits
        if (tmp && !QUERY_FLAG(tmp, FLAG_IDENTIFIED) && !QUERY_FLAG(tmp, FLAG_UNIDENTIFIABLE))
        {
            if (THING_IDENTIFY(tmp))
            {
                // Protocol 11.0 requires full sync (INS) on newly identified item states
                OBJECT_UPDATE_INS(tmp);
            }
        }
    }
}

/* op opens treasure chest tmp */
static void ApplyTreasure(object_t *op, object_t *tmp)
{
    object_t   *treas;
    tag_t       tmp_tag = tmp->count,
                op_tag = op->count;

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0, NULL))
        return;
    /*  Nice side effect of new treasure creation method is that the treasure
        for the chest is done when the chest is created, and put into the chest
        inventory.  So that when the chest burns up, the items still exist.  Also
        prevents people fromt moving chests to more difficult maps to get better
        treasure
    */

    if (tmp->randomitems)
    {
        create_treasure_list(tmp->randomitems, tmp, 0, op->map->difficulty, ART_CHANCE_UNSET, 0);
    }

    treas = tmp->inv;

    if (tmp->map)
        play_sound_map(MSP_KNOWN(tmp), SOUND_OPEN_CONTAINER, SOUND_NORMAL);

    if (tmp->msg) /* msg like "the chest crumbles to dust" */
        ndi(NDI_UNIQUE, 0, op, "%s", tmp->msg);
    if (treas == NULL)
    {
        ndi(NDI_UNIQUE, 0, op, "The chest was empty.");
        decrease_ob_nr(tmp, 1);
        return;
    }
    do
    {
        remove_ob(treas);
        move_check_off(treas, NULL, MOVE_FLAG_VANISHED);
        ndi(NDI_UNIQUE, 0, op, "You find %s in the chest.",
            QUERY_SHORT_NAME(treas, op));
        treas->x = op->x,treas->y = op->y;
        treas = insert_ob_in_map(treas, op->map, op, 0);

        if (treas && treas->type == RUNE)
            spring_trap(treas, op);

        if (!OBJECT_VALID(op, op_tag) || !OBJECT_VALID(tmp, tmp_tag))
            break;
    }
    while ((treas = tmp->inv) != NULL);

    if (OBJECT_VALID(tmp, tmp_tag) && tmp->inv == NULL)
        decrease_ob_nr(tmp, 1);

#if 0
    /* Can't rely on insert_ob_in_map to do any restacking,
     * so lets disable this.
     */
    if ( ! QUERY_FLAG(op, FLAG_REMOVED)) {
      /* Done to re-stack map with player on top? */
      SET_FLAG (op, FLAG_NO_APPLY);
      remove_ob (op);
      move_check_off (op, NULL, MOVE_FLAG_VANISHED);
      insert_ob_in_map (op, op->map, NULL,0);
      CLEAR_FLAG (op, FLAG_NO_APPLY);
    }
#endif
}

/* NOTE: For B4 we removed the old food system. Foods are now a regeneration
 * force over time, like you quaff a potion or cast a spell and the healing/reg
 * effects comes in ticks for x seconds. */
static void ApplyFood(object_t *who, object_t *what)
{
    object_t *force;

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
    {
        return;
    }

    /* new food code for beta 4... food will now always work as force.
     * We want 2 things:
     * first, a regeneration every x ticks of hp and/or sp/grace.
     * second, AFTER the food is eaten we will perhaps install the food
     * as a buf force.
     * For that we copy the arch and do a type transmission to create
     * a force from sub type food. We search the player inventory,
     * removing every old food force and kick this new one in.
     * If the food is also a buf force, then we insert the food in the force
     * inventory and when the reg force is done, the buf is invoked.
     * This is a kind "after we have eaten the food complete, we get a STR+5
     * for 5 min".
     */

    force = get_archetype("force");
    if (!force)
    {
        LOG(llevBug, "ApplyFood: can't create force object!?\n");
        return;
    }

    force->type = TYPE_FOOD_FORCE;
    SET_FLAG(force, FLAG_IS_USED_UP); /* or it will auto destroyed with first tick */
    SET_FLAG(force, FLAG_NO_SAVE);
    force->stats.food += what->last_eat + 1; /* how long this force will stay */
    force->last_eat = what->last_eat + 1;    /* we need that to know the base time */
    if (force->stats.food <= 0)
        force->stats.food = 1;
    force->stats.hp = what->stats.hp;
    force->stats.sp = what->stats.sp;
    force->stats.grace = what->stats.grace;
    force->speed = 0.125f;

    // could be interesting to allow buff food here
    // but this would need a rework of the force to keep the buff infos in
    // and when rest is fully done, the buff need to be added

    /* applying the food will put as in "rest mode" - but instead of rest regeneration we
     * will just eat... But eat will get interrupted when hit and such like normal rest too!
     * So, no eating in combat... perhaps a single tick will come in but on the price of a wasted food
     */

    CONTR(who)->food_status = -1000;
    CONTR(who)->rest_mode = 1;

    SET_FLAG(force, FLAG_APPLIED);
    SET_FLAG(who, FLAG_EATING);
    SET_FLAG(force, FLAG_NO_FIX_OBJECT); // no need to call a FIX_PLAYER when inserting force
    force = insert_ob_in_ob(force, who);
    CLEAR_FLAG(force, FLAG_NO_FIX_OBJECT);

    ndi(NDI_UNIQUE| NDI_NAVY, 0, who, "You start consuming %s",
        QUERY_SHORT_NAME(what, who));

    decrease_ob_nr(what, 1); // fix_player_weight
}

// who is player/npc, what is poisoned food(booze)
static void ApplyPoison(object_t *who, object_t *what)
{
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        return;

    if (who->type == PLAYER)
    {
        play_sound_player_only(CONTR(who), SOUND_DRINK_POISON, SOUND_NORMAL, 0, 0);
        ndi(NDI_UNIQUE, 0, who, "Yech!  That tasted poisonous!");
    }

    sint32 base_dam = what->stats.dam;

    // do the level scaling now here
    // this sends a clean dam value to damage_ob and we don't need addionally type checks and different handling of poison sources later
    if (base_dam > 0)
    {
        sint32 scaled_dam = base_dam;
        sint8 level_scale = what->level / 4;
        if (level_scale > 0)
        {
            scaled_dam += scaled_dam * level_scale;
        }

        LOG(llevDebug, "ApplyPoison : Attack %s with scaled %d damage (base %d, lvl %d)\n",
            who->name, scaled_dam, base_dam, what->level);

        damage_ob(who, scaled_dam, what);
    }

    decrease_ob_nr(what, 1);
    // I think damage_ob will call a fix_player and decrease_ob_nr will call a fix_player_weight behind
}

static void ApplySavebed(player_t *pl, object_t *bed)
{
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, bed, pl->ob, NULL, NULL, 0, 0, 0, NULL))
    {
        return;
    }

    MAP_SET_PLAYER_BED_INFO_CURRENT(pl);
    ndi(NDI_UNIQUE, 0, pl->ob, "In future you will respawn here.");
}

int apply_object_monster(object_t *who, object_t *what, int aflag)
{
    // if we want call this from unsave places, we need to validate parameters
    // then also check if who is not a player
    // type player need target apply_object
    // atm it's only called from apply_object
    // todo also catch/test non monsters situations

    what = (what->head) ? what->head : what; // redirect what to what->head if we have one

    /* who is flying and applying what not in inventory. */
    if (!what->env &&
        (IS_AIRBORNE(who) &&
         (!IS_AIRBORNE(what) ||
          !QUERY_FLAG(what, FLAG_FLY_ON))))
    {
        return 0;
    }

    if (QUERY_FLAG(what, FLAG_PLAYER_ONLY) ||
        QUERY_FLAG(what, FLAG_UNPAID) ||
        egoitem_check(who, what, -1) > 0 ||
        what->item_level > who->level)
    {
        return 0;
    }

    // this is great, we have this nice split and then we jmp again in shared player/monster code
    // also not sure, if scripters want monsters triggering their plugin events?
    // atm we have no event check here
    switch (what->type)
    {
        case CF_HANDLE:
            play_sound_map(MSP_KNOWN(who), SOUND_TURN_HANDLE, SOUND_NORMAL);
            what->weight_limit = what->weight_limit ? 0 : 1;
            SET_ANIMATION(what, ((NUM_ANIMATIONS(what) / NUM_FACINGS(what)) * what->direction) + what->weight_limit);
            OBJECT_UPDATE_UPD(what, UPD_ANIM);
            signal_connection(what, who, who, what->map);
            return 1;

        case TRIGGER:
            if (check_trigger(what, who, who))
            {
                // play sound for close players
                play_sound_map(MSP_KNOWN(what), SOUND_TURN_HANDLE, SOUND_NORMAL);
                return 1; // monster succeed
            }
            return 0; // monster failed

        case SCROLL:
            ApplyScroll(who, what);  // todo clean this more and test this for monsters
            return 1;

        // makes no sense atm, ApplyPotion is player code
        /*case POTION:
            ApplyPotion(who, what);
            return 1;*/

        case TYPE_LIGHT_APPLY:
            apply_light_monster(who, what);
            return 1;

        // thats great all this type checks to call apply_equipment where we need to do all this type checks again
        // perhaps its better to fuse apply_object_monster and apply_equipment_monster?

        // case TYPE_ITEM: for players this is normaly a shared slot with TYPE_LIGHT_APPLY
        // monsters redirect their TYPE_LIGHT_APPLY to apply_light_on_map
        // there was no extra handling for TYPE_LIGHT_APPLY in monster inv
        // also we are still in monster logic, monster atm don't apply equipment in their inv
        // if someone writes an ai applying and unapplying equipment, he must also think about how he wants handle this
        case WEAPON:
        case ARMOUR:
        case BOOTS:
        case GLOVES:
        case AMULET:
        case GIRDLE:
        case BRACERS:
        case SHIELD:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case RING:
        case CLOAK:
        case WAND:
        case ROD:
        case HORN:
        case BOW:
        case ARROW:
            if (what->env != who)
            {
                return 0;
            }
            apply_equipment(who, what, aflag);
            return 1;
    }
    return 0;
}


/* who is the object that is causing object to be applied, what is the object being applied.
 *
 * aflag is special (always apply/unapply) flags.  Nothing is done with
 * them in this function - they are passed to apply_equipment(). */

// we have 2 calls, both with aflag 0
// we can directly call apply_equipment also with aflag 0 from here
// todo remove this parameter here and from the 2 callers

// this is called from cs_cmd_apply in commands.c
// and we get a redirected examine sign here
// both calls don't check return code
// I reduced the return codes to: 0 = no success, 1 = success

// calling and skiping plugin_trigger_object_event is "great" concept
// so far the return code is 0 on errors and !0 on success
// sadly this 0 didn't inform if event_object is not set or there was a bug in the chain, or plugin event decided to skip the handle
// if the return is 0 we MUST continue our own logic, indepenent what happend before
// and if the return is !0 we can't say on one place "oh let this pass" and say on other place "skip the handle".
// also we have places in code where the return code of event_object is complety not handled
// for apply_object I use this rule: 0 is continue, 1 is stop behind the call
// if an event wants to take over, its also responsible for fix_player/stand_up/client updating, removing useables?
// todo this need for sure a rethinking

int apply_object(object_t *who, object_t *what, int aflag)
{
    if (who->type != PLAYER)
        return apply_object_monster(who, what, aflag);

    player_t *pl = CONTR(who);
    if (!pl)
    {
        // todo this is normally a fatal error, but we really should check this one and only at the places,
        // where we manipulate pl->ob or ob->custom_attrset pointers
        return 0;
    }

    what = (what->head) ? what->head : what; // redirect what to what->head if we have one

    /* who is flying and applying what not in inventory. */
    if (!what->env &&
        (IS_AIRBORNE(who) &&
         (!IS_AIRBORNE(what) ||
          !QUERY_FLAG(what, FLAG_FLY_ON))))
    {
        ndi(NDI_UNIQUE, 0, who, "But you are floating high above the ground!");
        return 0;
    }

    if (what->item_level)
    {
        int tmp_lev = (what->item_skill) ? pl->skillgroup_ptr[what->item_skill-1]->level : who->level;

        if (what->item_level > tmp_lev)
        {
            ndi(NDI_UNIQUE, 0, who, "The item level is too high for you to apply!");
            return 0;
        }
    }

    // don't allow apply unpaid or wrong ego
    // we have the ego check for equimepment redundant -> see apply_equipment
    if (!QUERY_FLAG(what, FLAG_APPLIED))
    {
        if (QUERY_FLAG(what, FLAG_UNPAID))
        {
            ndi(NDI_UNIQUE, 0, who, "You should pay for it first.");
            return 0;
        }
        else if (egoitem_check(who, what, -1) != 0)
        {
            ndi(NDI_UNIQUE, 0, who, "This item is not bound to your ego.");
            return 0;
        }
    }

    switch (what->type)
    {
        case HOLY_ALTAR:
            // I put plugin before devine prayer skill check
            // so plugins can build other altars
            // also this devine prayer check, should be done deeper in pray_at_altar logic
            // there we can react to different altar types (gods)
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                if (change_skill(who, SK_DIVINE_PRAYERS))
                {
                    ndi(NDI_UNIQUE, 0, who, "You touch the %s.", QUERY_SHORT_NAME(what, who));
                    // pray_at_altar should call a fix_player itself if necessary
                    pray_at_altar(who, what);
                }
                else
                {
                    ndi(NDI_UNIQUE, 0, who, "You touch the %s. Nothing happens.", QUERY_SHORT_NAME(what, who));
                }
            }
            break;

        case CF_HANDLE:
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                ndi(NDI_UNIQUE, 0, who, "You turn the handle.");
                play_sound_map(MSP_KNOWN(who), SOUND_TURN_HANDLE, SOUND_NORMAL);
                what->weight_limit = what->weight_limit ? 0 : 1;
                SET_ANIMATION(what, ((NUM_ANIMATIONS(what) / NUM_FACINGS(what)) * what->direction) + what->weight_limit);
                OBJECT_UPDATE_UPD(what, UPD_ANIM);
                signal_connection(what, who, who, what->map);
            }
            break;

        case TRIGGER:
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                if (check_trigger(what, who, who))
                {
                    ndi(NDI_UNIQUE, 0, who, "You turn the handle.");
                    play_sound_map(MSP_KNOWN(what), SOUND_TURN_HANDLE, SOUND_NORMAL);
                }
                else
                {
                    ndi(NDI_UNIQUE, 0, who, "The handle doesn't move.");
                }
            }
            break;

        case EXIT:
            if (QUERY_FLAG(who, FLAG_PARALYZED))
            {
                ndi(NDI_UNIQUE, 0, who, "You try to use the %s, but are unable to move your legs.", what->name);
                return 0;
            }

            // apply an exit is for sure a kind of move, so stop restmode and standup
            if (pl->rest_sitting)
                pl->rest_sitting = pl->rest_mode = 0;

            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                enter_map_by_exit(who, what);
            }
            break;

        case SIGN:
            ApplySign(who, what);
            break;

        case BOOK:
            ApplyBook(who, what);
            // allow players to read books when sitting
            break;

        case SPELLBOOK:
            ApplySpellbook(who, what); // atm we don't have spell books
            // read comments for potions and scrolls
            break;

        case SCROLL:
            ApplyScroll(who, what);
            // fixplayer needed ? and stand up on attack scrolls?
            // this could be more improved. attack scrolls or id scrolls dont need a player fix.
            // scrolls targeting players could need player fix, depends on spell
            break;

        case POTION:
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                ApplyPotion(who, what);
            }
            break;

        case TYPE_LIGHT_REFILL:
            ApplyLightRefill(who, what);
            // stand up, fix?
            break;

        case CONTAINER:
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
                ApplyContainer(who, what);
            break;


        case TREASURE:
            ApplyTreasure(who, what);
            // default behavior should be not to trigger always a fixplayer,
            // if a trap kicks in, the trap logic inserts the trap effect for example poison force and that kicks the fixplayer in insert_ob_in_ob
            break;

        case TYPE_LIGHT_APPLY:
            if (what->env == NULL)
            {
                apply_light_on_map(who, what);
                break;
            }
            // let's use the light toogle code from fixplayer
            // fall through
        case TYPE_ITEM:
        case WEAPON:
        case ARMOUR:
        case BOOTS:
        case GLOVES:
        case AMULET:
        case GIRDLE:
        case BRACERS:
        case SHIELD:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case RING:
        case CLOAK:
        case WAND:
        case ROD:
        case HORN:
        case BOW:
        case ARROW:
            if (what->env != who)
            {
                ndi(NDI_UNIQUE, 0, who, "You must get it first!"); // msg?
                return 0;
            }
            apply_equipment(who, what, aflag);
            break;

        case TYPE_SKILL:
            if (what->env != who)
            {
                ndi(NDI_UNIQUE, 0, who, "This skill is not yours.", QUERY_SHORT_NAME(what, who));
                LOG(llevInfo, "INFO:: %s:apply_object(): %s : skill %s not directly in who!\n", __FILE__, STRING_OBJ_NAME(who), STRING_OBJ_NAME(what));
                return 0;
            }

            if (QUERY_FLAG(what, FLAG_APPLIED))
            {
                CLEAR_FLAG(what, FLAG_APPLIED);
                who->chosen_skill = NULL;
            }
            else
            {
                SET_FLAG(what, FLAG_APPLIED);
                who->chosen_skill = what;

                /* At least one of these lines is unnecessary: confirmation or
                 * just spam? I vote to get rid of the ndi() -- send_ready_skill() uses less
                 * resources and allows the client more control. */
                ndi(NDI_UNIQUE, 0, who, "You ready the skill ~%s~.", STRING_OBJ_NAME(what));
                send_ready_skill(pl, what->name);
            }

            OBJECT_UPDATE_UPD(what, UPD_FLAGS);
            // apply skills without standup ? why not, we don't use it, we only ready it
            break;

        case DRINK:
        case FOOD:
            ApplyFood(who, what);
            // eating and resting same time works
            // so far it has a small sideeffect, that unprocessed rest timer freezed till food timer is finished
            // we could add a logic to the food timer process to also silently process rest mode timer
            // and inform the player non silently that they are now reached full restmode also when eating
            break;

        case POISON:
            ApplyPoison(who, what);
            // why stand up here?
            break;

        case HOMESTONE:
            ApplyHomestone(who, what);
            // no need to call a fixplayer on teleport, also why standup?
            break;

        case SAVEBED:
            ApplySavebed(pl, what);
            // if a player wants, he can sit the whole day on his savebed an apply it without stand up and fix_player
            break;

        case POWER_CRYSTAL:
            /* TODO: plugin events */
            ApplyPowerCrystal(who, what);
            // allow players playing the whole day with their power crystal in restmode and without FIX_PLAYER
            // we only transfer mana between crystal and player
            break;

        case ANVIL:
            ApplyAnvil(who, what);
            // atm applying anvil in rest mode is allowed, no fix needed except the weight decrease of the nugget
            break;

        default: /* Now we can put scripts even on NON-applyable items */
            if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            {
                ndi(NDI_UNIQUE, 0, who, "You don't know how to apply %s.", QUERY_SHORT_NAME(what, who));
                return 0;
            }
            break;
    }

    return 1; // ! all places want return 0, need to return 0 for their own

    // copy paste syntax if needed
    // if (pl->rest_sitting) pl->rest_sitting = pl->rest_mode = 0;
}

// split from apply_equipment for non players
// I am not sure, if this code is still triggered and if it would work correctly
// but at least we can focus on players in apply_equipment
int apply_equipment_monster(object_t *who, object_t *what, int aflags)
{
    if (QUERY_FLAG(what, FLAG_APPLIED))
    {

// unapply

        if ((aflags & AP_BASIC_FLAGS) == AP_APPLY) // outer call is a strict apply order
        {
            // someone wants us to AP_APPLY and applied item?
            LOG(llevInfo, "Info:: %s:apply_equipment()_no_player: %s : call with AP_APPLY on applied item %s!\n",
                __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
            return 0;
        }

        if (!(aflags & AP_IGNORE_CURSE) && (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED)))
            return 1; // can't unapply because cursed/damned

        /* This is actually an (UN)APPLY event. Scripters should check the applied flag */
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
            return 1; // if event wants us to stop here, we do

        switch (what->type)
        {
            case WEAPON:
            case ARMOUR:
            case HELMET:
            case SHOULDER:
            case LEGS:
            case SHIELD:
            case RING:
            case BOOTS:
            case GLOVES:
            case AMULET:
            case CLOAK:
                break;

            case ARROW:
                if (what->subtype < SUBTYPE_MISSILE_THROW) // ammunition need no FLAG_READY_BOW
                    break;
                // fall through
            case BOW:
            case WAND:
            case ROD:
            case HORN:
                CLEAR_FLAG(who, FLAG_READY_BOW);
                break;
        }

        // unapply item_condition == 0 or item_condition > 0 both are handled same way here
        // normally players drop their weapon to floor, if they go item_condition 0, I am not sure how this is handled for non players

        CLEAR_FLAG(what, FLAG_APPLIED);

        if (QUERY_FLAG(who, FLAG_CAN_STACK))
        {
            SET_FLAG(what, FLAG_NO_FIX_OBJECT);
            merge_ob(what, NULL);
            CLEAR_FLAG(what, FLAG_NO_FIX_OBJECT);
        }

        FIX_MONSTER(who, "apply_equipment_player unapply");
        return 0; // unapply handling is finished
    }

// special case unapplied handling, when item is non applied but caller wants AP_UNAPPLY

    if ((aflags & AP_BASIC_FLAGS) == AP_UNAPPLY) // outer call is a strict unapply order
    {
        // someone wants us to AP_UNAPPLY and unapplied item?
        LOG(llevInfo, "INFO:: %s:apply_equipment_player(): call with AP_UNAPPLY on unapplied item %s for player!\n",
            __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
        return 0;
    }

// apply

    if (egoitem_check(who, what, -1) != 0)
        return 1; // this is wrong ego, or need to egobind first

    if (what->item_condition == 0) // don't allow to apply broken stuff
        return 1;

    switch (what->type)
    {
        /*case AMULET:
        case RING:
            // I added this check, but I am not sure, if our objects have this flag set
            if (!QUERY_FLAG(who, FLAG_USE_RING))
                return 1;
            break;*/

        case ROD:
        case HORN:
            if (who->chosen_skill->level < what->level)
                return 1;
            // fall through
        case WAND:
        case ARROW:
        case BOW:
            if (!check_skill_to_apply(who, what))
                return 1;
            break;

        case WEAPON:
            if (!QUERY_FLAG(who, FLAG_USE_WEAPON))
                return 1;

            if (!check_skill_to_apply(who, what))
                return 1;

            // I deactivate this named/levelflag based ego system -> see apply_equipment()
            /* if (what->level && (strncmp(what->name, who->name, strlen(who->name))))
                  return 1; */
            break;

        case SHIELD:
        case ARMOUR:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case BOOTS:
        case GLOVES:
        case GIRDLE:
        case BRACERS:
        case CLOAK:
            if (!QUERY_FLAG(who, FLAG_USE_ARMOUR))
                return 1;
            break;
    }

    // I keep this "nice" code, but remember we are here in a monster split
    // some types share the PLAYER_EQUIP_BOW slot, ammo is excluded because it goes on PLAYER_EQUIP_AMUN
    // also monsters have not such slots, with this code they share the logics for this shared slot,
    // and for only 2 rings and for only one type of equipable gear
    int bow_slot_needed = (what->type == HORN ||
        what->type == ROD ||
        what->type == WAND ||
        what->type == BOW ||
        (what->type == ARROW &&
         what->subtype >= SUBTYPE_MISSILE_THROW)) ? 1 : 0;

    int rings = 0; // to count rings
    object_t *tmp, *next;
    FOREACH_OBJECT_IN_OBJECT(tmp, who, next)
    {
        if (QUERY_FLAG(tmp, FLAG_APPLIED)) // && tmp != what) // unnecessary check, because what is for sure unapplied when coming here
        {
            // logic for rings: allow one, remove all others, so new ring can be applied
            if (bow_slot_needed == 1) // special slot cross check
            {
                if (tmp->type == HORN ||
                    tmp->type == ROD ||
                    tmp->type == WAND ||
                    tmp->type == BOW ||
                    (tmp->type == ARROW && tmp->subtype >= SUBTYPE_MISSILE_THROW))
                {
                    if (apply_equipment_monster(who, tmp, AP_UNAPPLY) == 1)
                        return 1;
                }
                continue;
            } // bow_slot_needed == 0
            if (tmp->type == what->type && // type check
                (tmp->type != ARROW || tmp->subtype < SUBTYPE_MISSILE_THROW) && // special check for ammunition
                (tmp->type != RING || rings++ > 1)) // skip one ring
            {
                if (apply_equipment_monster(who, tmp, AP_UNAPPLY) == 1)
                    return 1;
            }
        }
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        return 1; // if event wants us to stop here, we do

    // allow to apply only nrof 1 as equipment, except ammo, split the rest to tmp, we reinsert this rest later
    // it's not the cleanest logic, because the split will move to first position in directory
    // we also don't catch any split errors here, in this situation could be who applies nrof > 1 equipment
    if (what->nrof > 1 && what->type != ARROW)
        tmp = get_split_ob(what, what->nrof - 1);
        if (tmp != NULL)
        {
             tmp = insert_ob_in_ob(tmp, who);
        }

    switch (what->type)
    {
        case WEAPON:
        case SHIELD:
        case ARMOUR:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case BOOTS:
        case GLOVES:
        case GIRDLE:
        case BRACERS:
        case CLOAK:
        case RING:
        case AMULET:
            break;
        case ARROW:
            if (what->subtype < SUBTYPE_MISSILE_THROW) // ammunition need no FLAG_READY_BOW
                break;
            // fall through
        case BOW:
        case WAND:
        case ROD:
        case HORN:
            SET_FLAG(who, FLAG_READY_BOW);
            break;
    }

    SET_FLAG(what, FLAG_APPLIED);

    FIX_MONSTER(who, "apply_equipment_player");
    return 0;
}

/* who is the object using the object.
 * what is the object they are using.
 * aflags is special flags (0 - normal/toggle, AP_APPLY=always apply,
 * AP_UNAPPLY=always unapply).
 *
 * Optional flags:
 *   AP_IGNORE_CURSE: unapply cursed items
 *
 * Usage example:  apply_equipment (who, what, AP_UNAPPLY | AP_IGNORE_CURSE)
 *
 * apply_equipment() doesn't check for unpaid items. */

// from define.h
// Basic flags, always use one of these
// AP_NULL          0 standart apply toogle mode
// AP_APPLY         1 only apply
// AP_UNAPPLY       2 only unapply
// AP_BASIC_FLAGS  15 used internal as mask to extract the basic flag
// Optional flags, for bitwise or with a basic flag
// AP_IGNORE_CURSE 32 ignore curse/damned
// AP_QUIET        64 silence player ndi message

// this is still jump in, also for non players, but has split call to apply_equipment_monster
// ai_bow_attack_enemy in monster_behaviours.c is also calling us
// ThingCanDiscard and ThingCanPickUp in item.c are also calling us to unapply items when moved
// we also have recursiv calls to unapply previous items of same type/slot

// it makes no sense to silence apply/unapply ndi here, when other places print their ndi without checking AP_QUIET
// I remove the AP_QUIET checks
// this function returns the non boolean logic, 0 is success, 1 is error
// todo perhaps make it boolean logic return?

// new logic using player equipment pointers is also problematic,
// unclean code unapplying/applying items without care about these pointers could lead to illegal pointers
// so we need to make sure, to call a FIXPLAYER or call a fix_player_equipment_pointers or set/null the pointer manuelly
// but it was commented here as a todo to use shortcuts.
// so we need to catch all the on the fly apply/unapply handling in relation to types using player slots, missing pointer fixes

int apply_equipment(object_t *who, object_t *what, int aflags)
{
    player_t *pl;
    object_t *tmp, *next;
    int num;

    if (!who)
    {
        LOG(llevBug, "BUG:: %s:apply_equipment(): who is NULL!\n", __FILE__);
        return 1;
    }

    if (!what)
    {
        LOG(llevBug, "BUG:: %s:apply_equipment(): %s : what is NULL!\n", __FILE__, STRING_OBJ_NAME(who));
        return 1;
    }

    /*
     * Safety Guard: Containers must never be processed by apply_equipment().
     * They have their own dedicated lifecycle via ApplyContainer() and container_link/unlink.
     */
    if (what->type == CONTAINER)
    {
        LOG(llevBug, "BUG: apply_equipment() called for CONTAINER <%s> by <%s>! (aflag=%d)\n",
            STRING_OBJ_NAME(what), STRING_OBJ_NAME(who), aflags);
        return 1;
    }

    if (what->env != who) // we can only apply equipment directly in who, we should catch this also before we call apply_equipment
    {
        LOG(llevInfo, "INFO:: %s:apply_equipment(): %s : what %s not directly in who!\n", __FILE__, STRING_OBJ_NAME(who), STRING_OBJ_NAME(what));
        return 1;
    }

    if (who->type != PLAYER)
        return apply_equipment_monster(who, what, aflags);

    // we can focus from here on players
    // we should really catch this ONE AND ONLY at the places manipulating pl->ob and ob->custom_attrset
    // a who->type player without who->ob is always invalid
    if (!(pl = CONTR(who)))
    {
        LOG(llevError, "ERROR:: %s:apply_equipment(): %s :  who is player but has no player_t object!\n", __FILE__, STRING_OBJ_NAME(who));
        return 1;
    }

    if (QUERY_FLAG(what, FLAG_APPLIED)) // applied item?
    {

// unapply handling

        if ((aflags & AP_BASIC_FLAGS) == AP_APPLY)  // outer call is a strict apply order
        {
            // someone wants us to AP_APPLY and applied item?
            // let's validate this messed up call
            if (find_equipment_pointer_number_by_type(what) >= 0 && // item normally needs a slot?
                find_equipment_pointer_number_by_object(pl, what) < 0) // but is not assigned to a slot?
            {
                LOG(llevBug, "BUG:: %s:apply_equipment(): %s : call with AP_APPLY on applied item %s with no player equipment pointer!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
                fix_player_equipment_pointers(pl); // try to clean this
            }
            else
            {
                LOG(llevInfo, "Info:: %s:apply_equipment(): %s : call with AP_APPLY on applied item %s!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
            }

            // inform the outer caller his order "is done", we have logged this unclean situation
            return 0;
        }

        if (!(aflags & AP_IGNORE_CURSE) && (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED)))
        {
            ndi(NDI_UNIQUE, 0, who, "No matter how hard you try, you just can't remove it!");
            return 1; // can't unapply because cursed/damned
        }

        int num = find_equipment_pointer_number_by_object(pl, what);

        if (num == PLAYER_EQUIP_BOW && !(aflags & AP_IGNORE_CURSE))
        {
            object_t *ammo = pl->equipment[PLAYER_EQUIP_AMUN];
            if (ammo && (QUERY_FLAG(ammo, FLAG_CURSED) || QUERY_FLAG(ammo, FLAG_DAMNED)))
            {
                ndi(NDI_UNIQUE, 0, who, "The cursed ammunition holds your weapon in a tight grip!");
                return 1;
            }
        }

        /* This is actually an (UN)APPLY event. Scripters should check the applied flag */
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        {
             // if event wants us to stop here, we do
             // but we better check, ...
             if (!QUERY_FLAG(what, FLAG_APPLIED))
             {
                 if (num >= 0 && pl->equipment[num] != NULL)
                 {
                     LOG(llevInfo, "Info:: %s:apply_equipment(): %s : event unapplied %s without cleanup pl->equipment pointer!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
                     pl->equipment[num] = NULL;
                 }
                 OBJECT_UPDATE_UPD(what, UPD_FLAGS);
             }
             return 0;
        }

        // I changed the ndi logic, so all condition 0 equip is catched here
        if (what->item_condition == 0)
        {
            ndi(NDI_UNIQUE, 0, who, "%s is broken!", query_name(what, who, ARTICLE_DEFINITE, 0));
        }
        else
        {
            switch (what->type)
            {
                case WEAPON:
                    ndi(NDI_UNIQUE, 0, who, "You no longer wield %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    break;

                case ARMOUR:
                case HELMET:
                case SHOULDER:
                case LEGS:
                case SHIELD:
                case RING:
                case BOOTS:
                case GLOVES:
                case AMULET:
                case CLOAK:
                    ndi(NDI_UNIQUE, 0, who, "You take off %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    break;

                case ARROW:
                case BOW:
                case WAND:
                case ROD:
                case HORN:
                    ndi(NDI_UNIQUE, 0, who, "You unready %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    break;

                case TYPE_LIGHT_APPLY:
                    if (what->glow_radius)
                    {
                        turn_off_light(what); // turn of light is setting glow_radius
                        ndi(NDI_UNIQUE, 0, who, "You extinguish %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                        break;
                    }
                    // for burned out lamps, still on slot we fall through to TYPE_ITEM text
                    // fall through
                case TYPE_ITEM:
                    ndi(NDI_UNIQUE, 0, who, "You unapply %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    break;

                default:
                    ndi(NDI_UNIQUE, 0, who, "You unapply %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    break;
            }
        }

        if (num >= 0)
            pl->equipment[num] = NULL;

        if (num == PLAYER_EQUIP_BOW)
        {
            object_t *ammo = pl->equipment[PLAYER_EQUIP_AMUN];
            if (ammo)
            {
                apply_equipment(who, ammo, AP_UNAPPLY | (aflags & AP_IGNORE_CURSE));
            }
        }

        CLEAR_FLAG(what, FLAG_APPLIED); // need to be before FIX_PLAYER call and also before merge_ob
        // merge is remerging an unapplied stackable to a possible matching stack
        // so player carry should not change and this means no need to call a fix_player_weight
        // also we are calling a FIX_PLAYER behind
        SET_FLAG(what, FLAG_NO_FIX_OBJECT);
        merge_ob(what, NULL);
        CLEAR_FLAG(what, FLAG_NO_FIX_OBJECT);
        OBJECT_UPDATE_UPD(what, UPD_FLAGS);

        // we need a FIX_PLAYER here to show the player their status changes
        // old change_abil code had an included fix_player call, now this change_abil code is included in fix_player
        // but outside call can set FLAG_NO_FIX_PLAYER, if this makes sense
        // for example when apply need a unapply call first, then we can ndi status changes in relation to both actions
        FIX_PLAYER(who, "apply_equipment - unapply");
        return 0; // unapply handling is finished
    }

// special case unapplied handling, when item is non applied but caller wants AP_UNAPPLY

    if ((aflags & AP_BASIC_FLAGS) == AP_UNAPPLY) // outer call is a strict unapply order
    {
        // someone wants us to AP_UNAPPLY and unapplied item?
        // let's validate this messed up call
        if (find_equipment_pointer_number_by_object(pl, what) >= 0) // non applied item is assigned to player equipment pointer?
        {
            LOG(llevBug, "BUG:: %s:apply_equipment(): call with AP_UNAPPLY on unapplied item with player equipment pointer for %s on item %s!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
            fix_player_equipment_pointers(pl); // try to clean this
        }
        else
        {
            LOG(llevInfo, "INFO:: %s:apply_equipment(): call with AP_UNAPPLY on unapplied item %s for player!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
        }

        // inform the outer caller his order "is done", we have logged this unclean situation
        return 0;
    }

// apply

    if (egoitem_check(who, what, -1) != 0)
        return 1; // this is wrong ego, or need to egobind first

    // don't allow to apply broken stuff, I expended this rule to ALL equipment slots/types
    if (what->item_condition == 0)
    {
        ndi(NDI_UNIQUE, 0, who, "%s is broken and can't be applied.",
            query_name(what, who, ARTICLE_DEFINITE, 0));
        return 1;
    }

    switch (what->type)
    {
        case ARROW:
            if (what->subtype < SUBTYPE_MISSILE_THROW) // ammunition
            {
                // don't allow wrong ammo subtypes
                if ((!pl->equipment[PLAYER_EQUIP_BOW] ||
                     pl->equipment[PLAYER_EQUIP_BOW]->type != BOW ||
                     pl->equipment[PLAYER_EQUIP_BOW]->subtype != what->subtype))
                {
                    ndi(NDI_UNIQUE, 0, who, "You can't use %s without applied range weapon!",
                        QUERY_SHORT_NAME(what, NULL));

                    return 1;
                }
            } // else its a throwing weapon
        // fall through
        case BOW:
        case WAND: // I put WAND here, wands don't need a skill level check *
            if (!check_skill_to_apply(who, what))
                return 1;
            break;

        case ROD:
        case HORN:
            // * and skill level check needs for sure a previous check if this skill can be applied
            // also to set the chosen_skill
            // this is a little unclean, players switch skills, also they don't can use an item because of to low level
            if (!check_skill_to_apply(who, what))
                return 1;

            if (who->chosen_skill->level < what->level)
            {
                ndi(NDI_UNIQUE, 0, who, "Your ~%s~ skill level is to low!",
                    STRING_OBJ_NAME(who->chosen_skill));
                return 1;
            }
            break;

        case WEAPON:
            if (!QUERY_FLAG(who, FLAG_USE_WEAPON))
            {
                ndi(NDI_UNIQUE, 0, who, "You can't use %s.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
                return 1;
            }

            if (!check_skill_to_apply(who, what))
                return 1;

            // don't allow 2hand weapons and polearms, if we wear a shield
            if (what->subtype >= WEAP_2H_IMPACT &&
            pl->equipment[PLAYER_EQUIP_SHIELD])
            {
                ndi(NDI_UNIQUE, 0, who, "You can't wield this weapon and a shield.");
                return 1;
            }

            // we have ego items, we don't need a second "named based" ego system, when weapon level is != 0
#if 0
            if (what->level && (strncmp(what->name, who->name, strlen(who->name))))
            {
                /* if the weapon does not have the name as the character, can't use it. */
                /*        (Ragnarok's sword attempted to be used by Foo: won't work) */
                // first time I see we use level for a weapon?
                // also to waste weapon->level for that? we could use weapon->level for weapons can level with exp
                // and ego such named item would lead to playername:playername:itemname
                ndi(NDI_UNIQUE, 0, who, "The weapon does not recognize you as its owner.");
                return 1;
            }
#endif
            break;

        case SHIELD:
            // don't allow a shield, if we wear a 2hand weapon or polearm
            if (pl->equipment[PLAYER_EQUIP_WEAPON1] &&
                pl->equipment[PLAYER_EQUIP_WEAPON1]->subtype >= WEAP_2H_IMPACT)
            {
                ndi(NDI_UNIQUE, 0, who, "You can't wield this shield and a weapon.");
                return 1;
            }
        // fall through
        case ARMOUR:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case BOOTS:
        case GLOVES:
        case GIRDLE:
        case BRACERS:
        case CLOAK:
            if (!QUERY_FLAG(who, FLAG_USE_ARMOUR))
            {
                ndi(NDI_UNIQUE, 0, who, "You can't use %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                return 1;
            }
            break;

        case TYPE_LIGHT_APPLY:
            // this is this special 3rd apply step for TYPE_LIGHT_APPLY
            // when "not" burned out and not glowing and (not permanent light or fuel exits) then we turn on instead of apply
            if (what->last_sp && !what->glow_radius && (!what->last_eat || what->stats.food))
            {
                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
                {
                    // if event wants us to stop here, we do
                    // but we better check, ...
                    // normally this is the "apply torch" phase only toogle on the torch in inv, without applying
                    // but who knows what scripters decide to do?
                    if (QUERY_FLAG(what, FLAG_APPLIED))
                    {
                        if (pl->equipment[PLAYER_EQUIP_ITEM] != what)
                        {
                            LOG(llevInfo, "Info:: %s:apply_equipment(): %s : event applied %s without setting pl->equipment pointer!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
                            pl->equipment[PLAYER_EQUIP_ITEM] = what;

                        }
                        OBJECT_UPDATE_UPD(what, UPD_FLAGS);
                    }
                }
                else
                {
                    ndi(NDI_UNIQUE, 0, who, "You light %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    turn_on_light(what); // to update animations of what
                    // there is no change in map light with this apply step
                    // item is still unapplied, but should burn now(animation)
                }
                return 0;
            }
            // the real apply needs probably an unapply first, so handle this in next steps, like all the other items
         break;
    }

    // check first if our item, we want to apply is targeted by a player equipment pointer
    num = find_equipment_pointer_number_by_object(pl, what);
    if (num >= 0)
    {
        // log this and keep this slot
        LOG(llevBug, "BUG:: %s:apply_equipment(): %s : found equipment pointer on unapplied %s!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
        fix_player_equipment_pointers(pl); // this validates all pointers and clears for sure pl->equipment[num], because what is unapplied
    }

    // ring is extra logic, we need to try to be "compatible" to old logic
    // but also want no more search full inv here
    // we checked the bugged situation when what is assigned to a slot
    // now find a free slot, focus RRING (lower number) before LRING, like it was before
    // if both slots are blocked, we need to choose one
    // we could always take the first slot, like it was before
    // but then players always need to unapply rings first to change second ring slot
    // often players also unapply both rings first to be sure their new rings get be equipped
    // I try a new logic
    // we "shift" the rings. We remove LRING, we shift RRING to LRING and put our new ring on RRING
    // this way, players can switch 2 rings with 2 apply actions.
    // ...
    // this shift atm don't work, because fixplayer or fix_player_equipment_pointers are reseting pointers
    // and assign applied rings new by order in inventory
    // I don't want to mess up players inventory to make this logic working

    // setting this flag here, we can supress one call to fixplayer when unapplying the blocking item
    // this also gives a nice status change text in relation to a switch unapply/apply action
    // players can see the total relativ changes in player log
    SET_FLAG(who, FLAG_NO_FIX_PLAYER);
    // make sure we clean this flag later also on error returns
    if (what->type == RING)
    {
        if (pl->equipment[PLAYER_EQUIP_RRING] == NULL)
            num = PLAYER_EQUIP_RRING;
        else if (pl->equipment[PLAYER_EQUIP_LRING] == NULL)
            num = PLAYER_EQUIP_LRING;
        else
        {
            // try remove PLAYER_EQUIP_LRING
            if (apply_equipment(who, pl->equipment[PLAYER_EQUIP_LRING], AP_UNAPPLY) == 1) // error
            {
                // try remove PLAYER_EQUIP_RRING
                if (apply_equipment(who, pl->equipment[PLAYER_EQUIP_RRING], AP_UNAPPLY) == 1) // error
                {
                    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                    return 1; // both rings can't be unapplied
                }
                num = PLAYER_EQUIP_RRING; // success on removing PLAYER_EQUIP_RRING
            }
            else
            {
                 // success on removing PLAYER_EQUIP_LRING
                 // ignore curse on PLAYER_EQUIP_RRING, we don't want to remove it, we shift it to other slot
                 pl->equipment[PLAYER_EQUIP_LRING] = pl->equipment[PLAYER_EQUIP_RRING];
                 pl->equipment[PLAYER_EQUIP_RRING] = NULL;
                 num = PLAYER_EQUIP_RRING;
            }
        }
    }
    else
    {
        // if type has a player eqipment pointer(except rings), look if there is something to unapply
        num = find_equipment_pointer_number_by_type(what);
        if (num >= 0)
        {
            tmp = pl->equipment[num];
            if (tmp != NULL)
                if (apply_equipment(who, tmp, AP_UNAPPLY) == 1)
                {
                    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                    return 1; // item can't be unapplied
                }
        }
    }

    // so now we have the player equipment pointer num or -1
    if (num < 0) // has no slot
    {
        // to be compatible to old code, I allow to apply objects, we have no slots for
        LOG(llevInfo, "Info:: %s:apply_equipment(): player %s applying %s without slot!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
        // search for applied objects of this type and try to unapply them
        FOREACH_OBJECT_IN_OBJECT(tmp, who, next)
        {
            if (tmp->type == what->type)
            {
                if (QUERY_FLAG(tmp, FLAG_APPLIED)) // && tmp != what) no need for tmp!=what check, what is always unapplied here
                {
                    if (apply_equipment(who, tmp, AP_UNAPPLY) == 1)
                    {
                        CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                        return 1; // other object can't be unapplied
                    }
                    // we could break here or continue to unapply potencial double applied non slots
                }
            }
        }
    }

    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);

    // triggering an object event here, could lead to unclean item handling, where we unapply an old item first
    // only to hear from event, you can't use this weapon
    // on the other side doing this before all our checks, the scripter would need to check also everything in his script
    // perhaps a two phase event call could help here, one for a precheck if allowed and second for the action when applying it
    // so a kind of mode order, we can send to plugin_event_system, like init, execute, finalize

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
    {
        // if event wants us to stop here, we do
        // but we better check, ...
        if (QUERY_FLAG(what, FLAG_APPLIED))
        {
            if (num >= 0 && pl->equipment[num] != what)
            {
                LOG(llevInfo, "Info:: %s:apply_equipment(): %s : event applied %s without setting pl->equipment pointer!\n", __FILE__, STRING_OBJ_NAME(who),  STRING_OBJ_NAME(what));
                pl->equipment[num] = what;
            }
            OBJECT_UPDATE_UPD(what, UPD_FLAGS);
        }
        return 0;
    }

    // allow to apply only nrof 1 as equipment, except ammo, split the rest to tmp, we reinsert this rest later
    // the split will move to first position in directory
    // we don't catch any split errors here, in this situations could be, who applies nrof > 1 equipment

    if (what->nrof > 1 && what->type != ARROW)
    {
        tmp = get_split_ob(what, what->nrof - 1);
        if (tmp != NULL)
            tmp = insert_ob_in_ob(tmp, who);
    }

    switch (what->type)
    {
        case WEAPON:
            ndi(NDI_UNIQUE, 0, who, "You wield %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
            break;

        case SHIELD:
        case ARMOUR:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case BOOTS:
        case GLOVES:
        case GIRDLE:
        case BRACERS:
        case CLOAK:
        case RING:
        case AMULET:
            ndi(NDI_UNIQUE, 0, who, "You put on %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
            break;

        case WAND:
        case ROD:
        case HORN:
            // this was also on ARROW, but makes no sense for me to use known_spell for ammo, looks also very unclean
            // looks like this is simply an addionally flag, that players know the spell when applied or identified?
            pl->known_spell = (QUERY_FLAG(what, FLAG_BEEN_APPLIED) || QUERY_FLAG(what, FLAG_IDENTIFIED));
            // fall through
        case ARROW:
        case BOW:
            ndi(NDI_UNIQUE, 0, who, "You ready %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
            break;

        case TYPE_LIGHT_APPLY:
            if (what->glow_radius != 0) // todo whats with negative glow_radius items?
            {
                ndi(NDI_UNIQUE, 0, who, "You apply %s as your light source.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
                break;
            }
            // fall through
        case TYPE_ITEM:
            ndi(NDI_UNIQUE, 0, who, "You apply %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
            break;

        default:
            ndi(NDI_UNIQUE, 0, who, "You apply %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
            break;
    }
    SET_FLAG(what, FLAG_APPLIED);
    if (num >= 0)
        pl->equipment[num] = what;

    FIX_PLAYER(who , "apply_equipment - apply");

    // why is WAND excluded? some hint why this is done here, would be nice
    if (what->type != WAND)
        SET_FLAG(what, FLAG_BEEN_APPLIED);

    // curse player info and reveal curse on item
    if (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED))
    {
        ndi(NDI_UNIQUE, 0, who, "Oops, it feels deadly cold!");
        SET_FLAG(what, FLAG_KNOWN_CURSED);
    }

    OBJECT_UPDATE_UPD(what, UPD_FLAGS);
    return 0;
}

/* Refill lamps and all refill type light sources
 * The light source must be in the inventory of the player, then he must mark the
 * light source and apply the refill item (lamp oil for example). */
static void ApplyLightRefill(object_t *who, object_t *op)
{
    object_t *item;
    int tmp;

    item = find_marked_object(who);
    if (item == NULL)
    {
        ndi(NDI_UNIQUE, 0, who, "Mark a light source first you want refill.");
        return;
    }

    if (item->type != TYPE_LIGHT_APPLY ||
        !item->race || item->race != op->race)
    {
        ndi(NDI_UNIQUE, 0, who, "You can't refill %s with %s.",
            query_name(item, who, ARTICLE_DEFINITE, 0), QUERY_SHORT_NAME(op, who));
        return;
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0, NULL))
        return;

    /* ok, all is legal - now we refill the light source = settings item->food
     * = op-food. Then delete op or if its a stack, decrease nrof.
     * no idea about unidentified or cursed/damned effects for both items.
     */

    tmp = (int) item->stats.maxhp - item->stats.food;
    if (tmp == 0)
    {
        ndi(NDI_UNIQUE, 0, who, "%s is full and can't be refilled.",
            query_name(item, who, ARTICLE_DEFINITE, 0));
        return;
    }

    if (op->stats.food <= tmp)
    {
        item->stats.food += op->stats.food;
        ndi(NDI_UNIQUE, 0, who, "You refill %s with %d units from %s.",
            query_name(item, who, ARTICLE_DEFINITE, 0), op->stats.food, QUERY_SHORT_NAME(op, who));
        SET_FLAG(op, FLAG_NO_FIX_OBJECT);
        decrease_ob_nr(op, 1);
        CLEAR_FLAG(op, FLAG_NO_FIX_OBJECT);
    }
    else
    {
        object_t *filler;
        if (op->nrof > 1)
        {
            filler = get_split_ob(op, 1);
            filler->stats.food -= tmp;
            insert_ob_in_ob(filler, who);
        }
        else
        {
            filler = op;
            filler->stats.food -= tmp;
        }

        item->stats.food += tmp;
        ndi(NDI_UNIQUE, 0, who, "You refill %s with %d units from %s.",
            query_name(item, who, ARTICLE_DEFINITE, 0), tmp, QUERY_SHORT_NAME(filler, who));
    }

    // special situation when refilled object is applied (on slot, but not glowing), auto turn it on
    // without this, player would need triple apply to make it glowing on slot
    if (QUERY_FLAG(item, FLAG_APPLIED) && !item->glow_radius)
    {
        turn_on_light(item);
    }
    FIX_PLAYER(who ,"apply light refill"); // call a FULL fix_player?
}

// I temporary split out type LIGHT_SOURCE
void turn_on_light_source(object_t *op)
{
    // todo redundance
    op->glow_radius = (sint8)op->last_sp; // update before adjust_light_source call
    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;
    if (msp && op->glow_radius)
        adjust_light_source(msp, op->glow_radius);
}
// ...
void turn_off_light_source(object_t *op)
{
    // todo redundance
    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;
    if (msp && op->glow_radius)
        adjust_light_source(msp, -op->glow_radius);
    op->last_sp = op->glow_radius; // I am not sure if this is correct here? // <--- todo
    // why adjust last_sp with op->glow_radius?
    // makes only sense, if we would have light sources glimming out more and more
    // also there is no way back to start/max glow_radius without extra code, if we do this
    op->glow_radius = 0; // update/reset behind adjust_light_source call
}

void turn_on_light(object_t *op)
{
    // redirect this type
    if (op->type == LIGHT_SOURCE)
    {
        turn_on_light_source(op);
        return;
    }

    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;

    /* now we have a filled or permanent, extinguished light source
     * lets light it - BUT we still have light_radius not active
     * when we not drop or apply the source. */

    object_t *tmp;
    if (op->nrof > 1)
    {
        tmp = get_split_ob(op, 1);
        if (tmp == NULL) return; // get_split_ob can return NULL on error. except on an op == NULL bug it will log errors
    }
    else
    {
        tmp = op;
    }
    // tmp is now for sure the object, we need to manipulate
    // op is for sure the original object still inserted in env or map
    // we cannot insert tmp before our manipulations, if so we would merge it back
    // after manipulations, we need to check if tmp != op and then we need to insert our split

    if (op->env && op->env->type == PLAYER) // in player inv
    {
        if (tmp->last_eat) /* we have a non permanent source */
            SET_FLAG(tmp, FLAG_CHANGING);
        if (tmp->speed)
        {
            SET_FLAG(tmp, FLAG_ANIMATE);
            tmp->animation_id = tmp->arch->clone.animation_id; /* be sure to get the right anim */
            SET_ANIMATION(tmp, (NUM_ANIMATIONS(tmp) / NUM_FACINGS(tmp)) * tmp->direction);
        }
        if (tmp != op)
        {
            tmp = insert_ob_in_ob(tmp, op->env); // insert in player
        }
        tmp->glow_radius = (sint8) tmp->last_sp;
    }
    else /* we are not in a player inventory - so simple turn it on */
    {
        if (tmp->last_eat) /* we have a non permanent source */
            SET_FLAG(tmp, FLAG_CHANGING);
        if (tmp->speed)
        {
            SET_FLAG(tmp, FLAG_ANIMATE);
            tmp->animation_id = tmp->arch->clone.animation_id;
            SET_ANIMATION(tmp, (NUM_ANIMATIONS(tmp) / NUM_FACINGS(tmp)) * tmp->direction);
        }

        if (tmp != op)
        {
            if (op->env == NULL)
                // splitted light on map
                insert_ob_in_map(tmp, op->map, op, INS_NO_WALK_ON);
            else
            {
                // splitted light in env
                tmp = insert_ob_in_ob(tmp, op->env); // insert in non player env
            }
        }

        // handle map light effect
        tmp->glow_radius = (sint8)tmp->last_sp;
        if (msp && tmp->glow_radius != 0)
        {
            adjust_light_source(msp, tmp->glow_radius);
        }
    }

    OBJECT_UPDATE_UPD(tmp, UPD_FACE | UPD_ANIM | UPD_ANIMSPEED);
}

void turn_off_light(object_t *op)
{
    // redirect this type
    if (op->type == LIGHT_SOURCE)
    {
        turn_off_light_source(op);
        return;
    }

    // light effect map
    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;
    if (msp && op->glow_radius)
    {
        adjust_light_source(msp, -(op->glow_radius));
    } // this msp checks only for items directly in player
    // equipped items get their light map adjustment in fix_player

    CLEAR_FLAG(op, FLAG_CHANGING);
    if (op->other_arch && op->other_arch->clone.subtype & 1)
    {
        // this is for objects switching their animation
        // attached lamp
        op->animation_id = op->other_arch->clone.animation_id;
        SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
    }
    else
    {
        // this is for objects toogling from animation to no animation, falling back in their unanimated face
        // grave fire, pole lamp, candles
        // diamond Light Crystal, lamp, torch
        CLEAR_FLAG(op, FLAG_ANIMATE);
        op->face = op->arch->clone.face;
    }
    /* CLEAR_FLAG(op,FLAG_ANIMATE);
       op->face = op->arch->clone.face;
     */

    op->glow_radius = 0; // this is adjustment of the glow_radius for the object themself
    // later a call to fix_player the player's light is updated and behind this the map light if necessary

    OBJECT_UPDATE_UPD(op, UPD_FLAGS | UPD_FACE | UPD_ANIM | UPD_ANIMSPEED);
}

// this is temporary to entangle overloaded code
void apply_light_monster(object_t *who, object_t *what)
{
    // burned out torches, other light sources/items with last_sp==0
    if (!what->last_sp)
        return;

    if (what->glow_radius == 0) // toogle on logic
    {
        if (what->last_eat != 0) // non permanent source
        {
            if (what->stats.food == 0) // no "fuel" (for example empty lamps)
            {
                /* no food charges, we can't light it up-
                * Note that light sources with other_arch set
                * are non rechargable lights - like torches.
                * they destroy */
                return;
            }
        }

        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS); // todo define a clean rule who is responsible for client updating
            // some places we do, other not ...
            // and is this correct to call it on who ? and not on what?
            return;
        }

        turn_on_light(what);
    }
    else  // toogle off logic
    {
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0, NULL))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS);
            return;
        }

        turn_off_light(what);
    }
}

// this is called for players and monsters applying map objects,
// monster also handle applying things in their inventory here
void apply_light_on_map(object_t *who, object_t *op)
{
    if (who->type != PLAYER)
    {
        apply_light_monster(who, op);
        return;
    }

    /* Lights with no_fix_player 1 cannot be lit/extinguished by applying them
     * -- to prevent players buggering about with map design and puzzles. */

    // great everywhere we have the rule to set the FLAG_NO_FIX_PLAYER on player ...
    // and here we use it on light objects to control different ndi

    if (QUERY_FLAG(op, FLAG_NO_FIX_PLAYER)) /* FLAG_NO_APPLY would be better but there is no arch attribute */
    {
        if (!(QUERY_FLAG(op, FLAG_NO_PICK)))
            LOG(llevBug, "BUG:: %s:apply_light_on_map(): Pickable applyable light source flagged as no_apply!\n", __FILE__);

        if (op->msg)
            ndi(NDI_UNIQUE, 0, who, "%s", op->msg);
        else
            ndi(NDI_UNIQUE, 0, who, "You cannot %s %s.",
                (!op->glow_radius) ? "light" : "extinguish",
                query_name(op, who, ARTICLE_DEFINITE, 0));

        return;
    }
    /* TYPE_LIGHT_APPLY light sources with last_sp (aka glow_radius) 0 are useless -
     * for example burnt out torches. The burnt out lights are still from same type
     * because they are perhaps applied from the player as they burnt out
     * and we don't want a player applying a illegal item.
     */
    // burned out torches, other light sources/items with last_sp==0
    if (op->last_sp == 0)
    {
        ndi(NDI_UNIQUE, 0, who, "%s can't be lit.", query_name(op, who, ARTICLE_DEFINITE, 0));
        return;
    }

    if (op->glow_radius == 0)
    {
        if (op->last_eat != 0) // non permanent source
        {
            if (op->stats.food == 0) // no "fuel" (for example empty lamps)
            {
                /* no food charges, we can't light it up-
                * Note that light sources with other_arch set
                * are non rechargable lights - like torches.
                * they destroy */
                ndi(NDI_UNIQUE, 0, who, "You must first refill or recharge %s.",
                  query_name(op, who, ARTICLE_DEFINITE, 0));
                return;
            }
        }

        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0, NULL))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS);
            return;
        }

        if (op->msg)
            ndi(NDI_UNIQUE, 0, who, "%s", op->msg);
        else
            ndi(NDI_UNIQUE, 0, who, "You light %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));

        turn_on_light(op);
    }
    else
    {
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0, NULL))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS);
            return;
        }

        if (op->msg)
            ndi(NDI_UNIQUE, 0, who, "%s", op->msg);
        else
            ndi(NDI_UNIQUE, 0, who, "You extinguish %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));

        turn_off_light(op);
    }
}

/* Note that op->msg is used for both non-applyable applyable lights (ie, to
 * respond to apply attempts) and for successfully applied applyable lights,
 * and is used both for light and extinguish attempts. Therefore, care should
 * be taken to change the msg if ever no_fix_player is changed (which can only
 * be done in the map file or via a script anyway) and the on/off status cannot
 * be mentioned in the (static) msg -- Smacky 20080905 */

// old logic is split now in apply_light and apply_light_on_map
// we need keep this for compatible jumping from lua code
// we have no who/what null check
// we catch player applying stuff in containers with "You must get it first" in apply_object
// we redirect to monster, player map or player equipment code

// we have 2 calls, one from apply_object and one from item.c when putting for example a burning torch in a container
// todo fix this calls to target directly what they want
void apply_light(object_t *who, object_t *what)
{
     if (who->type != PLAYER) // redirect to non player code (no ndi needed)
     {
         LOG(llevInfo, "Info:: %s: apply_light(): Redirect to apply_light_monster.\n",__FILE__); // todo msg
         apply_light_on_map(who,what);
         return;
     }

     if (what->env == NULL) // redirect to player map code
     {
         LOG(llevInfo, "Info:: %s: apply_light(): Redirect to apply_light_on_map.\n",__FILE__); // todo msg
         apply_light_on_map(who, what);
         return;
     }

     LOG(llevInfo, "Info:: %s: apply_light(): Redirect to apply_equipment().\n",__FILE__); // todo msg
     (void)apply_equipment(who, what, 0); // redirect to player env code
}


/*  peterm:  do_power_crystal

object_t *op, object_t *crystal

This function handles the application of power crystals.
Power crystals, when applied, either suck power from the applier,
if he's at full spellpoints, or gives him power, if it's got
spellpoins stored. */
static void ApplyPowerCrystal(object_t *op, object_t *crystal)
{
    int available_power;
    int power_space;
    int power_grab;

    available_power = op->stats.sp - op->stats.maxsp;
    power_space = crystal->stats.maxsp - crystal->stats.sp;
    power_grab = 0;
    // todo add ndi's for players
    if (available_power >= 0 && power_space > 0)
        power_grab = (int) MIN((float) power_space, ((float) 0.5 * (float) op->stats.sp));
    if (available_power <0 && crystal->stats.sp>0)
        power_grab = -MIN(-available_power, crystal->stats.sp);

    op->stats.sp -= power_grab;
    crystal->stats.sp += power_grab;
    crystal->speed = (float) crystal->stats.sp / (float) crystal->stats.maxsp;
    update_ob_speed(crystal);
    OBJECT_UPDATE_UPD(crystal, UPD_ANIMSPEED);
}

static void ApplyAnvil(object_t *op, object_t *anv)
{
    object_t *nug;
    object_t *item;
    object_t *this, *next;
    msp_t *msp;
    char *anv_name;
    char *item_name;
    char *nug_name;
    uint8 repair_amt;
    uint8 orig_quality;
    char *amount;

    if (op->type != PLAYER)
        return;

    // query_name code can rotate max to 5 static buffers
    // be carefully if you want hold a pointer to the generated text for longer
    anv_name = query_name(anv, op, ARTICLE_DEFINITE, 0);

    if (anv->env)
    {
        ndi(NDI_UNIQUE, 0, op, "You can't use %s while it's in your inventory.", anv_name);
        return;
    }

    item = NULL;
    msp = MSP_KNOWN(anv);

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if ((IS_ARMOR(this) || IS_WEAPON(this) || this->type == ARROW || IS_DEVICE(this)) &&
            this->item_condition < 100)
        {
            item = this;
            orig_quality = item->item_quality;
            break;
        }
    }

    if (item == NULL)
    {
        ndi(NDI_UNIQUE, 0, op, "You need to place a damaged item on %s to repair it.", anv_name);
        return;
    }

    item_name = query_name(item, op, ARTICLE_POSSESSIVE, 0);

    if ((nug = find_marked_object(op)) == NULL)
    {
        ndi(NDI_UNIQUE, 0, op, "You need to ~M~ark a material with which to repair %s.", item_name);
        return;
    }

    // check for "nugget" as name, we could also check for arch "nugget_generic"
    if (strcmp(nug->name, "nugget") != 0)
    {
          nug_name = query_name(nug, op, ARTICLE_POSSESSIVE, 0);
          ndi(NDI_UNIQUE, 0, op, "%s is not the right material to repair %s.", nug_name, item_name);
          return;
    }

#if 0
    // Check the repair object is in the same material group as the item
    if ((nug->material_real - 1) / 64 != (item->material_real - 1) / 64)
    {
        nug_name = query_name(nug, op, ARTICLE_POSSESSIVE, 0);
        ndi(NDI_UNIQUE, 0, op, "%s is not the right material to repair %s.", nug_name, item_name);
        return;
    }
#endif

    repair_amt = RANDOM_ROLL((uint8)(0.5 * nug->item_quality), nug->item_quality);
    material_repair_item(item, repair_amt);

    // Negative food means infinite anvil. If food goes down to 0, destroy the anvil.
    if (anv->stats.food > 0 && --anv->stats.food == 0)
    {
        ndi(NDI_UNIQUE, 0, op, "%s shatters as it repairs its last item.", query_name(anv, op, ARTICLE_DEFINITE, 0));
        remove_ob(anv);
    }

    if (item->item_condition == 100)
        amount = "fully";
    else
        amount = "partially";
    ndi(NDI_UNIQUE, 0, op, "You %s repaired %s.", amount, item_name);

    decrease_ob_nr(nug, 1); // fix_player_weight

    // material_repair_item has a chance to permanently damage an item if its condition falls too low.
    if (orig_quality != item->item_quality)
        ndi(NDI_UNIQUE, 0, op, "But no matter how hard you try, %s doesn't feel quite like it used to.", item_name);
}

static void ApplyHomestone(object_t *op, object_t *homestone)
{
    player_t *pl;
    object_t *shop = NULL;
    msp_t *msp;

    if (op->type == PLAYER)
    {
        if (pl = CONTR(op))
        {
            msp = MSP_KNOWN(pl->ob);
            MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);
            if (shop)
            {
                ndi(NDI_UNIQUE, 0, op, "Shop Magic cancels the magic of your homestone.");
                return;
            }
            if ((msp->flags & MSP_FLAG_NO_SPELLS))
            {
                ndi(NDI_UNIQUE, 0, op, "Powerful forces prevent using your homestone here!");
                return;
            }
            if (pl->rest_sitting == 0)
            {
                ndi(NDI_UNIQUE, 0, op, "You need to rest to use your homestone.");
                return;
            }
            // looks like rest_sitting and rest_mode and nearly same, so we need to check resting_reg_timer
            if (pl->resting_reg_timer > 0)
            {
                ndi(NDI_UNIQUE, 0, op, "You need to fully rest to use your homestone.");
                return;
            }

            ndi(NDI_UNIQUE, 0, op, "You use your homestone.");
            decrease_ob_nr(homestone, 1); // fix_player_weight
            (void)enter_map_by_name(pl->ob, pl->savebed_map, pl->orig_savebed_map, pl->bed_x, pl->bed_y, pl->bed_status);
            play_sound_player_only(pl, SOUND_TELEPORT, SOUND_NORMAL, 0, 0);

            // standup after teleport
            // pl->rest_mode = pl->rest_sitting = 0;
            // pl->resting_reg_timer = 0;

            // remove objects used by map logics, which should not stay in player inventory when homestoning
            clean_on_jump(op);
        }
    }
}
