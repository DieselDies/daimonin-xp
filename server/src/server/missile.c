/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001,2007 Michael Toennies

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

/* player throws a throw item (which are special arrows) */
float do_throw(object_t *op, int dir)
{
    float ticks;
    object_t *throw_arrow;
    player_t *pl = CONTR(op);
    map_t *m = op->map;
    sint16 x = op->x + OVERLAY_X(dir),
           y = op->y + OVERLAY_Y(dir);
    msp_t *msp = MSP_GET2(m, x, y);

    /* 2 things here prevent a throw:
    * you aimed at your feet, or you threw at a wall */
    if (!dir ||
        !msp ||
        MSP_IS_RESTRICTED(msp))
    {
        return 0;
    }

    /* Check bow slot for throwing ammo */

    throw_arrow = pl->equipment[PLAYER_EQUIP_BOW];
    if (!throw_arrow || throw_arrow->type != ARROW)
    {
        LOG(llevBug, "BUG: Range: no or no valid throw item (%s - %d).\n", op->name, dir);
        return 0;
    }

    // Sanity check for nrof == 0 (should not happen)
    if (throw_arrow->nrof == 0)
    {
        LOG(llevBug, "BUG: Range: throw item has nrof == 0 (%s).\n", op->name);
        return 0;
    }

    object_t *arrow_to_throw = NULL;
    int is_last = (throw_arrow->nrof == 1);

    if (is_last)
    {
        /*
         * The nrof-hack: Temporarily increase the stack count to 2 so get_split_ob
         * treats it like a normal stack. This prevents decrease_ob_nr from triggering
         * an automatic remove_ob from the environment while still linked in equipment.
         */
        throw_arrow->nrof++;
        arrow_to_throw = get_split_ob(throw_arrow, 1);
        throw_arrow->nrof--; /* Restore original count; the base item stays in the slot */
    }
    else
    {
        arrow_to_throw = get_split_ob(throw_arrow, 1);
    }

    if (!arrow_to_throw)
    {
        LOG(llevBug, "BUG: Range: ammunition split error (%s).\n", op->name);
        return 0;
    }

    /* We have calculated everything in fixplayer; just shift back the client (*1000) integer format */
    ticks = 0.001f * pl->dist_action_time;
    // LOG(llevDebug, "AC-TICKS: item %s ->%f.\n", STRING_OBJ_NAME(bow), ticks);

    if (ticks < 0.5f) /* Sanity check */
    {
        LOG(llevDebug, "ACBUG: ticks < 0.5.\n");
        ticks = 0.5f;
    }

    /* Create missile */
    create_missile(op, NULL, arrow_to_throw, dir);

    /* If this was the last piece of ammunition, clean up manually */
    if (is_last)
    {
        /*
         * Standard apply_equipment(..., AP_UNAPPLY) triggers NDI chat messages
         * ("You unready your...") and can fail on edge cases.
         * We manually clear flags, reset the slot pointer, and remove the object quietly.
         */

        CLEAR_FLAG(throw_arrow, FLAG_APPLIED);
        pl->equipment[PLAYER_EQUIP_BOW] = NULL;
        remove_ob(throw_arrow); /* Safe to remove now since equipment slot is cleared */

        FIX_PLAYER(op, "do_throw_last_ammo");
    }

    return ticks;
}

/*
 *  Player fires a bow.
 */
float fire_bow(object_t *op, int dir)
{
    float ticks;
    object_t *bow, *arrow;
    player_t *pl = CONTR(op);
    map_t *m = op->map;
    sint16 x = op->x + OVERLAY_X(dir),
           y = op->y + OVERLAY_Y(dir);
    msp_t *msp = MSP_GET2(m, x, y);

    /* 2 things here prevent a throw:
    * you aimed at your feet, or you threw at a wall */
    if (!dir ||
        !msp ||
        MSP_IS_RESTRICTED(msp))
    {
        return 0;
    }

    /* Check bow */
    bow = pl->equipment[PLAYER_EQUIP_BOW];
    if (!bow || bow->type != BOW)
    {
        LOG(llevBug, "BUG: Range: bow without activated bow (%s - %d).\n", op->name, dir);
        return 0;
    }

    if (!bow->race || !bow->item_condition)
    {
        ndi(NDI_UNIQUE, 0, op, "Your %s is broken.", bow->name);
        return 0;
    }

    object_t *amun = pl->equipment[PLAYER_EQUIP_AMUN];
    if (!amun)
    {
        ndi(NDI_UNIQUE, 0, op, "NO AMUN\n");
        return 0;
    }

    if (amun->nrof == 0)
    {
        LOG(llevBug, "BUG: Range: ammunition has nrof == 0 (%s).\n", op->name);
        return 0;
    }

    arrow = NULL;
    int is_last = (amun->nrof == 1);

    if (is_last)
    {
        /*
         * The nrof-hack: Temporarily increase the stack count to 2 so get_split_ob
         * treats it like a normal stack. This prevents decrease_ob_nr from triggering
         * an automatic remove_ob from the environment while still linked in equipment.
         */
        amun->nrof++;
        arrow = get_split_ob(amun, 1);
        amun->nrof--; /* Restore original count; the base item stays in the slot */
    }
    else
    {
        arrow = get_split_ob(amun, 1);
    }

    if (!arrow) /* || arrow->subtype != bow->subtype */
    {
        LOG(llevBug, "BUG: Range: ammunition split error (%s).\n", op->name);
        return 0;
    }

    /* We have calculated everything in fixplayer; just shift back the client (*1000) integer format */
    ticks = 0.001f * pl->dist_action_time;
    // LOG(llevDebug, "AC-TICKS: item %s ->%f.\n", STRING_OBJ_NAME(bow), ticks);

    if (ticks < 0.5f) /* Sanity check */
    {
        LOG(llevDebug, "ACBUG: ticks < 0.5.\n");
        ticks = 0.5f;
    }

    /* Create missile */
    create_missile(op, bow, arrow, dir);

    /* If this was the last piece of ammunition, clean up manually */
    if (is_last)
    {
        /*
         * Standard apply_equipment(..., AP_UNAPPLY) triggers NDI chat messages
         * ("You unready your...") and can fail on edge cases.
         * We manually clear flags, reset the slot pointer, and remove the object quietly.
         */

        CLEAR_FLAG(amun, FLAG_APPLIED);
        pl->equipment[PLAYER_EQUIP_AMUN] = NULL;
        remove_ob(amun); /* Safe to remove now since equipment slot is cleared */

        FIX_PLAYER(op, "fire_bow_last_ammo");
    }

    return ticks;
}

/* Find an arrow in the inventory and after that
 * in the right type container (quiver). Pointer to the
 * found object is returned. */
object_t *find_arrow(object_t *op, const char *type)
{
    object_t *this,
           *next,
           *that=NULL;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (!that &&
            this->type == CONTAINER &&
            this->race == type &&
            QUERY_FLAG(this, FLAG_APPLIED))
        {
            that = find_arrow(this, type);
        }
        else if (this->type == ARROW &&
                 this->race == type)
        {
            return this;
        }
    }

    return that;
}

/* setup the missile (arrow) stats basing on the owner (the object which fires the missile)
 * This is used from player and monsters. */
object_t *create_missile(object_t * const owner, const object_t * const bow, object_t * const missile, const int dir)
{
    object_t * const arrow = missile;

    set_owner(arrow, owner);
    SET_ANIMATION(arrow, (NUM_ANIMATIONS(arrow) / NUM_FACINGS(arrow)) * dir);

    /* backup the original data of the arrow */
    arrow->stats.maxhp = arrow->stats.wc; /* save original wc and dam */
    arrow->stats.hp = arrow->stats.dam; /* will be put back in fix_arrow() */
    arrow->stats.sp = arrow->last_sp; /* how long the arrow is flying */

    if (owner->type == PLAYER)
    {
        if (!owner->chosen_skill) /* sanity check */
        {
            LOG(llevNoLog, "create_missle: No chosen_skill for player %s\n", STRING_OBJ_NAME(owner));
            return NULL;
        }

        // we calced this all in fixplayer, no need to calc everything twice
        // for sure we have not good storage to store distance wc/dmg and can only use pl object atm
        // todo we should add dist_wc and dist_dam in our objects
        // then we can also go for nice splits on guilds and gear
        // atm its still unnessary back math to get the values we need from pl object
        // pl->dist_wc
        // pl->dist_action_time is shifted by *1000
        // pl->dist_dps (this is shifted by *10 and also divided by player speed

        player_t *pl = CONTR(owner);
        arrow->stats.wc = pl->dist_wc;
        arrow->stats.dam = (sint16)((0.1f * pl->dist_dps) * (0.001f * pl->dist_action_time));

        // calc range
        if (bow)
        {
            arrow->last_sp += bow->last_sp; // range bow, ammo
        }
        arrow->last_sp += owner->chosen_skill->last_sp; // and skill

        arrow->level = owner->chosen_skill->level;
    }
    else // non player
    {
        // this should be done in fixmonster and not here on every shoot
        // but need first distance wc and distance dam in our objects

        /* we have a bow object... adjust the arrow/missile values by it */
        if (bow)
        {
            /* our main values for archery are comming from the bow in B4 - we just add them to the arrow values */
            arrow->stats.wc += bow->stats.wc + bow->magic + arrow->magic;
            arrow->stats.dam += bow->stats.dam + bow->magic + arrow->magic;
            arrow->last_sp += bow->last_sp; /* no magic adjustment here */
        }

        arrow->level = owner->level;
        arrow->stats.wc += owner->stats.wc; // use monster wc for melee and for range, atm we have no other value

        arrow->stats.dam = (sint16) ((float) (arrow->stats.dam * LEVEL_DAMAGE(arrow->level)) / 10.0f );
    }

    if (arrow->stats.dam < 0)
        arrow->stats.dam = 0;

    /*LOG(llevNoLog, "create_missile(%d): range=%d dam:%d(%d) wc:%d(%d)\n",arrow->level, arrow->last_sp, arrow->stats.dam, arrow->stats.hp,
        arrow->stats.wc,arrow->stats.maxhp);*/

    arrow->stats.grace = arrow->last_sp; /* temp. buffer for "tiles to fly" */
    // arrow->stats.maxgrace = 60 + (RANDOM() % 12); /* reflection timer */

    SET_MULTI_FLAG(arrow, FLAG_FLYING);
    SET_FLAG(arrow, FLAG_IS_MISSILE);
    SET_FLAG(arrow, FLAG_FLY_ON);
    SET_FLAG(arrow, FLAG_WALK_ON);
    SET_FLAG(arrow, FLAG_NO_PICK);
    SET_FLAG(arrow, FLAG_NO_DROP);
    arrow->map = owner->map;
    arrow->direction = dir;
    arrow->x = owner->x;
    arrow->y = owner->y;

    arrow->speed_left = 0;
    arrow->speed = 1.0f;
    update_ob_speed(arrow);

    if (insert_ob_in_map(arrow, arrow->map, owner, 0))
    {
        play_sound_map(MSP_KNOWN(arrow), SOUND_THROW, SOUND_NORMAL);
        move_missile(arrow);
    }

    return arrow;
}

/* Move an arrow or thrown object along its course. */
void move_missile(object_t *op)
{
    object_t *hitter;
    map_t *m;
    sint16 x, y;
    msp_t  *msp;

    /* 1. Validation: Owner, Map & Lifespan Checks */
    if (!op->map)
    {
        LOG(llevBug, "BUG: Missile %s had no map.\n", STRING_OBJ_NAME(op));
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    if (!(hitter = get_owner(op)))
    {
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    // todo check if THROWN_OBJ is still working? we have everywhere the checks for, but nowhere active code building such an item with inv
    if (op->type == THROWN_OBJ)
    {
        if (op->inv == NULL)
            return;
    }

    if (op->last_sp <= 0)
    {
        stop_missile(op);
        return;
    }

    m = op->map;

    /* 2. Calculate next target square based on facing direction */
    x = op->x + OVERLAY_X(op->direction);
    y = op->y + OVERLAY_Y(op->direction);

    msp = MSP_GET2(m, x, y);

    if (!msp) // out of map
    {
        stop_missile(op);
        return;
    }

    /* 3. Unit Collision Check (Players / Monsters) */
    if (msp->flags & (MSP_FLAG_MONSTER | MSP_FLAG_PLAYER))
    {
        object_t *tmp, *next;

        FOREACH_OBJECT_IN_MSP(tmp, msp, next)
        {
            if (tmp->type != PLAYER && tmp->type != MONSTER)
                continue;

            /* Let friends fire through friends */
            if (tmp == hitter || get_friendship(hitter, tmp) >= FRIENDSHIP_HELP)
                continue;

            tag_t op_tag = op->count;

            /* Execute missile hit (Handles damage, piercing, unit reflection & stopping) */
            int result = hit_with_arrow(tmp, hitter, op);

            if (!OBJECT_VALID(op, op_tag))
            {
                return;
            }

            if (result == -1)
            {
                 op->direction = absdir(op->direction + 4); /* 180° turn */
                 op->state = 0;                             /* Reset animation frame */

        if (GET_ANIM_ID(op))
        {
            SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
        }
                /* Missile was reflected: stop processing forward movement for this tick! */
                /* Move the arrow on the field where we got reflected, but with changed animation(direction) */
                // so next move it will clean fly back to the spot we are atm.
                //remove_ob(op);
                //if (move_check_off(op, NULL, MOVE_FLAG_VANISHED) == MOVE_RETURN_SUCCESS)
                //{
                    //op->x = x;
                    //op->y = y;
                    op->last_sp = op->stats.grace;
                    //insert_ob_in_map(op, m, op, 0);
                //}
                return;
            }
        }
    }

    /* 4. Wall / Environment Collision Check */
    if (MSP_IS_RESTRICTED(msp))
    {
        if (!QUERY_FLAG(op, FLAG_REFLECTING))
        {
            /* Normal missile hits solid wall -> stop */
            stop_missile(op);
            return;
        }
        else
        {
            msp_t *msp_l, *msp_r;

            /* object is reflected */
            /* If one of the major directions (n,s,e,w), just reverse it */
            if (op->direction & 1)
            {
                op->direction = absdir(op->direction + 4);
            }
            else
            {
                m = op->map;
                x = op->x + OVERLAY_X(absdir(op->direction - 1));
                y = op->y + OVERLAY_Y(absdir(op->direction - 1));
                msp_l = MSP_GET2(m, x, y);
                m = op->map;
                x = op->x + OVERLAY_X(absdir(op->direction + 1));
                y = op->y + OVERLAY_Y(absdir(op->direction + 1));
                msp_r = MSP_GET2(m, x, y);

                if (MSP_IS_RESTRICTED(msp_l) &&
                    MSP_IS_RESTRICTED(msp_r))
                    op->direction = absdir(op->direction + 4);
                else if (MSP_IS_RESTRICTED(msp_l))
                    op->direction = absdir(op->direction + 2);
                else if (MSP_IS_RESTRICTED(msp_r))
                    op->direction = absdir(op->direction - 2);
            }

            /* Is the new direction also a wall?  If show, shuffle again */
            m = op->map;
            x = op->x + OVERLAY_X(absdir(op->direction));
            y = op->y + OVERLAY_Y(absdir(op->direction));
            msp = MSP_GET2(m, x, y);

            if (msp &&
                MSP_IS_RESTRICTED(msp))
            {
                m = op->map;
                x = op->x + OVERLAY_X(absdir(op->direction - 1));
                y = op->y + OVERLAY_Y(absdir(op->direction - 1));
                msp_l = MSP_GET2(m, x, y);
                m = op->map;
                x = op->x + OVERLAY_X(absdir(op->direction + 1));
                y = op->y + OVERLAY_Y(absdir(op->direction + 1));
                msp_r = MSP_GET2(m, x, y);

                if (!MSP_IS_RESTRICTED(msp_l))
                    op->direction = absdir(op->direction - 1);
                else if (!MSP_IS_RESTRICTED(msp_r))
                    op->direction = absdir(op->direction + 1);
                else
                {
                    /* is this possible? */
                    stop_missile(op);
                    return;
                }
            }
            /* update object image for new facing */
            /* many thrown objects *don't* have more than one face */
            if (GET_ANIM_ID(op))
                SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
        } /* object is reflected */
    } /* object ran into a wall */

    /* 5. Execution: Move missile to the target square (X, Y) */
    remove_ob(op);
    if (move_check_off(op, NULL, MOVE_FLAG_VANISHED) == MOVE_RETURN_SUCCESS)
    {
        op->x = x;
        op->y = y;
        op->last_sp--;
        insert_ob_in_map(op, m, op, 0);

    }
}

// if we want ever build a throwing missile should follow the target, we better put this in an separate function

// old code from above
/*
   if (op->stats.grace == 666)
    {
        // Experimental target throwing hack. Using bresenham line algo

        sint16 dx = op->stats.hp,
               dy = op->stats.sp;

        if (dx > dy)
        {
            if (op->stats.exp >= 0)
            {
                y = op->y + op->stats.maxsp;
                op->stats.exp -= dx;                           // same as fraction -= 2*dx
            }
            else
            {
                y = op->y;
            }

            x = op->x + op->stats.maxhp;
            op->stats.exp += dy;                           // same as fraction -= 2*dy
        }
        else
        {
            if (op->stats.exp >= 0)
            {
                x = op->x + op->stats.maxhp;
                op->stats.exp -= dy;
            }
            else
            {
                x = op->x;
            }

            y = op->y + op->stats.maxsp;
            op->stats.exp += dx;
        }
    }
*/

/* add/clear settings and flags to transform a flying missile to
 * a normal item again. Only called from stop_missile() now, which
 * is the only function to handle neutralizing missiles after
 * fired.
 */
static inline object_t * fix_stopped_missile(object_t *op)
{
    object_t *tmp;

    // every non arrow type would be merged to environment of op, old code had this excluded from plugin trigger and no drop checks
    // I keep it this way
    if (op->type != ARROW)
        return op;

    plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, op, NULL, NULL, NULL, 0, 0, 0, NULL);
    // todo we miss return handling and object validation after calling the event

    // this is atm the 100% case, ranged ammo vanish when shot
    if (QUERY_FLAG(op, FLAG_NO_DROP))
    {
        if (!QUERY_FLAG(op, FLAG_REMOVED))
        {
            remove_ob(op);
            move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        }
        return NULL;
    }

    // this is old code from the days where ranged ammo was falling to the ground when stopped
    // ...

    /* restore original values */
    op->last_sp = op->stats.sp;
    op->stats.wc = op->stats.maxhp;
    op->stats.dam = op->stats.hp;

    /* Reset these to default, so that CAN_MERGE will work properly */
    op->stats.grace = op->arch->clone.stats.grace;
    op->stats.maxgrace = op->arch->clone.stats.maxgrace;
    op->direction = op->arch->clone.direction;
    op->stats.sp = op->arch->clone.stats.sp;
    op->stats.hp = op->arch->clone.stats.hp;
    op->stats.maxhp = op->arch->clone.stats.maxhp;
    op->level = op->arch->clone.level;

    CLEAR_FLAG(op, FLAG_WALK_ON);
    CLEAR_FLAG(op, FLAG_FLY_ON);
    CLEAR_MULTI_FLAG(op, FLAG_FLYING);
    CLEAR_FLAG(op, FLAG_IS_MISSILE);

    /* food is a self destruct marker - that long the item will need to be destruct! */
    if ((!(tmp = get_owner(op)) || tmp->type != PLAYER) && op->stats.food && op->type == ARROW)
    {
        SET_FLAG(op, FLAG_IS_USED_UP);
        SET_FLAG(op, FLAG_NO_PICK);
        op->type = MISC_OBJECT; /* important to neutralize the arrow! */
        op->subtype = ARROW;  /* so we still can identify the arrow! */
        op->speed = 0.1f;
        op->speed_left = 0.0f;
    }
    else
    {
        if(QUERY_FLAG(&op->arch->clone, FLAG_NO_PICK))
            SET_FLAG(op, FLAG_NO_PICK);
        else
            CLEAR_FLAG(op, FLAG_NO_PICK);
        op->speed = 0;
    }

    update_ob_speed(op);

    op->face = op->arch->clone.face;
    op->owner = NULL; /* So that stopped arrows will be saved */
    OBJECT_UPDATE_UPD(op, UPD_FACE);
    return op;
}


/* stop_missile() - what to do when a non-living flying object
* has to stop. Sept 96 - I added in thrown object code in
* here too. -b.t.
*/
void stop_missile(object_t *op)
{
    play_sound_map(MSP_KNOWN(op), SOUND_DROP_THROW, SOUND_NORMAL);
    CLEAR_FLAG(op, FLAG_IS_MISSILE);

    if (!op->inv)
    {
        op = fix_stopped_missile(op);
        if (op)
            (void)merge_ob(op, NULL);
    }
    else // old code for THROWN_OBJ with inv
    {
        object_t *payload = op->inv;

        remove_ob(payload);
        move_check_off(payload, NULL, MOVE_FLAG_VANISHED);

        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, payload, NULL, NULL, NULL, 0, 0, 0, NULL);

        /* please note that the throw system >=B4 has no support for throw potions because
         * we apply now the throw items (which will invoke the potions...)
         */
        if (payload->type == POTION)
        {
            if (payload->stats.sp != SP_NO_SPELL && spells[payload->stats.sp].flags & SPELL_DESC_DIRECTION)
                cast_spell(payload, payload, payload->direction, payload->stats.sp, 1, spellPotion, NULL); /* apply potion ALWAYS fire on the spot the applier stands - good for healing - bad for firestorm */
        }
        else
        {
            clear_owner(payload);
            /* Gecko: if the script didn't put the payload somewhere else */
            if (!payload->env && QUERY_FLAG(payload, FLAG_STAND_STILL) && !OBJECT_FREE(payload))
            {
                payload->x = op->x;
                payload->y = op->y;
                insert_ob_in_map(payload, op->map, payload, 0);
            }
        }
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
    }
}


/* this is the old do_throw() code, using a payload object system.
* as useless for real, arrow based throw items as useful for throwing
* "non weapon items" like chairs or bottles.
* we will add it later to the game again when needed. */
#if 0
///* make_throw_ob() We construct the 'carrier' object in
//* which we will insert the object that is being thrown.
//* This combination  becomes the 'thrown object'. -b.t.
//*/
//static inline object_t * make_throw_ob(object_t *orig)
//{
//    object_t *toss_item   = NULL;
//
//    if (orig)
//    {
//        toss_item = get_object();
//        CLEAR_FLAG(orig, FLAG_APPLIED); /* in b4 throw/arrows are most times applied */
//        copy_object(orig, toss_item);
//        toss_item->type = THROWN_OBJ;
//        SET_FLAG(toss_item, FLAG_IS_MISSILE);
//        SET_FLAG(toss_item, FLAG_NO_PICK); /* you can *never* catch or pickup flying objects */
//        CLEAR_FLAG(toss_item, FLAG_CHANGING);
//        toss_item->stats.dam = 0; /* default damage */
//        insert_ob_in_ob(orig, toss_item);
//    }
//
//    return toss_item;
//}
//
//int do_throw(object_t *thrower, object_t *toss_item, int dir)
//{
//    int ticks;
//    object_t *left_cont, *throw_ob = toss_item, *left = NULL, *tmp_op;
//    tag_t   left_tag;
//    int     eff_str = 0, str = thrower->stats.Str, dam = 0, weight_f = 0;
//#if 0 /* disabled, see in the code */
//    int     target_throw    = 0;
//    rv_t target_vec;
//#endif
//    float   str_factor = 1.0f, load_factor = 1.0f, item_factor = 1.0f;
//
//    if (throw_ob == NULL)
//    {
//        if (thrower->type == PLAYER)
//            ndi(NDI_UNIQUE, 0, thrower, "You have nothing to throw.");
//        return 0;
//    }
//    if (QUERY_FLAG(throw_ob, FLAG_NO_DROP))
//    {
//        if (thrower->type == PLAYER)
//            ndi(NDI_UNIQUE, 0, thrower, "The gods won't let you throw that.");
//        return 0;
//    }
//
//    /* 2 things here prevent a throw:
//    * you aimed at your feet, or you threw at a wall
//    */
//    if (!dir || wall(thrower->map, thrower->x + OVERLAY_X(dir), thrower->y + OVERLAY_Y(dir)))
//    {
//        if (thrower->type == PLAYER)
//            ndi(NDI_UNIQUE, 0, thrower, "Something is in the way.");
//        return 0;
//    }
//
//    /* sometimes get_split_ob can't split an object (because thrower->nrof==0?)
//    * and returns NULL. We must use 'left' then
//    */
//
//    left = throw_ob; /* these are throwing objects left to the player */
//    left_cont = left->env;
//    left_tag = left->count;
//
//    /* split object will handle weight and/or removed item from player and inventory */
//    if(!(throw_ob = get_split_ob(throw_ob, 1)))
//        return 0; /* its a bug, get_split_ob() will LOG which one */
//
//    /* special case: throwing powdery substances like dust, dirt */
//    if (QUERY_FLAG(throw_ob, FLAG_DUST))
//    {
//        cast_dust(thrower, throw_ob, dir);
//        return 0;
//    }
//
//    toss_item = throw_ob; /* toss_item is our real throw item */
//
//    /* Gecko: disabled for now. Too much work to remove it, especially if it is accepted =) */
//#if 0
//    /* Experimental targetting throw hack */
//    if(! dir && thrower->type == PLAYER && OBJECT_VALID(CONTR(op)->target_ob, CONTR(op)->target_tag)) {
//        object_t *target = CONTR(op)->target_ob;
//        RV_GET_OBJ_TO_OBJ(op, target, &target_vec, RV_FLAG_DIAGONAL_D);
//        dir = target_vec.direction;
//        target_throw = 1;
//    } else
//        throw_ob->stats.grace = 0;
//#endif
//
//    /* Make a thrown object -- insert real object in a 'carrier' object.
//    * If unsuccessfull at making the "thrown_obj", we just reinsert
//    * the original object back into inventory and exit
//    */
//    if ((tmp_op = make_throw_ob(throw_ob)))
//        throw_ob = tmp_op;
//    else
//    {
//        insert_ob_in_ob(throw_ob, thrower);
//        return 0;
//    }
//
//    /* At some point in the attack code, the actual real object (thrower->inv or toss_item)
//    * becomes the hitter.  As such, we need to make sure that has a proper
//    * owner value so exp goes to the right place.
//    */
//    set_owner(throw_ob, thrower);
//    set_owner(throw_ob->inv, thrower);
//    throw_ob->direction = dir;
//    throw_ob->x = thrower->x;
//    throw_ob->y = thrower->y;
//
//    /* Gecko: disabled for now. Too much work to remove it, especially if it is accepted =) */
//#if 0
//    /* Experimental targetting throw hack */
//    if(target_throw) {
//        int dx = target_vec.distance_x; /* hp */
//        int dy = target_vec.distance_y; /* sp */
//        int stepx, stepy;           /* maxhp, maxsp */
//
//        if (dy < 0) { dy = -dy;  stepy = -1; } else { stepy = 1; }
//        if (dx < 0) { dx = -dx;  stepx = -1; } else { stepx = 1; }
//
//        throw_ob->stats.hp = dx << 1;
//        throw_ob->stats.sp = dy << 1;
//        throw_ob->stats.maxhp = stepx;
//        throw_ob->stats.maxsp = stepy;
//        throw_ob->stats.grace = 666; /* target-throw marker =) TODO: probably better to use ob->enemy instead */
//        if(dx > dy) { /* fraction */
//            throw_ob->stats.exp = (dy << 1) - dx;  /* same as 2*dy - dx */
//        } else {
//            throw_ob->stats.exp = (dx << 1) - dy;  /* same as 2*dx - dy */
//        }
//    }
//#endif
//
//    throw_ob->stats.wc = toss_item->stats.wc; /* we get the wc from the item */
//
//    if(thrower->type == PLAYER)
//    {
//        /* for players count in a skill adjustment for the wc */
//        throw_ob->stats.wc += thrower->chosen_skill->stats.wc;
//
//        /* the new damage code... we use the same as in fix_player for normal weapons */
//        throw_ob->stats.dam = (sint16) ((float) toss_item->stats.dam * LEVEL_DAMAGE(thrower->chosen_skill->level));
//
//        /* boni for throwing are 50% str + 50% dex (archery 100% dex, melee 100% str) */
//        throw_ob->stats.dam = (int)(((float)throw_ob->stats.dam *
//            (stat_bonus[thrower->stats.Str]/2.0f + stat_bonus[thrower->stats.Dex]/2.0f)) /10.0f);
//
//        /* thats the damage bonus from equipment like rings */
//        throw_ob->stats.dam += CONTR(thrower)->dam_bonus;
//        if (throw_ob->stats.dam < 0)
//            throw_ob->stats.dam = 0;
//    }
//    else
//    {
//        /* for mobs we simply get the mob level for the dmg adjustment */
//        throw_ob->stats.dam = (sint16) ((float) toss_item->stats.dam * LEVEL_DAMAGE(thrower->level));
//    }
//
//    throw_ob->stats.dam = (sint16)((float) throw_ob->stats.dam * ((float)toss_item->item_condition/100.0f)); /* and finally the item condition! (mob & players) */
//
//    ndi(NDI_UNIQUE, 0, thrower, "throwDAM: action_t=%d skill=%d dam:%d wc:%d",toss_item->last_grace, thrower->chosen_skill->last_grace, throw_ob->stats.dam, throw_ob->stats.wc);
//
//    ticks = toss_item->last_grace + thrower->chosen_skill->last_grace;
//    /* chance of breaking. Proportional to force used and weight of item */
//    throw_ob->stats.food = 0;
//    //throw_ob->stats.food = (dam / 2) + (throw_ob->weight / 60000);
//
//    if (QUERY_FLAG(toss_item, FLAG_IS_THROWN))
//    {
//        throw_ob->stats.grace = throw_ob->last_sp;
//        throw_ob->stats.maxgrace = 60 + (RANDOM() % 12);
//
//        /* only throw objects get directional faces */
//        if (GET_ANIM_ID(throw_ob) && NUM_ANIMATIONS(throw_ob))
//            SET_ANIMATION(throw_ob, (NUM_ANIMATIONS(throw_ob) / NUM_FACINGS(throw_ob)) * dir);
//
//    }
//
//    /* Gecko: Had to make sure the thrown object inherited event objects */
//    if(plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_THROW, toss_item, thrower, NULL, NULL, 0, 0, 0))
//        return ticks; /* TODO: needs testing */
//
//    throw_ob->speed = 1.0f;
//    throw_ob->speed_left = 0;
//    update_ob_speed(throw_ob);
//    throw_ob->map = thrower->map;
//
//    SET_MULTI_FLAG(throw_ob, FLAG_FLYING);
//    SET_FLAG(throw_ob, FLAG_FLY_ON);
//    SET_FLAG(throw_ob, FLAG_WALK_ON);
//    SET_FLAG(throw_ob, FLAG_NO_PICK);
//
//    play_sound_map(MSP_KNOWN(thrower), SOUND_THROW, SOUND_NORMAL);
//
//    if (insert_ob_in_map(throw_ob, thrower->map, thrower, 0))
//        move_missile(throw_ob);
//
//    return ticks;
//}
#endif
