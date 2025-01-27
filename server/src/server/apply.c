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
static void ApplyPotion(object_t *op, object_t *tmp);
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

static void ApplyPotion(object_t *op, object_t *tmp)
{
    int i, bonus = 1;

    /* some sanity checks */
    if (!op || !tmp)
    {
        LOG(llevBug, "ApplyPotion() called with invalid objects! obj: %s -- tmp: %s\n", STRING_OBJ_NAME(op), STRING_OBJ_NAME(tmp));
        return;
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
        return;

    if (op->type == PLAYER)
    {
        object_t *sparkly;

        /* set chosen_skill to "magic device" - thats used when we "use" a potion */
        if (!change_skill(op, SK_MAGIC_DEVICES))
            return; /* no skill, no potion use (dust & balm too!) */

        THING_IDENTIFY(tmp);

        /* special potions. Only players get this */
        if (tmp->last_eat == -1) /* create a force and copy the effects in */
        {
            object_t *force = arch_to_object(archetype_global._potion_effect);

            SET_FLAG(force, FLAG_IS_USED_UP); /* or it will auto destroyed with first tick */
            force->stats.food += tmp->stats.food; /* how long this force will stay */
            if (force->stats.food <= 0)
                force->stats.food = 1;

            /* negative effects because cursed or damned */
            if (QUERY_FLAG(tmp, FLAG_CURSED) || QUERY_FLAG(tmp, FLAG_DAMNED))
            {
                /* now we have a bit work because we change (multiply,...) the
                         * base values of the potion - that can invoke out of bounce
                         * values we must catch here.
                         */

                force->stats.food *= 3; /* effects stays 3 times longer */
                for (i = 0; i < NROFATTACKS; i++)
                {
                    int tmp_r, tmp_a;

                    tmp_r = tmp->resist[i] > 0 ? -tmp->resist[i] : tmp->resist[i];
                    tmp_a = tmp->attack[i] > 0 ? -tmp->attack[i] : tmp->attack[i];

                    /* double bad effect when damned */
                    if (QUERY_FLAG(tmp, FLAG_DAMNED))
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

                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                i = find_animation("meffect_purple");
                sparkly->animation_id = i;
            }
            else /* all positive (when not on default negative) */
            {
                /* we don't must do the hard way like cursed/damned (no multiplication or
                         * sign change).
                         */
                memcpy(force->resist, tmp->resist, sizeof(tmp->resist));
                memcpy(force->attack, tmp->attack, sizeof(tmp->attack));
                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
                i = find_animation("meffect_purple");
                sparkly->animation_id = i;
            }

            /* now copy stats values */
            if (QUERY_FLAG(tmp, FLAG_DAMNED))
                bonus = -2;
            else if(QUERY_FLAG(tmp, FLAG_CURSED))
                bonus = -1;
            force->stats.Str = MIN(tmp->stats.Str, tmp->stats.Str * bonus);
            force->stats.Con = MIN(tmp->stats.Con, tmp->stats.Con * bonus);
            force->stats.Dex = MIN(tmp->stats.Dex, tmp->stats.Dex * bonus);
            force->stats.Int = MIN(tmp->stats.Int, tmp->stats.Int * bonus);
            force->stats.Wis = MIN(tmp->stats.Wis, tmp->stats.Wis * bonus);
            force->stats.Pow = MIN(tmp->stats.Pow, tmp->stats.Pow * bonus);
            force->stats.Cha = MIN(tmp->stats.Cha, tmp->stats.Cha * bonus);

            force = check_obj_stat_buffs(force, op);

            /* kick the force in, and apply it to player */
            force->speed_left = -1;
            force = insert_ob_in_ob(force, op);
            CLEAR_FLAG(tmp, FLAG_APPLIED);
            SET_FLAG(force, FLAG_APPLIED);
            if (!change_abil(op, force)) /* implicit fix_player() here */
                ndi(NDI_UNIQUE, 0, op, "Nothing happened.");
            decrease_ob_nr(tmp, 1);
            return;
        }

        if (tmp->last_eat == 1) /* Potion of minor restoration */
        {
            object_t     *depl;
            archetype_t  *at;
            if (QUERY_FLAG(tmp, FLAG_CURSED) || QUERY_FLAG(tmp, FLAG_DAMNED))
            {
                if (QUERY_FLAG(tmp, FLAG_DAMNED))
                {
                    drain_stat(op);
                    drain_stat(op);
                    drain_stat(op);
                    drain_stat(op);
                }
                else
                {
                    drain_stat(op);
                    drain_stat(op);
                }
                FIX_PLAYER(op ,"ApplyPotion - minor restoration - damned");
                decrease_ob_nr(tmp, 1);
                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                i = find_animation("meffect_purple");
                sparkly->animation_id = i;
                return;
            }
            if ((at = find_archetype("drain")) == NULL)
            {
                LOG(llevBug, "BUG: Could not find archetype drain");
                return;
            }
            depl = present_arch_in_ob(at, op);
            if (depl != NULL)
            {
                stat_nr_t nr;

                for (nr = 0; nr < STAT_NROF; nr++)
                {
                    if (get_stat_value(&depl->stats, nr))
                        ndi(NDI_UNIQUE, 0, op, "%s", restore_msg[nr]);
                }
                remove_ob(depl); /* in inventory of ... */
                FIX_PLAYER(op ,"ApplyPotion - minor restoration");
            }
            else
            {
                ndi(NDI_UNIQUE, 0, op, "You feel a great loss...");
            }

            decrease_ob_nr(tmp, 1);
            sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
            i = find_animation("meffect_yellow");
            sparkly->animation_id = i;
            return;
        }
        else if (tmp->last_eat == 2)    /* improvement potion */
        {
            int success_flag = 0, hp_flag = 0, sp_flag = 0, grace_flag = 0;

            if (QUERY_FLAG(tmp, FLAG_CURSED) || QUERY_FLAG(tmp, FLAG_DAMNED))
            {
                /* jump in by random - goto power */
                if (RANDOM() % 2)
                    goto hp_jump;
                else if (RANDOM() % 2)
                    goto sp_jump;
                else
                    goto grace_jump;

                while (!hp_flag || !sp_flag || !grace_flag)
                {
                    hp_jump:
                    hp_flag = 1; /* mark we have checked hp chain */
                    for (i = 2; i <= op->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levhp[i] != 1)
                        {
                            CONTR(op)->levhp[i] = 1;
                            success_flag = 2;
                            goto improve_done;
                        }
                    }
                    sp_jump:
                    sp_flag = 1; /* mark we have checked sp chain */
                    for (i = 2; i <= CONTR(op)->skillgroup_ptr[SKILLGROUP_MAGIC]->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levsp[i] != 1)
                        {
                            CONTR(op)->levsp[i] = 1;
                            success_flag = 2;
                            goto improve_done;
                        }
                    }
                    grace_jump:
                    grace_flag = 1; /* mark we have checked grace chain */
                    for (i = 2; i <= CONTR(op)->skillgroup_ptr[SKILLGROUP_WISDOM]->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levgrace[i] != 1)
                        {
                            CONTR(op)->levgrace[i] = 1;
                            success_flag = 2;
                            goto improve_done;
                        }
                    }
                };
                success_flag = 3;
            }
            else
            {
                /* jump in by random - goto power */
                if (RANDOM() % 2)
                    goto hp_jump2;
                else if (RANDOM() % 2)
                    goto sp_jump2;
                else
                    goto grace_jump2;

                while (!hp_flag || !sp_flag || !grace_flag)
                {
                    hp_jump2:
                    hp_flag = 1; /* mark we have checked hp chain */
                    for (i = 2; i <= op->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levhp[i] != (char) op->arch->clone.stats.maxhp)
                        {
                            CONTR(op)->levhp[i] = (char) op->arch->clone.stats.maxhp;
                            success_flag = 1;
                            goto improve_done;
                        }
                    }
                    sp_jump2:
                    sp_flag = 1; /* mark we have checked sp chain */
                    for (i = 2; i <= CONTR(op)->skillgroup_ptr[SKILLGROUP_MAGIC]->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levsp[i] != (char) op->arch->clone.stats.maxsp)
                        {
                            CONTR(op)->levsp[i] = (char) op->arch->clone.stats.maxsp;
                            success_flag = 1;
                            goto improve_done;
                        }
                    }
                    grace_jump2:
                    grace_flag = 1; /* mark we have checked grace chain */
                    for (i = 2; i <= CONTR(op)->skillgroup_ptr[SKILLGROUP_WISDOM]->level; i++)
                    {
                        /* move one value to max */
                        if (CONTR(op)->levgrace[i] != (char) op->arch->clone.stats.maxgrace)
                        {
                            CONTR(op)->levgrace[i] = (char) op->arch->clone.stats.maxgrace;
                            success_flag = 1;
                            goto improve_done;
                        }
                    }
                };
            }

            improve_done:
            CLEAR_FLAG(tmp, FLAG_APPLIED);
            if (!success_flag)
            {
                ndi(NDI_UNIQUE, 0, op, "The potion had no effect - you are already perfect.");
                play_sound_map(MSP_KNOWN(op), SOUND_MAGIC_DEFAULT, SOUND_SPELL);
            }
            else if (success_flag == 1)
            {
                FIX_PLAYER(op ,"ApplyPotion - improvement");
                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_MAGIC_DEFAULT, SOUND_SPELL);
                i = find_animation("meffect_green");
                sparkly->animation_id = i;
                ndi(NDI_UNIQUE, 0, op, "You feel a little more perfect!");
            }
            else if (success_flag == 2)
            {
                FIX_PLAYER(op ,"ApplyPotion - improvement - cursed");
                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                i = find_animation("meffect_purple");
                sparkly->animation_id = i;
                ndi(NDI_UNIQUE, 0, op, "The foul potion burns like fire in you!");
            }
            else /* bad potion but all values of this player are 1! poor poor guy.... */
            {
                sparkly = sparkly_create(archetype_global._meffect, op, -1, SOUND_DRINK_POISON, SOUND_NORMAL);
                i = find_animation("meffect_pink");
                sparkly->animation_id = i;
                ndi(NDI_UNIQUE, 0, op, "The potion was foul but had no effect on your tortured body.");
            }
            decrease_ob_nr(tmp, 1);
            return;
        }
    }

    if (tmp->stats.sp == SP_NO_SPELL)
    {
        ndi(NDI_UNIQUE, 0, op, "Nothing happens as you apply it.");
        decrease_ob_nr(tmp, 1);
        return;
    }
    else // potion that casts a spell
    {
        // potion without delay can spam kill(very bad for pvp)
        // I do this check behind all the non spell based potions
        // I exclude also non combat spells, like cure poison from this delay.

        int delay = 0; // flag (add delay only for valid and non combat spells)
        if (find_spell(tmp->stats.sp))
        {
            if ((spells[tmp->stats.sp].flags & SPELL_DESC_TOWN) == 0)
            {
                if (!check_skill_action_time(op, op->chosen_skill))
                {
                    return;
                }
                delay = 1;
            }
        }

        cast_spell(op, tmp, 0, tmp->stats.sp, 1, spellPotion, NULL); /* apply potion ALWAYS fire on the spot the applier stands - good for healing - bad for firestorm */

        if (delay)
        {
            // add the delay
            float ticks = (float)(spells[tmp->stats.sp].time) * RANGED_DELAY_TIME;
            set_action_time(op, ticks);
        }

        decrease_ob_nr(tmp, 1);

        /* if youre dead, no point in doing this... */
        if (!QUERY_FLAG(op, FLAG_REMOVED))
            FIX_PLAYER(op ,"ApplyPotion - cast something");
        return;
    }

    /* CLEAR_FLAG is so that if the character has other potions
     * that were grouped with the one consumed, his
     * stat will not be raised by them.  fix_player just clears
     * up all the stats.
     */

    // ? code never reaches this place

    //CLEAR_FLAG(tmp, FLAG_APPLIED);
    //FIX_PLAYER(op ,"ApplyPotion - end");
    //decrease_ob_nr(tmp, 1);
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

    /* TODO: add support for cursed containers that can't be unreadied? */

    if (op->type != PLAYER || !(pl = CONTR(op)))
    {
        LOG(llevBug, "BUG: ApplyContainer: called from non player: <%s>!\n", STRING_OBJ_NAME(op));
        return;
    }

    cont = pl->container; /* cont is NULL or the container player already has opened */

    if (sack == NULL || sack->type != CONTAINER || (cont && cont->type != CONTAINER))
    {
        LOG(llevBug, "BUG: ApplyContainer: object_t *sack = %s is not container (cont:<%s>)!\n", STRING_OBJ_NAME(sack),
            STRING_OBJ_NAME(cont));
        return;
    }

    /* close container? */
    if (cont) /* if cont != sack || cont == sack - in both cases we close cont */
    {
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_CLOSE, cont, op, NULL, NULL, 0, 0, 0))
            return;

        ndi(NDI_UNIQUE, 0, op, "You %s %s.",
            (container_unlink(pl, cont)) ? "close" : "leave",
            query_name(cont, op, ARTICLE_DEFINITE, 0));

        if (cont == sack) /* we closing the one we applied */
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
     * if this is a locked container, the player they key to open it.
     */

    /* There are really two cases - the sack is either on the ground, or the sack is
     * part of the players inventory.  If on the ground, we assume that the player is
     * opening it, since if it was being closed, that would have been taken care of above.
     * If it in the players inventory, we can READY the container.
     */
    if (sack->env != op) /* container is NOT in players inventory */
    {
        /* this is not possible - opening a container inside another container or a another player */
        if (sack->env)
        {
            ndi(NDI_UNIQUE, 0, op, "You can't open %s.",
                query_name(sack, op, ARTICLE_DEFINITE, 0));
            return;
        }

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
    else/* sack is in players inventory */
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
                if(QUERY_FLAG(tmp, FLAG_APPLIED) && tmp->type == CONTAINER &&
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
            container_trap(op, sack);   /* search & explode a rune in the container */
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
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, shop_mat, op, NULL, NULL, 0, 0, 0))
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
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, sign, op, NULL, NULL, 0, 0, 0))
        return;
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, sign, op, NULL, NULL, 0, 0, 0))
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
    player_t       *pl = NULL;
    static int    recursion_depth = 0;

    if (victim->type == PLAYER)
    {
        if (!(pl = CONTR(victim)) ||
            pl->gmaster_wizpass)
        {
            return;
        }
    }
    else
    {
        if (QUERY_FLAG(trap, FLAG_PLAYER_ONLY))
        {
            return;
        }
    }

    /* If victim is entity and trap is bound to an ego shared by victim, do
     * nothing. */
    if ((victim->type == PLAYER ||
         victim->type == MONSTER) &&
        trap->egomode > 0 &&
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
           * events to be sure to have a 100% working map state.
           */
        case BUTTON:
        case PEDESTAL:
          update_button(trap, victim, originator);
          goto leave;

        case TRIGGER_BUTTON:
        case TRIGGER_PEDESTAL:
        case TRIGGER_ALTAR:
          check_trigger(trap, victim, originator);
          goto leave;

        case CHECK_INV:
        if (MOVEAPPLYBYFLAGS(victim, trap, flags) &&
            (victim->type == PLAYER ||
             victim->type == MONSTER))
        {
            (void)check_inv(victim, trap);
        }

        goto leave;

          /* these objects trigger to but they are "instant".
           * We don't need to check them when loading.
           */
        case ALTAR:
          /* sacrifice victim on trap */
          ApplyAltar(trap, victim, originator);
          goto leave;

        case PLAYERMOVER:
          /*
           if (trap->attacktype && (trap->level || victim->type!=PLAYER)) {
          if (!trap->stats.maxsp) trap->stats.maxsp=2;
          victim->speed_left = -ABS(trap->stats.maxsp*victim->speed/trap->speed);
          if (victim->speed_left<-50.0) victim->speed_left=-50.0;
           }
          */
          goto leave;

        case SPINNER:
          /* should be walk_on/fly_on only */
          if (victim->direction)
          {
              if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, originator, NULL, 0, 0, 0))
                  goto leave;

              OBJECT_TURN(victim, RANDOM_ROLL(1, 8));
          }
          goto leave;

        case DIRECTOR:
          if (victim->direction)
          {
              if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, originator, NULL, 0, 0, 0))
                  goto leave;

              if (QUERY_FLAG(victim, FLAG_IS_MISSILE))
              {
                  SET_FLAG(victim, FLAG_WAS_REFLECTED);
                  if (!missile_reflection_adjust(victim, 0))
                      goto leave;
              }

              OBJECT_TURN(victim, trap->direction);
          }
          goto leave;

        case THROWN_OBJ:
          if (trap->inv == NULL || (flags & MOVE_FLAG_VANISHED))
              goto leave;
          /* fallthrough */
        case ARROW:
          /* bad bug: monster throw a object, make a step forwards, step on object ,
           * trigger this here and get hit by own missile - and will be own enemy.
           * Victim then is his own enemy and will start to kill herself (this is
           * removed) but we have not synced victim and his missile. To avoid senseless
           * action, we avoid hits here */
            if (trap->owner != victim && (victim->type == PLAYER || victim->type == MONSTER))
            {
                hit_with_arrow(trap, victim);
            }
            goto leave;

        case CONE:
        case LIGHTNING: /* bolt */
        case BULLET:
          if (!(flags & MOVE_FLAG_VANISHED) &&
              (QUERY_FLAG(victim, FLAG_NO_PASS) ||
               victim->type == PLAYER ||
               victim->type == MONSTER))
          {
              check_fired_arch(trap);
          }

          goto leave;

          /* FIXME: this doesn't look correct.
           * This function will be called once for every object on the square (I think),
           * but the code below also goes through the first 100 objects on the square)
           * Gecko 2006-11-14. */
        case TRAPDOOR:
          {
              int       max, sound_was_played;
              object_t   *ab;

              if ((flags & MOVE_FLAG_VANISHED))
                  goto leave;

              if (!trap->weight_limit)
              {
                  sint32    tot;
                  for (ab = trap->above,tot = 0; ab != NULL; ab = ab->above)
                      if (!IS_AIRBORNE(ab))
                          tot += WEIGHT_OVERALL(ab);
                  if (!(trap->weight_limit = (tot > trap->weight) ? 1 : 0))
                      goto leave;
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
              goto leave;
          }


        case PIT:
          /* Pit not open? */
          if ((flags & MOVE_FLAG_VANISHED) || trap->stats.wc > 0)
              goto leave;
          play_sound_map(MSP_KNOWN(victim), SOUND_FALL_HOLE, SOUND_NORMAL);

          if(enter_map_by_exit(victim, trap))
              if (pl)
                  ndi(NDI_UNIQUE, 0, victim, "You fall through the hole!\n");

          goto leave;

        case EXIT:
          if (!(flags & MOVE_FLAG_VANISHED) &&
              pl)
          {
              (void)enter_map_by_exit(victim, trap);
          }

          goto leave;

        case SHOP_MAT:
          if (!(flags & MOVE_FLAG_VANISHED))
              ApplyShopMat(trap, victim);
          goto leave;

        case SIGN:
          if (pl) /* only player should be able read signs */
              ApplySign(victim, trap);
          goto leave;

          /* FIXME: Huh? can containers be WALK_ON??? Gecko 2006-11-14 */
        case CONTAINER:
          if (pl)
          {
              if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TRIGGER, trap, victim, NULL, NULL, 0, 0, 0))
                  ApplyContainer(victim, trap);
          }
          goto leave;

        case RUNE:
          if (!(flags & MOVE_FLAG_VANISHED))
          {
              spring_trap(trap, victim);
          }

          goto leave;

        default:
          LOG(llevMapbug, "MAPBUG:: %s[%s %d %d]: Type %d with fly/walk on/off not handled!\n",
              STRING_OBJ_NAME(trap), STRING_MAP_PATH(trap->map), trap->x,
              trap->y, trap->type);

          goto leave;
    }

    leave : recursion_depth--;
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
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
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

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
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

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
        return;

    if (cast_spell(op, tmp, op->facing ? op->facing : 4, scroll_spell, 0, spellScroll, NULL))
    {
        ndi(NDI_WHITE, 0, op, "The scroll of %s turns to dust.", spells[tmp->stats.sp].name);

        // scrolls without delay can spam kill(very bad for pvp)
        float ticks = (float)(spells[tmp->stats.sp].time) * RANGED_DELAY_TIME;
        set_action_time(op, ticks);

        tmp = decrease_ob_nr(tmp, 1); // tmp goes NULL on last scroll
        // THING_IDENTIFY is a worse return scenario, we can't use it, to find out, if we need identify, so we need our checks outside
        // we also produce one extra !QUERY_FLAG(tmp, FLAG_UNIDENTIFIABLE) when using this macro
        // but at least macro is only called when we really need it.
        if (tmp && !QUERY_FLAG(tmp, FLAG_IDENTIFIED) && !QUERY_FLAG(tmp, FLAG_UNIDENTIFIABLE))
        {
            THING_IDENTIFY(tmp);
            OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
        }
    }
}

/* op opens treasure chest tmp */
static void ApplyTreasure(object_t *op, object_t *tmp)
{
    object_t   *treas;
    tag_t       tmp_tag = tmp->count,
                op_tag = op->count;

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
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
static void ApplyFood(object_t *op, object_t *tmp)
{
    object_t *force;

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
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

    force   = get_archetype("force");
    if (!force)
    {
        LOG(llevBug, "ApplyFood: can't create force object!?\n");
        return;
    }

    force->type = TYPE_FOOD_FORCE;
    SET_FLAG(force, FLAG_IS_USED_UP); /* or it will auto destroyed with first tick */
    SET_FLAG(force, FLAG_NO_SAVE);
    force->stats.food += tmp->last_eat + 1; /* how long this force will stay */
    force->last_eat = tmp->last_eat + 1;    /* we need that to know the base time */
    if (force->stats.food <= 0)
        force->stats.food = 1;
    force->stats.hp = tmp->stats.hp;
    force->stats.sp = tmp->stats.sp;
    force->stats.grace = tmp->stats.grace;
    force->speed = 0.125f;

    /* applying the food will put as in "rest mode" - but instead of rest regeneration we
     * will just eat... But eat will get interrupted when hit and such like normal rest too!
     * So, no eating in combat... perhaps a single tick will come in but on the price of a wasted food
     */

    CONTR(op)->food_status = -1000;
    CONTR(op)->rest_mode = 1;

    SET_FLAG(force, FLAG_APPLIED);
    SET_FLAG(op, FLAG_EATING);
    force = insert_ob_in_ob(force, op);

    ndi(NDI_UNIQUE| NDI_NAVY, 0, op, "You start consuming %s",
        QUERY_SHORT_NAME(tmp, op));

    decrease_ob_nr(tmp, 1);
}

static void ApplyPoison(object_t *op, object_t *tmp)
{
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, tmp, op, NULL, NULL, 0, 0, 0))
        return;

    if (op->type == PLAYER)
    {
        play_sound_player_only(CONTR(op), SOUND_DRINK_POISON, SOUND_NORMAL, 0, 0);
        ndi(NDI_UNIQUE, 0, op, "Yech!  That tasted poisonous!");
    }
    if (tmp->stats.dam)
    {
        LOG(llevDebug, "Trying to poison player/monster for %d hp\n", tmp->stats.hp);
        /* internal damage part will take care about our poison */
        damage_ob(op, tmp->stats.dam, tmp, ENV_ATTACK_CHECK);
    }
    op->stats.food -= op->stats.food / 4;
    decrease_ob_nr(tmp, 1);
}

static void ApplySavebed(player_t *pl, object_t *bed)
{
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, bed, pl->ob, NULL, NULL, 0, 0, 0))
    {
        return;
    }

    MAP_SET_PLAYER_BED_INFO_CURRENT(pl);
    ndi(NDI_UNIQUE, 0, pl->ob, "In future you will respawn here.");
}

/* Return value (or bits):
 *   0: player or monster can't apply objects of that type
 *   1: has been applied, or there was an error applying the object
 *   2: objects of that type can't be applied if not in inventory
 *   4: no fix_player() needed.
 *   8: apply action will NOT break sitting/resting (like eating food)
 *
 * who is the object that is causing object to be applied, what is the object
 * being applied.
 *
 * aflag is special (always apply/unapply) flags.  Nothing is done with
 * them in this function - they are passed to apply_equipment(). */
int apply_object(object_t *who, object_t *what, int aflag)
{
    player_t *pl = NULL;
    int     r;

    what = (what->head) ? what->head : what;

    /* who is flying and applying what not in inventory. */
    if (!what->env &&
        (IS_AIRBORNE(who) &&
         (!IS_AIRBORNE(what) ||
          !QUERY_FLAG(what, FLAG_FLY_ON))))
    {
        ndi(NDI_UNIQUE, 0, who, "But you are floating high above the ground!");
        return 0;
    }

    if (who->type == PLAYER &&
        !(pl = CONTR(who)))
    {
        return 0;
    }

    if (pl)
    {
        if (what->item_level)
        {
            int tmp_lev = (what->item_skill) ? pl->skillgroup_ptr[what->item_skill-1]->level : who->level;

            if (what->item_level > tmp_lev)
            {
                ndi(NDI_UNIQUE, 0, who, "The item level is too high for you to apply!");
                return 4;
            }
        }
        else if (!QUERY_FLAG(what, FLAG_APPLIED))
        {
            if (QUERY_FLAG(what, FLAG_UNPAID))
            {
                ndi(NDI_UNIQUE, 0, who, "You should pay for it first.");
                return 4;
            }
            else if (egoitem_check(who, what, -1) != 0)
            {
                return 4;
            }
        }
    }
    else
    {
        // perhaps its better to build a white list instead of a blacklist for monsters
        if (what->type == EXIT ||
            what->type == SIGN ||
            what->type == BOOK ||
            what->type == SPELLBOOK ||
            what->type == TYPE_SKILL ||
            what->type == CONTAINER ||
            what->type == TREASURE ||
            what->type == SAVEBED ||
            what->type == HOMESTONE ||
            what->type == HOLY_ALTAR ||
            what->type == TYPE_LIGHT_REFILL ||
            what->type == ANVIL ||
            QUERY_FLAG(what, FLAG_PLAYER_ONLY) ||
            QUERY_FLAG(what, FLAG_UNPAID) ||
            egoitem_check(who, what, -1) > 0 ||
            what->item_level > who->level)
        {
            return 0;
        }
    }

    /* Since we want to defer the event triggers until all tests have been
     * passed, but not until after any side effects, we must handle each
     * object type differently (yuck!) when it comes to apply events. */
    switch (what->type)
    {
        case HOLY_ALTAR:
            ndi(NDI_UNIQUE, 0, who, "You touch the %s.",
                QUERY_SHORT_NAME(what, who));

            if (change_skill(who, SK_DIVINE_PRAYERS))
            {
                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
                {
                     r = 1;
                     break;
                }

                pray_at_altar(who, what);
            }

            r = 4;
            break;

        case CF_HANDLE:
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                 r = 1;
                 break;
            }

            ndi(NDI_UNIQUE, 0, who, "You turn the handle.");
            play_sound_map(MSP_KNOWN(who), SOUND_TURN_HANDLE, SOUND_NORMAL);
            what->weight_limit = what->weight_limit ? 0 : 1;
            SET_ANIMATION(what, ((NUM_ANIMATIONS(what) / NUM_FACINGS(what)) * what->direction) + what->weight_limit);
            OBJECT_UPDATE_UPD(what, UPD_ANIM);
            signal_connection(what, who, who, what->map);
            r = 4;
            break;

        case TRIGGER:
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                 r = 1;
                 break;
            }

            if (check_trigger(what, who, who))
            {
                ndi(NDI_UNIQUE, 0, who, "You turn the handle.");
                play_sound_map(MSP_KNOWN(what), SOUND_TURN_HANDLE, SOUND_NORMAL);
            }
            else
            {
                ndi(NDI_UNIQUE, 0, who, "The handle doesn't move.");
            }

            r = 4;
            break;

        case EXIT:
            if (QUERY_FLAG(who, FLAG_PARALYZED))
            {
                ndi(NDI_UNIQUE, 0, who, "You try to use the %s, but are unable to move your legs.", what->name);
                r = 1;
                break;
            }
            else if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                r = 1;
                break;
            }

            enter_map_by_exit(who, what);
            r = 4;
            break;

        case SIGN:
            ApplySign(who, what);
            r = 4;
            break;

        case BOOK:
            ApplyBook(who, what);
            r = 12;
            break;

        case SPELLBOOK:
            ApplySpellbook(who, what);
            r = 1;
            break;

        case SCROLL:
            ApplyScroll(who, what);
            r = 1;
            break;

        case POTION:
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                 r = 1; /* 1 = do not write an error message to the player */
                 break;
            }

            ApplyPotion(who, what);
            r = 9; // flag 1+8 // players don't stand up here, when using potions like firestorm
            break;

        case TYPE_LIGHT_APPLY:
            // player/monster handle object on map or monster handle their inventory objects (same like they are on map)
            if (!what->env || what->env->type == MONSTER )
            {
                apply_light_on_map(who, what);
            }
            else
            {
                if (what->env->type != PLAYER)
                {
                    r = 2;
                    break;
                }
                apply_light(who, what); // this is player only now, and also targeting player inventory object
             }
             r = 1;
             break;

        case TYPE_ITEM:
             apply_item(who, what);
             r = 1;
             break;

        case TYPE_LIGHT_REFILL:
            ApplyLightRefill(who, what);
            r = 1;
            break;

        case CONTAINER:
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                r = 1;
                break;
            }

            ApplyContainer(who, what);
            r = 4;
            break;

        case TREASURE:
            ApplyTreasure(who, what);
            r = 1;
            break;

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
                r = 2;
                break;
            }

            apply_equipment(who, what, aflag);
            r = 1;
            break;

        case TYPE_SKILL:
            if (what->env != who)
            {
                r = 2;
                break;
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
                 * just spam? I vote to get rid of the ndi() -- srs() uses less
                 * resources and allows the client more control. */
                ndi(NDI_UNIQUE, 0, who, "You ready the skill ~%s~.",
                    STRING_OBJ_NAME(what));
                send_ready_skill(pl, what->name);
            }

            OBJECT_UPDATE_UPD(what, UPD_FLAGS);
            r = 1;
            break;

        case DRINK:
        case FOOD:
            ApplyFood(who, what);
            r = 9; // flag 1+8
            break;

        case POISON:
            ApplyPoison(who, what);
            r = 9; // flag 1+8
            break;

        case HOMESTONE:
            ApplyHomestone(who, what);
            r = 9; // flag 1+8
            break;

        case SAVEBED:
            ApplySavebed(pl, what);
            r = 1;
            break;

        case POWER_CRYSTAL:
            /* TODO: plugin events */
            ApplyPowerCrystal(who, what);
            r = 1;
            break;

        case ANVIL:
            ApplyAnvil(who, what);
            r = 16;
            break;

        default: /* Now we can put scripts even on NON-applyable items */
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            {
                r = 1;
                break;
            }

            r = 0;
            break;
    }

    if (pl)
    {
        /* we have applied something which makes us standing up */
        if (pl->rest_sitting &&
           !(r & 8))
        {
            pl->rest_sitting = pl->rest_mode = 0;
        }

        if (r & 1)
        {
            FIX_PLAYER(who ,"player apply ");
        }

        if (!(aflag & AP_QUIET))
        {
            if (r == 0)
            {
                ndi(NDI_UNIQUE, 0, who, "You don't know how to apply %s.",
                    QUERY_SHORT_NAME(what, who));
            }
            else if (r == 2)
            {
                ndi(NDI_UNIQUE, 0, who, "You must get it first!");
            }
        }
    }

    return r;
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
/* TODO: Desperately needs a rewrite (make it player-only and use
 * pl->equipment[] shortcuts).
 *
 * -- Smacky 20200509 */
int apply_equipment(object_t *who, object_t *what, int aflags)
{
    player_t *pl = NULL;
    int     basic_flag  = (aflags & AP_BASIC_FLAGS);
    int     sameslot;
    int     rings;
    object_t *tmp,
           *next;
    char    buf[HUGE_BUF];

    if (!who)
    {
        LOG(llevBug, "BUG:: %s:apply_equipment(): who is NULL!\n", __FILE__);
        return 1;
    }

    if (who->type == PLAYER &&
        !(pl = CONTR(who)))
    {
        return 1;
    }

    if (what->env != who)
    {
        return 1;
    }

    buf[0] = '\0';      /* Needs to be initialized */
    if (QUERY_FLAG(what, FLAG_APPLIED))
    {
        /* always apply, so no reason to unapply */
        if (basic_flag == AP_APPLY)
            return 0;
        if (!(aflags & AP_IGNORE_CURSE) && (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED)))
        {
            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "No matter how hard you try, you just can't remove it!");
            }
            return 1;
        }

        /* This is actually an (UN)APPLY event. Scripters should check
         * the applied flag */
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
            return 1;

        CLEAR_FLAG(what, FLAG_APPLIED);
        switch (what->type)
        {
            case WEAPON:
                change_abil(who, what);
                CLEAR_FLAG(who, FLAG_READY_WEAPON);
                if(!what->item_condition)
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "%s is broken!", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
                else
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "You no longer wield %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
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
                change_abil(who, what);

                if(!what->item_condition)
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "%s is broken!", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
                else
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "You take off %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
                break;

            case ARROW:
            case BOW:
            case WAND:
            case ROD:
            case HORN:
                if(!what->item_condition)
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "%s is broken!", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
                else
                {
                    if (!(aflags & AP_QUIET))
                    {
                        sprintf(buf, "You unready %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                    }
                }
                if(what->type != ARROW || what->subtype > 127)
                {
                    if (!pl)
                    {
                        CLEAR_FLAG(who, FLAG_READY_BOW);
                        break;
                    }
                }
                break;

            default:
                if (!(aflags & AP_QUIET))
                {
                    sprintf(buf, "You unapply %s.", query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                break;
        }
        if (buf[0] != '\0') /* urgh... what use of buf */
        {
            if (pl)
            {
                ndi(NDI_UNIQUE, 0, who, "%s", buf);
                FIX_PLAYER(who ,"apply special ");
            }
            else
                fix_monster(who);
        }

        merge_ob(what, NULL);
        OBJECT_UPDATE_UPD(what, UPD_FLAGS);
        return 0;
    }
    if (basic_flag == AP_UNAPPLY)
        return 0;

    if (egoitem_check(who, what, -1) != 0)
    {
        return 1;
    }

    /* Check that who does not already have the same type as what applied and
     * if so, unapply first. */
    /* All these types use the same equipment slot. */
    /* TODO: ARROW > 127 is a thrown weapon. Would it not be simpler to  have
     * type AMMO and type THROWING_WEAPON?
     *
     * -- Smacky 20200511 */
    sameslot = (what->type == HORN ||
        what->type == ROD ||
        what->type == WAND ||
        what->type == BOW ||
        (what->type == ARROW &&
         what->subtype > 127)) ? 1 : 0;

    /* Allow multiple rings. Currently we allow 2 but perhaps more in future.
     * But this is a game balance issue and technically there'd be more to do
     * than just increasing the number here. */
    rings = 0;

    FOREACH_OBJECT_IN_OBJECT(tmp, who, next)
    {
        if (tmp != what &&
            QUERY_FLAG(tmp, FLAG_APPLIED))
        {
            if (tmp->type == RING &&
                rings < 1) // allowed rings - 1
            {
                rings++;
            }
            else if (((sameslot == 1 &&
                  (tmp->type == HORN ||
                   tmp->type == ROD ||
                   tmp->type == WAND ||
                   tmp->type == BOW ||
                   (tmp->type == ARROW &&
                    (what->type != ARROW || what->subtype <= 127)))) ||
                  tmp->type == what->type) &&
                apply_equipment(who, tmp, AP_UNAPPLY) != 0)
            {
                return 1;
            }
        }
    }

    /* For clarity and ease of event handling I split this into
     * two parts, first a check and then the modifications */
    switch (what->type)
    {
        case RING:
        case AMULET:
        case BOW:
        case ARROW:
            if(!what->item_condition)
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "%s is broken and can't be applied.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            break;
        case WEAPON:
            if(!what->item_condition)
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "%s is broken and can't be applied.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            if (!QUERY_FLAG(who, FLAG_USE_WEAPON))
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "You can't use %s.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            if (what->level && (strncmp(what->name, who->name, strlen(who->name))))
            {
                /* if the weapon does not have the name as the character, can't use it. */
                /*        (Ragnarok's sword attempted to be used by Foo: won't work) */
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "The weapon does not recognize you as its owner.");
                }
                return 1;
            }

            /* if we have applied a shield, don't allow apply of polearm or 2hand weapon */
            if (pl &&
                pl->equipment[PLAYER_EQUIP_SHIELD] &&
                (what->subtype >= WEAP_POLE_IMPACT ||
                 what->subtype >= WEAP_2H_IMPACT))
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "You can't wield this weapon and a shield.");
                }
                return 1;
            }

            if (!check_skill_to_apply(who, what))
            {
                return 1;
            }
            break;
        case SHIELD:
            /* don't allow of polearm or 2hand weapon with a shield */
            if(!what->item_condition)
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "%s is broken and can't be applied.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            if (pl &&
                pl->equipment[PLAYER_EQUIP_WEAPON1] &&
                (pl->equipment[PLAYER_EQUIP_WEAPON1]->subtype >= WEAP_POLE_IMPACT ||
                 pl->equipment[PLAYER_EQUIP_WEAPON1]->subtype >= WEAP_2H_IMPACT))
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "You can't wield this shield and a weapon.");
                }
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
            if(!what->item_condition)
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "%s is broken and can't be applied.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            if (!QUERY_FLAG(who, FLAG_USE_ARMOUR))
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "You can't use %s.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
                return 1;
            }
            break;
    }

    /* Now we should be done with 99% of all tests. Generate the event
     * and then go on with side effects */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, what, who, NULL, NULL, 0, 0, 0))
        return 1; /* 1 = do not write an error message to the player */

    if (what->nrof > 1 && what->type != ARROW)
        tmp = get_split_ob(what, what->nrof - 1);
    else
        tmp = NULL;

    switch (what->type)
    {
        case WEAPON:
            SET_FLAG(what, FLAG_APPLIED);
            SET_FLAG(who, FLAG_READY_WEAPON);
            change_abil(who, what);
            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "You wield %s.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
            }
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
            SET_FLAG(what, FLAG_APPLIED);
            change_abil(who, what);
            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "You put on %s.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
            }
            break;

        case ARROW:
            /* an arrow can be a.) a throw item (= distance weapon) or b.) ammunition for a distance weapon
            * as throw item we handle it like a bow/wand/etc...
            * as normal arrow special - we test first we have applied the right distance weapon for it
            */
            if(what->subtype < 127) /* its amunition */
            {
                /* we want apply amun. Lets only allow to apply amun fitting the applied bow! */
                if (pl &&
                    (!pl->equipment[PLAYER_EQUIP_BOW] ||
                     pl->equipment[PLAYER_EQUIP_BOW]->type != BOW ||
                     pl->equipment[PLAYER_EQUIP_BOW]->subtype != what->subtype))
                {
                    if (!(aflags & AP_QUIET))
                    {
                        ndi(NDI_UNIQUE, 0, who, "You can't use %s with applied range weapon!",
                            QUERY_SHORT_NAME(what, NULL));
                    }
                    return 1;
                }
            }
        // fall through
        case WAND:
        case ROD:
        case HORN:
        case BOW:
            if (!check_skill_to_apply(who, what))
                return 1;

            if((what->type == ROD || what->type == HORN) && who->chosen_skill->level < what->level)
            {
                if (!(aflags & AP_QUIET))
                {
                    ndi(NDI_UNIQUE, 0, who, "Your ~%s~ skill level is to low!",
                        STRING_OBJ_NAME(who->chosen_skill));
                }
                return 1;
            }

            SET_FLAG(what, FLAG_APPLIED);

            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "You ready %s.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
            }

            if (pl)
            {
                if (what->type != BOW)
                {
                    pl->known_spell = (QUERY_FLAG(what, FLAG_BEEN_APPLIED) || QUERY_FLAG(what, FLAG_IDENTIFIED));
                }
            }
            else
            {
                SET_FLAG(who, FLAG_READY_BOW); break;
            }
            break;

        default:
            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "You apply %s.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
            }
    }
    if (!QUERY_FLAG(what, FLAG_APPLIED))
        SET_FLAG(what, FLAG_APPLIED);
    if (tmp != NULL)
        tmp = insert_ob_in_ob(tmp, who);
    FIX_PLAYER(who ,"apply special - you apply ");
    if (what->type != WAND && pl)
        SET_FLAG(what, FLAG_BEEN_APPLIED);

    if (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED))
    {
        if (pl)
        {
            if (!(aflags & AP_QUIET))
            {
                ndi(NDI_UNIQUE, 0, who, "Oops, it feels deadly cold!");
            }
            SET_FLAG(what, FLAG_KNOWN_CURSED);
        }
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
    int     tmp;

    item = find_marked_object(who);
    if (!item)
    {
        ndi(NDI_UNIQUE, 0, who, "Mark a light source first you want refill.");
        return;
    }


    if (item->type != TYPE_LIGHT_APPLY ||
        !item->race ||
        item->race != op->race)
    {
        ndi(NDI_UNIQUE, 0, who, "You can't refill %s with %s.",
            query_name(item, who, ARTICLE_DEFINITE, 0), QUERY_SHORT_NAME(op, who));
        return;
    }

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
        return;

    /* ok, all is legal - now we refill the light source = settings item->food
     * = op-food. Then delete op or if its a stack, decrease nrof.
     * no idea about unidentified or cursed/damned effects for both items.
     */

    tmp = (int) item->stats.maxhp - item->stats.food;
    if (!tmp)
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
        decrease_ob_nr(op, 1);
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
    FIX_PLAYER(who ,"apply light refill");
}

void turn_on_light(object_t *op)
{
    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;
    object_t *op_old;
    int     tricky_flag = 0; /* to delay insertion of object - or it simple remerge! */

    /* simple case for map light sources */
    if(op->type == LIGHT_SOURCE)
    {
        op->glow_radius = (sint8)op->last_sp;

        if (msp &&
            op->glow_radius)
        {
            adjust_light_source(msp, op->glow_radius);
        }

        return;
    }

    /* now we have a filled or permanent, extinguished light source
     * lets light it - BUT we still have light_radius not active
     * when we not drop or apply the source.
     */

    /* the old split code has some side effects -
     * i force now first a split of #1 per hand
     */
    op_old = op;
    if (op->nrof > 1)
    {
        object_t *one = get_object();
        copy_object(op, one);
        op->nrof -= 1;
        one->nrof = 1;
        OBJECT_UPDATE_UPD(op, UPD_NROF);
        tricky_flag = 1;
        op = one;
    }

    /* light is applied in player inventory - so we
     * start the 3 apply chain - because it can be taken
     * in hand.
     */
    if (op_old->env && op_old->env->type == PLAYER)
    {
        if (op->last_eat) /* we have a non permanent source */
            SET_FLAG(op, FLAG_CHANGING);
        if(op->speed)
        {
            SET_FLAG(op, FLAG_ANIMATE);
            op->animation_id = op->arch->clone.animation_id; /* be sure to get the right anim */
            SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
        }
        if (tricky_flag)
        {
            op = insert_ob_in_ob(op, op_old->env);
        }
        op->glow_radius = (sint8) op->last_sp;
    }
    else /* we are not in a player inventory - so simple turn it on */
    {
        if (op->last_eat) /* we have a non permanent source */
            SET_FLAG(op, FLAG_CHANGING);
        if(op->speed)
        {
            SET_FLAG(op, FLAG_ANIMATE);
            op->animation_id = op->arch->clone.animation_id;
            SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
        }

        if (tricky_flag)
        {
            if (!op_old->env)
                /* the item WAS before this on this spot - we only turn it on but we don't moved it */
                insert_ob_in_map(op, op_old->map, op_old, INS_NO_WALK_ON);
            else
            {
                op = insert_ob_in_ob(op, op_old->env);
            }
        }

        op->glow_radius = (sint8)op->last_sp;

        if (msp &&
            op->glow_radius)
        {
            adjust_light_source(msp, op->glow_radius);
        }
    }

    OBJECT_UPDATE_UPD(op, UPD_FACE | UPD_ANIM);
}

void turn_off_light(object_t *op)
{
    msp_t *msp = (op->map) ? MSP_KNOWN(op) : NULL;

    if (msp &&
        op->glow_radius)
    {
        adjust_light_source(msp, -(op->glow_radius));
    }

    /* Simple case for map light sources (non-appliable) */
    /* TODO: ATM non-system object light sources, such as open flames, will
     * continue to burn but emit no light. I'll fix this soon.
     *
     * -- Smacky 20160923 */
    if(op->type == LIGHT_SOURCE)
    {
        op->last_sp = op->glow_radius;
        op->glow_radius = 0;
        return;
    }

    CLEAR_FLAG(op, FLAG_APPLIED);
    CLEAR_FLAG(op, FLAG_CHANGING);
    if (op->other_arch && op->other_arch->clone.subtype & 1)
    {
        op->animation_id = op->other_arch->clone.animation_id;
        SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
    }
    else
    {
        CLEAR_FLAG(op, FLAG_ANIMATE);
        op->face = op->arch->clone.face;
    }
    /* CLEAR_FLAG(op,FLAG_ANIMATE);
       op->face = op->arch->clone.face;
     */
    op->glow_radius = 0;
    OBJECT_UPDATE_UPD(op, UPD_FLAGS | UPD_FACE | UPD_ANIM);
}

// this is called for players and monsters applying map objects, monster also handle applying things in their inventory same like this is on map
void apply_light_on_map(object_t *who, object_t *op)
{
    /* Lights with no_fix_player 1 cannot be lit/extinguished by applying them
     * -- to prevent players buggering about with map design and puzzles. */
    if (QUERY_FLAG(op, FLAG_NO_FIX_PLAYER)) // FLAG_NO_APPLY would be better but there is no arch attribute
    {
        if (!(QUERY_FLAG(op, FLAG_NO_PICK)))
            LOG(llevBug, "BUG:: %s:apply_light_on_map(): Pickable applyable light source flagged as no_apply!\n",
                         __FILE__);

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
    if (!op->last_sp)
    {
        ndi(NDI_UNIQUE, 0, who, "%s can't be lit.",
            query_name(op, who, ARTICLE_DEFINITE, 0));
        return;
    }

    if (!op->glow_radius)
    {
        if (op->last_eat) /* we have a non permanent source */
        {
            if (!op->stats.food) /* if not permanent, this is "filled" counter */
            {
                /* no food charges, we can't light it up-
                * Note that light sources with other_arch set
                * are non rechargable lights - like torches.
                * they destroy
                */
                // empty lamps
                ndi(NDI_UNIQUE, 0, who, "You must first refill or recharge %s.",
                  query_name(op, who, ARTICLE_DEFINITE, 0));
                return;
            }
        }

        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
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
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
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
 // we allow also to apply burned out torches/empty lamps (so this logic can apply all TYPE_LIGHT_APPLY items)
void apply_light(object_t *who, object_t *op)
{
    player_t *pl = CONTR(who);
    object_t *tmp;

    if (!op->env || op->env->type != PLAYER )
    {
        LOG(llevBug, "WARNING:: %s: apply_light(): Function is called with no player envelope. Redirect to apply_light_on_map.\n",__FILE__);
        apply_light_on_map(who, op);
        return;
    }

    if (!pl)
    {
        // accessing a player inventory without a valid player object?
        // this should be better checked outside this function, we refuse to work
        LOG(llevBug, "BUG:: %s:apply_light(): CONTR(who) is NULL!\n", __FILE__);
        return;
    }

    if (QUERY_FLAG(op, FLAG_APPLIED))
    {
        if (QUERY_FLAG(op, FLAG_CURSED) || QUERY_FLAG(op, FLAG_DAMNED))
        {
            ndi(NDI_UNIQUE, 0, who, "No matter how hard you try, you just can't remove %s!",
                                 query_name(op, who, ARTICLE_DEFINITE, 0) );
            return;
        }

        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS);
            return;
        }

        if (op->glow_radius)
        {
            ndi(NDI_UNIQUE, 0, who, "You extinguish %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));
            turn_off_light(op);
        }
        else
        {
            ndi(NDI_UNIQUE, 0, who, "You unapply %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));
            CLEAR_FLAG(op, FLAG_APPLIED);
            OBJECT_UPDATE_UPD(op, UPD_FLAGS);
        }
        FIX_PLAYER(who ,"apply light - unapply (extinguish)");
    }
    else
    {
        // when "not" burned out and not glowing and (not permanent light or fuel exits) then we turn on instead of apply
        if (op->last_sp && !op->glow_radius && (!op->last_eat || op->stats.food))
        {
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
                return;

            ndi(NDI_UNIQUE, 0, who, "You light %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));
            turn_on_light(op);
            // we need fix player here?, we only turn on light source in player inventory?
            // but I have seen that timer also calls a fix player for all my 20 test lamps when "fueled" out
            // I let it in for the moment, I am now on 2 days to clean this, don't want to read deeper, if we really need fixplayer here
            FIX_PLAYER(who ,"apply light - turn on light");
        }
        else // apply it
        {
            // we have something on PLAYER_EQUIP_ITEM slot?
            if (tmp=pl->equipment[PLAYER_EQUIP_ITEM])
            {
                if (QUERY_FLAG(tmp, FLAG_CURSED) || QUERY_FLAG(tmp, FLAG_DAMNED))
                {
                    ndi(NDI_UNIQUE, 0, who,
                        "No matter how hard you try, you just can't remove %s!",
                         query_name(tmp, who, ARTICLE_DEFINITE, 0) );
                    return;
                }

                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
                {
                    OBJECT_UPDATE_UPD(who, UPD_FLAGS);
                    return;
                }

                // this message makes only sense if we remove a glowing light source from this slot
                // also no reason to call turn_off_light when we have glow_radius==0
                if (tmp->type == TYPE_LIGHT_APPLY && tmp->glow_radius)
                {
                    turn_off_light(tmp);
                    if (tmp->msg)
                        ndi(NDI_UNIQUE, 0, who, "%s", tmp->msg);
                    else
                        ndi(NDI_UNIQUE, 0, who, "You extinguish %s.",
                            query_name(tmp, who, ARTICLE_DEFINITE, 0));
                }
                else
                {
                    CLEAR_FLAG(tmp, FLAG_APPLIED);
                    OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
                }
            }

            if (op->glow_radius)
            {
                ndi(NDI_UNIQUE, 0, who, "You apply %s as your light source.",
                    query_name(op, who, ARTICLE_DEFINITE, 0));
            }
            else
            {
                ndi(NDI_UNIQUE, 0, who, "You apply %s.",
                    query_name(op, who, ARTICLE_DEFINITE, 0));
            }

            SET_FLAG(op, FLAG_APPLIED);
            if (QUERY_FLAG(op, FLAG_CURSED) || QUERY_FLAG(op, FLAG_DAMNED))
            {
                ndi(NDI_UNIQUE, 0, who, "Oops, it feels deadly cold!");
                SET_FLAG(op, FLAG_KNOWN_CURSED);
            }
            OBJECT_UPDATE_UPD(op, UPD_FLAGS);
            FIX_PLAYER(who ,"apply light - apply");
        }
    }
}

// this is split of apply item logic for new TYPE_ITEM (75) on same slot
// we produce redundancy here, but lets focus first on the split and later we can optimize code
void apply_item(object_t *who, object_t *op)
{
    player_t *pl = CONTR(who);
    object_t *tmp;

    if (!op->env || op->env->type != PLAYER )
    {
        LOG(llevBug, "BUG:: %s: apply_item(): Function is called with no player envelope.\n",__FILE__);
        return;
    }

    if (!pl)
    {
        // accessing a player inventory without a valid player object?
        // this should be better checked outside this function, we refuse to work
        LOG(llevBug, "BUG:: %s: apply_item(): CONTR(who) is NULL!\n", __FILE__);
        return;
    }

    if (QUERY_FLAG(op, FLAG_APPLIED))
    {
        if (QUERY_FLAG(op, FLAG_CURSED) || QUERY_FLAG(op, FLAG_DAMNED))
        {
            ndi(NDI_UNIQUE, 0, who, "No matter how hard you try, you just can't remove %s!",
               query_name(op, who, ARTICLE_DEFINITE, 0) );
            return;
        }

        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
        {
            OBJECT_UPDATE_UPD(who, UPD_FLAGS);
            return;
        }

        ndi(NDI_UNIQUE, 0, who, "You unapply %s.",
            query_name(op, who, ARTICLE_DEFINITE, 0));
        CLEAR_FLAG(op, FLAG_APPLIED);
        OBJECT_UPDATE_UPD(op, UPD_FLAGS);
        FIX_PLAYER(who ,"apply item - unapply");
    }
    else
    {
        if (op->env->type == PLAYER)
        {
            // we have something on PLAYER_EQUIP_ITEM slot?
            if (tmp=pl->equipment[PLAYER_EQUIP_ITEM])
            {
                if (QUERY_FLAG(tmp, FLAG_CURSED) || QUERY_FLAG(tmp, FLAG_DAMNED))
                {
                    ndi(NDI_UNIQUE, 0, who,
                        "No matter how hard you try, you just can't remove %s!",
                         query_name(tmp, who, ARTICLE_DEFINITE, 0) );
                    return;
                }

                if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, who, NULL, NULL, 0, 0, 0))
                {
                    OBJECT_UPDATE_UPD(who, UPD_FLAGS);
                    return;
                }

                // we share the slot with light sources, if there is something from this other type to unapply first, we need to handle this
                // this message makes only sense if we remove a glowing light source from this slot
                // also no reason to call turn_off_light when we have glow_radius==0
                if (tmp->type == TYPE_LIGHT_APPLY && tmp->glow_radius)
                {
                    turn_off_light(tmp);
                    if (tmp->msg)
                        ndi(NDI_UNIQUE, 0, who, "%s", tmp->msg);
                    else
                        ndi(NDI_UNIQUE, 0, who, "You extinguish %s.",
                            query_name(tmp, who, ARTICLE_DEFINITE, 0));
                }
                else
                {
                    CLEAR_FLAG(tmp, FLAG_APPLIED);
                    OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
                }
            }

            ndi(NDI_UNIQUE, 0, who, "You apply %s.",
                query_name(op, who, ARTICLE_DEFINITE, 0));

            SET_FLAG(op, FLAG_APPLIED);
            if (QUERY_FLAG(op, FLAG_CURSED) || QUERY_FLAG(op, FLAG_DAMNED))
            {
                ndi(NDI_UNIQUE, 0, who, "Oops, it feels deadly cold!");
                SET_FLAG(op, FLAG_KNOWN_CURSED);
            }
            OBJECT_UPDATE_UPD(op, UPD_FLAGS);
            FIX_PLAYER(who ,"apply light - apply");
        }
    }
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
    {
        return;
    }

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
        if ((IS_ARMOR(this) || IS_WEAPON(this) || IS_ARROW(this) || IS_DEVICE(this)) &&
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
    {
        amount = "fully";
    }
    else
    {
        amount = "partially";
    }

    decrease_ob_nr(nug, 1);
    ndi(NDI_UNIQUE, 0, op, "You %s repaired %s.", amount, item_name);

    // material_repair_item has a chance to permanently damage an item if its condition falls too low.
    if (orig_quality != item->item_quality)
    {
        ndi(NDI_UNIQUE, 0, op, "But no matter how hard you try, %s doesn't feel quite like it used to.", item_name);
    }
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
            if (!pl->rest_sitting)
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
            decrease_ob_nr(homestone, 1);
            (void)enter_map_by_name(pl->ob, pl->savebed_map, pl->orig_savebed_map, pl->bed_x, pl->bed_y, pl->bed_status);
            play_sound_player_only(pl, SOUND_TELEPORT, SOUND_NORMAL, 0, 0);

            // standup after teleport
            pl->rest_mode = pl->rest_sitting = 0;
            pl->resting_reg_timer = 0;

            // remove objects used by map logics, which should not stay in player inventory when homestoning
            clean_on_jump(op);
        }
    }
}
