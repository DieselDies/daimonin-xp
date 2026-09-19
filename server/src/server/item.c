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

static object_t *ThingDeclare(object_t *ownr, object_t *what, sint32 level, uint32 mask, objectlink_t *list);
static object_t *ThingCanReach(object_t *who, object_t *what);
static object_t *ThingCanPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof);
static object_t *ThingPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof, object_t *from, object_t *to);
static object_t *ThingCanDiscard(object_t *who, object_t *what);
static object_t *ThingNoDiscardContainer(object_t *who, object_t *what);

/* Iteratively called by thing_declare() which handles the structural loops.
 * Adds each successfully declared object to a linked list for post-processing. */
static object_t *ThingDeclare(object_t *ownr, object_t *what, sint32 level, uint32 mask, objectlink_t *list)
{
    sint32 ok = 0;
    int full_update_needed = 0;

    if (QUERY_FLAG(what, FLAG_UNIDENTIFIABLE))
    {
        return NULL;
    }

    if (level < what->level || level < what->item_level)
    {
        // only THING_DECLARE_BIT_IDENTIFIED on unindentified items is triggering a to high level ndi
        // detect magic/curse must stay silent to not reveal a to high level magical/cursed item by text message
        if (ownr->type == PLAYER && (mask & THING_DECLARE_BIT_IDENTIFIED) && !QUERY_FLAG(what, FLAG_IDENTIFIED))
        {
            ndi(NDI_UNIQUE, 0, ownr, "%s %s too high level!",
                query_name(what, ownr, ARTICLE_INDEFINITE, 0),
                (what->nrof > 1) ? "are" : "is");
        }
        return NULL;
    }

    // --- 1. REMOVE FLAGS ---
    // not used by code, making an idenfied item unidentified for what?
    // remove damned/curse we have remove_curse(), what can handle also unapply cursed/damned stuff
    // making a magic item non magic is currently also not implemented in code
    if (mask & THING_DECLARE_BIT_REMOVE)
    {
        if ((mask & (THING_DECLARE_BIT_MAGICAL | THING_DECLARE_BIT_IDENTIFIED)) && QUERY_FLAG(what, FLAG_IS_MAGICAL))
        {
            CLEAR_FLAG(what, FLAG_IS_MAGICAL);
            CLEAR_FLAG(what, FLAG_KNOWN_MAGICAL);
            ok = 1;
        }

        if ((mask & (THING_DECLARE_BIT_DAMNED | THING_DECLARE_BIT_IDENTIFIED)) && (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED)))
        {
            CLEAR_FLAG(what, FLAG_CURSED);
            CLEAR_FLAG(what, FLAG_DAMNED);
            CLEAR_FLAG(what, FLAG_KNOWN_CURSED);
            ok = 1;
        }

        if ((mask & THING_DECLARE_BIT_IDENTIFIED) && QUERY_FLAG(what, FLAG_IDENTIFIED))
        {
            CLEAR_FLAG(what, FLAG_IDENTIFIED);
            ok = 1;
        }
    }

    // --- 2. BECOME FLAGS (Theoretical Correct Implementation) ---
    // Note: Currently unused in live server code, but maintained for logical consistency.
    if (mask & THING_DECLARE_BIT_BECOME)
    {
        // Item becomes magical
        if ((mask & THING_DECLARE_BIT_MAGICAL && !QUERY_FLAG(what, FLAG_IS_MAGICAL)))
        {
            SET_FLAG(what, FLAG_IS_MAGICAL);
            ok = 1;
        }

        // Item becomes cursed/damned (handled separately to prevent partial-state lockouts)
        if (mask & (THING_DECLARE_BIT_DAMNED))
        {
            if (!QUERY_FLAG(what, FLAG_CURSED))
            {
                SET_FLAG(what, FLAG_CURSED);
                ok = 1;
            }
            if (!QUERY_FLAG(what, FLAG_DAMNED))
            {
                SET_FLAG(what, FLAG_DAMNED);
                ok = 1;
            }
        }

        // Item becomes identified (Redundant with DETECT, but logically valid here)
        if ((mask & THING_DECLARE_BIT_IDENTIFIED) && !QUERY_FLAG(what, FLAG_IDENTIFIED))
        {
            SET_FLAG(what, FLAG_IDENTIFIED);
            ok = 1;
            full_update_needed = 1;
        }
    }

    // 3. DETECT
    // called by spell util for spells SP_DETECT_MAGIC, SP_DETECT_CURSE and SP_IDENTIFY
    // also called by deprecated flagged lua function GameObject_IdentifyItem
    // lua smith is triggering the above spells
    if ((mask & THING_DECLARE_BIT_DETECT))
    {
        if ((mask & (THING_DECLARE_BIT_MAGICAL | THING_DECLARE_BIT_IDENTIFIED)) && QUERY_FLAG(what, FLAG_IS_MAGICAL) && !QUERY_FLAG(what, FLAG_KNOWN_MAGICAL))
        {
            SET_FLAG(what, FLAG_KNOWN_MAGICAL);
            ok = 1;
        }

        if ((mask & (THING_DECLARE_BIT_DAMNED | THING_DECLARE_BIT_IDENTIFIED)) && (QUERY_FLAG(what, FLAG_CURSED) || QUERY_FLAG(what, FLAG_DAMNED)) && !QUERY_FLAG(what, FLAG_KNOWN_CURSED))
        {
            SET_FLAG(what, FLAG_KNOWN_CURSED);
            ok = 1;
        }

        if ((mask & THING_DECLARE_BIT_IDENTIFIED) && !QUERY_FLAG(what, FLAG_IDENTIFIED))
      	{
            SET_FLAG(what, FLAG_IDENTIFIED);
            ok = 1;
            full_update_needed = 1;
        }
    }

    if (ok)
    {
        objectlink_t *link = objectlink_get(OBJLNK_FLAG_OB);

        link->objlink.ob = what;
        (void)objectlink_link(&list, NULL, NULL, list, link); // FIFO

        // with protocol changes 11.0(server sending some info's only for identified items) OBJECT_UPDATE_UPD would be to less info
        if (full_update_needed)
        {
            OBJECT_UPDATE_INS(what);
        }
        else
        {
            OBJECT_UPDATE_UPD(what, UPD_FLAGS);
        }
        return what;
    }

    return NULL;
}

/* ThingCanReach() ascertains if what is close enough that who can touch it. That
 * means what must be either (in a container) in who's inventory or (in a
 * container) on the same map square as who -- see below for some exceptions to
 * this basic rule.
 *
 * The return is NULL is what is not in reach of who or, if it is, an object
 * which is one of: what if what is directly on a map; a player or monster
 * (which may be who) if what is (in a container) in that creature's inv; a
 * container which is directly on a map.
 *
 * If who is a player sent a ndi message when what is out of reach. */
static object_t *ThingCanReach(object_t *who, object_t *what)
{
    object_t *e;

    /* A what that has yet to be inserted anywhere is always reachable. */
    if (!QUERY_FLAG(what, FLAG_INSERTED))
    {
        return what;
    }

    // Set e to the outermost environment of what.
    for (e = what; e->env; e = e->env);

    // if target is not ourself and we are not on same level (ground or flying)
    /* TODO: This makes no distinction between flying/levitating. */
    if (e != who &&
        IS_AIRBORNE(who) != IS_AIRBORNE(e))
    {
        if (who->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, who, "%s is floating out of your reach!",
                query_name(what, who, ARTICLE_DEFINITE, 0));
        }

        return NULL;
    }
    /* SAs can reach things in other creature's invs (including in containers in those invs).
     * All others can only fiddle with themselves, unless e is actively giving. */
    if (e->type == PLAYER ||
        e->type == MONSTER && e != what)
    {
        if (e != who &&
            !QUERY_FLAG(e, FLAG_IS_GIVING) &&
            !(GET_GMASTER_MODE(who) & GMASTER_MODE_SA))
        {
            e = NULL;
        }
    }
    /* SAs can reach things in any container (open or closed). For convenience so can monsters.
    Other players are limited to their linked container or their marked container. */
    else if (e->type == CONTAINER && e != what)
    {
        if (who->type == PLAYER &&
            !(CONTR(who)->gmaster_mode & GMASTER_MODE_SA) &&
            e != CONTR(who)->container)
        {
            e = NULL;
        }
    }

    /* If e does not point to who and is not giving, it must be directly on
     * a map so check that it occupies the same space as who. */
    if (e &&
        e != who &&
        !QUERY_FLAG(e, FLAG_IS_GIVING))
    {
        if (e->map != who->map ||
            e->x != who->x ||
            e->y != who->y)
        {
            e = NULL;
        }
    }

    if (!e &&
        who->type == PLAYER)
    {
        ndi(NDI_UNIQUE, 0, who, "%s is out of your reach!",
            query_name(what, who, ARTICLE_DEFINITE, 0));
    }

    return e;
}

/* ThingCanPickUp() determines if who can pick up (if appropriate, nrof *) what
 * (into where if not NULL)>
 *
 * The return is what if who can pick it up, or NULL if who can't.
 *
 * If who is a player an ndi is sent to the player when what can't be picked up. */
static object_t *ThingCanPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof)
{
    sint32 weight;

    /* Picking up players would cause mayhem so it's not allowed. */
    if (what->type == PLAYER)
    {
        if (who->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, who, "%s really would not like being picked up!",
                QUERY_SHORT_NAME(what, who));
        }

        return NULL;
    }

    /* Multiparts are absolute no-nos because the server cannot cope with such
     * objects having an environment. Also it would be logically ridiculous to
     * have such physically large objects being pocketed. */
    /* TODO: This restriction will be lifted fo gmaster wiz players. */
    if (what->more ||
        what->head)
    {
        if (who->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, who, "%s %s too large for you to pick up!",
                query_name(what, who, ARTICLE_DEFINITE, 0),
                (what->nrof > 1) ? "are" : "is");
        }

        return NULL;
    }

    /* Normal players and mobs cannot pick up these items but MW/MM/SAs can. */
#ifdef DAI_DEVELOPMENT_CONTENT
    if (!(GET_GMASTER_MODE(who) & (GMASTER_MODE_MW | GMASTER_MODE_MM | GMASTER_MODE_SA)))
#else
    if (!(GET_GMASTER_MODE(who) & (GMASTER_MODE_MM | GMASTER_MODE_SA)))
#endif
    {
        /* If what is somebody else's ego item then who can't pick it up. */
        if (egoitem_check(who, what, 1) != 0)
        {
            return NULL;
        }

        /* No_picks can't be picked up. */
        if (QUERY_FLAG(what, FLAG_NO_PICK) ||
        /* If you can't see it, you can't pick it up. */
            IS_NORMAL_INVIS_TO(what, who))
        {
            if (who->type == PLAYER)
            {
                ndi(NDI_UNIQUE, 0, who, "%s %s not something you can pick up!",
                    query_name(what, who, ARTICLE_DEFINITE, 0),
                    (what->nrof > 1) ? "are" : "is");
            }

            return NULL;
        }

        object_t *env = what->env; // first env, could be container or player
        object_t *from; // last env, is player if we picked up from a player container inside a player
        for (from = what; from->env; from = from->env)
        {
            ;
        }

        /* When what is not already in (a container in) who's inv, check who can lift it. */
        if (from != who) // extern pickup to who
        {
            sint32 who_limit = (who->type == PLAYER) ?
                (sint32)CONTR(who)->weight_limit :
                ((who->weight_limit > 0) ? who->weight_limit : 20000);

            weight = WEIGHT_OVERALL_NROF(what, nrof);

            if (who_limit < who->carrying + weight)
            {
                if (who->type == PLAYER)
                {
                    // temporary overwrite what->nrof with nrof to call query_name with the nrof we want
                    uint32 tmp_nrof = what->nrof;
                    what->nrof = nrof;
                    ndi(NDI_UNIQUE, 0, who, "%s %s too heavy to pick up!",
                        query_name(what, who, ARTICLE_DEFINITE, 0),
                        (what->nrof > 1) ? "are" : "is");
                    what->nrof = tmp_nrof;
                }

                return NULL;
            }
        }
        else // intern "pickup"(transfer) "to"(in) who
        {
            // transfer from a player container to player root
            // we need to check the container weight reduction

            if (env && env->weapon_speed != 1.0f) // only do the math when a container is non normal
            {
                sint32 weight = WEIGHT_OVERALL_NROF(what, nrof);

                sint32 who_limit = (who->type == PLAYER) ?
                    (sint32)CONTR(who)->weight_limit :
                    ((who->weight_limit > 0) ? who->weight_limit : 20000);

                // Magic container: Item loses its weight reduction when moved to root inventory.
                // We only add the *difference* (the lost discount) to the player's carrying weight.
                sint32 effective_weight_delta = weight - (sint32)((float)weight * env->weapon_speed);

                if (who_limit < who->carrying + effective_weight_delta)
                {
                    if (who->type == PLAYER)
                    {
                        uint32 tmp_nrof = what->nrof;
                        what->nrof = nrof;
                        ndi(NDI_UNIQUE, 0, who, "%s %s too heavy to take out of the container!",
                            query_name(what, who, ARTICLE_DEFINITE, 0),
                            (what->nrof > 1) ? "are" : "is");
                        what->nrof = tmp_nrof;
                    }

                    return NULL;
                }
            }
        }

        /*
         * If the item is ALREADY in the actor's inventory and currently APPLIED/EQUIPPED,
         * it means the actor is moving equipped gear into an open container.
         * We MUST unapply/unequip it first to clear slot pointers / flags and trigger fix player/monster.
         *
         * Note: We ONLY do this for items inside 'who' (what->env == who).
         * Items on the ground (what->env == NULL) or in ground containers are never 'equipped'.
         */
        if (what->env == who && QUERY_FLAG(what, FLAG_APPLIED))
        {
            if (who->type == PLAYER)
            {
                /*
                 * Try to unapply/unequip the item.
                 * If apply_equipment returns non-zero, unapplying failed (e.g. CURSED/DAMNED item, or script canceled).
                 * We MUST ABORT putting the item into the container!
                 */
                if (apply_equipment(who, what, AP_UNAPPLY) != 0)
                {
                    return NULL; /* Item stays equipped and in inventory */
                }
            }
            else
            {
                /* Monster path (theoretically code)*/
                if (apply_equipment_monster(who, what, AP_UNAPPLY) != 0)
                {
                    return NULL;
                }
            }
        }
    }

    return what;
}

/* ThingPickUp() is the business end of picking up an object -- see thing_pick_up(). */
// who is mostly the player, but could also be a monster or an other object allowed to pickup things
// what is the object we want to pickup
// who and what can't be NULL
// where is object we want to pick up in, if where is NULL we look for an applied player container
// but only when from != who, means we search only where, when from is outside
// from != who means, we pickup from outside, also for from == NULL
// to != who means, we pickup to outside, also for to == NULL
// if we don't find an applied container where is still NULL, this means we pick up to player inv
static object_t *ThingPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof, object_t *from, object_t *to)
{
    player_t   *pl = (who->type == PLAYER) ? CONTR(who) : NULL;
    msp_t *msp;
    sint32 weight;

    // if from is outside who and we have no where, look if who has a container applied
    if (!where &&
        from != who)
    {
        object_t *this, *next;
        sint32  extra_weight = WEIGHT_OVERALL(what);

        // search for applied container
        FOREACH_OBJECT_IN_OBJECT(this, who, next)
        {
            if (this->type == CONTAINER &&
                QUERY_FLAG(this, FLAG_APPLIED))
            {
                where = this;
                break;
            }
        }
    }

    if (!ThingCanPickUp(who, what, where, nrof)) // who can't pickup what
    {
        return NULL;
    }

    if (!where) // pickup to who's inv
    {
        if (what->type == CONTAINER) // container need to be unlinked
        {
            /*
             * NOTE: container_unlink_all() triggers a map update (face/anim) for the closed container.
             * If a full pickup succeeds right after, this extra map update is technically redundant
             * before the object gets removed from the map.
             *
             * However, we MUST NOT suppress it (e.g. via FLAG_NO_SEND): subsequent plugin events
             * may cancel the pickup. If that happens, the container remains
             * on the ground and clients need the visual update showing it was closed.
             */

            // TODO: find a better solution, because in 99.9% its a normal pickup we are redundant.
            // But this need a rethinking and cleaning of the plugin implementation.
            container_unlink_all(what);
        }
    }
    else // try put what in where
    {
        // corpses can take other containers and have no race check
        if ((where->subtype & 1) != SUBTYPE_CONTAINER_CORPSE) // no corpse
        {
            if (what->type == CONTAINER) // container in container is invalid
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "Containers can't be put in other containers!");
                }
                return NULL;
            }
            else if (where->race &&
                     where->race != what->race) // incompatible race
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "Only ~%s~ can be put into %s!",
                        where->race, query_name(where, who, ARTICLE_DEFINITE, 0));
                }
                return NULL;
            }
        }

        weight = WEIGHT_OVERALL_NROF(what, nrof);

        /* TODO: If nrof > 1 perhaps split what to fit? */
        if (where->weight_limit < where->carrying + weight) // enough space to fit?
        {
            if (pl)
            {
                // temporary overwrite what->nrof with nrof to call query_name with the nrof we want
                uint32 tmp_nrof = what->nrof;
                what->nrof = nrof;
                ndi(NDI_UNIQUE, 0, who, "%s %s too heavy to fit in %s!",
                   query_name(what, who, ARTICLE_DEFINITE, 0),
                   (nrof > 1) ? "are" : "is",
                   query_name(where, who, ARTICLE_DEFINITE, 0));
                what->nrof = tmp_nrof;
            }

            return NULL;
        }

        // unlit light source before storing it on container
        if (what->type == TYPE_LIGHT_APPLY &&
            what->glow_radius)
        {
            // unapply logic handles the light source, when item is applied
            // this is an on the fly turn_off_light for example for burning torches in player inv
            // todo rethink this place
            if (!QUERY_FLAG(what, FLAG_APPLIED))
               turn_off_light(what);
        }

        // if to is outside who, its a get item from map to a container on map
        // handle this "same" way, as a drop from player inv to a container on map
        if (to != who &&
            !ThingCanDiscard(who, what))
        {
            return NULL;
        }
    }

    if (what->type == MONSTER &&
        !QUERY_FLAG(what, FLAG_HOMELESS_MOB))
    {
        make_mob_homeless(what); // make a picked up monster homeless
    }

    // handle PICKUP script on what
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PICKUP, what, who, where, NULL, nrof, 0, 0))
    {
        return NULL; // abort pick up if script returns true
    }

    // handle PICKUP script on where
    if (where &&
        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PICKUP, where, who, what, NULL, nrof, 0, 0))
    {
        return NULL; // abort pick up if script returns true
    }

    // interrupt resting when object goes in or out player inventory
    if (pl &&
        (from != who ||
         to != who))
    {
        pl->rest_mode = 0;
    }

    // unpaid pickup
    if ((msp = MSP_KNOWN(who)) &&
        what->map &&
        QUERY_FLAG(what, FLAG_UNPAID) &&
        !QUERY_FLAG(what, FLAG_SYS_OBJECT) &&
        what->layer)
    {
        what = clone_object(what, 0, MODE_NO_INVENTORY);
        what->nrof = nrof;

        if (pl)
        {
            object_t *shop;

            MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);
            ndi(NDI_UNIQUE, 0, who, "You can buy %s for ~%s~ from %s.\n",
                query_name(what, who, ARTICLE_DEFINITE, 0),
                query_cost_string(what, who, F_BUY, COSTSTRING_SHORT),
                query_name(shop, who, ARTICLE_DEFINITE, 0));
        }
    }
    else
    {
        if (nrof < what->nrof) // partial pickup
        {
            // to prevent double call to fix_player_weight we need to flag 2 situations with FLAG_NO_FIX_PLAYER
            // from player inv to player container and from player container to player inv
            // I exclude also type LOOT
            // this is not nice, we really need to rewrite all this overloaded code

            if (!QUERY_FLAG(who, FLAG_NO_FIX_PLAYER) &&
                what->type != LOOT &&
                from == who && to == who)
            {
                SET_FLAG(who, FLAG_NO_FIX_PLAYER);
                what = get_split_ob(what, nrof);
                CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
            }
            else
            {
                what = get_split_ob(what, nrof);
            }
        }
        else if (!QUERY_FLAG(what, FLAG_REMOVED)) // full pickup
        {
            if (what->map)
            {
                remove_ob(what);

                if (move_check_off(what, NULL, MOVE_FLAG_VANISHED) > MOVE_RETURN_SUCCESS)
                {
                    return NULL;
                }
            }
            else // non map
            {
                // to prevent double call to fix_player_weight we need to flag 2 situations with FLAG_NO_FIX_PLAYER
                // from player inv to player container and from player container to player inv
                // I exclude also type LOOT
                // this is not nice, we really need to rewrite all this overloaded code

                if (!QUERY_FLAG(who, FLAG_NO_FIX_PLAYER) &&
                    what->type != LOOT &&
                    from == who && to == who)
                {
                    SET_FLAG(who, FLAG_NO_FIX_PLAYER);
                    remove_ob(what);
                    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
                }
                else
                {
                    remove_ob(what);
                }
            }
        }
    }

    if (what->type != LOOT) // don't insert a type LOOT object
    {
        what = insert_ob_in_ob(what, (where) ? where : who);
    }

    return what;
}

/* ThingCanDiscard() determines if who can discard what.
 *
 * The return is what if who can discard it, or NULL if who can't.
 *
 * If who is a player an ndi is sent to the player when what can't be discarded. */

// function name is irritating, because function call unapply what, beside the "canDiscard" check
static object_t *ThingCanDiscard(object_t *who, object_t *what)
{
    if (who->type == PLAYER)
    {
        if (QUERY_FLAG(what, FLAG_INV_LOCKED)) // Locked items can't be dropped.
        {
            ndi(NDI_UNIQUE, 0, who, "%s %s locked!",
                query_name(what, who, ARTICLE_DEFINITE, 0),
                (what->nrof > 1) ? "are" : "is");
            return NULL;
        }

        // no drop or locked items in containers prevent container droping
        if (what->type == CONTAINER)
        {
            if (ThingNoDiscardContainer(who, what))
            {
                return NULL;
            }
        }
    }
    else if (QUERY_FLAG(what, FLAG_NO_DROP)) // Monsters can't drop no drops.
    {
        return NULL;
    }

    /* Equipment unapply check:
     * If an equipped item is being discarded, try to unapply (unequip) it first.
     * If it cannot be unapplied (e.g. cursed), the discard is blocked.
     * Note: Open containers also carry FLAG_APPLIED, but they are handled by
     * the container unlinking system and must NOT call apply_equipment(). */
    if (QUERY_FLAG(what, FLAG_APPLIED) && what->type != CONTAINER)
    {
        // we can't supress FIX_PLAYER here
        // applying/unapplying items players want status messages of changes (resists, stats, special)
        if (apply_equipment(who, what, AP_UNAPPLY) == 1)
        {
            return NULL; // could not unapply (cursed)
        }
        // currently we produce a full fixplayer call for unapply what and later a fix_player_weight when removing what
        // todo this could be optimized more
    }

    return what;
}

/* ThingNoDiscardContainer() recursively checks containers for no drops and locked
 * items inside, returning a pointer to the first such object found (container
 * cannot be discarded) or NULL if none are found (container can be
 * discarded).
 *
 * An ndi is sent to who (this function is only called for players) when the
 * container cannot be discarded. */
static object_t *ThingNoDiscardContainer(object_t *who, object_t *what)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, what, next)
    {
        if (QUERY_FLAG(this, FLAG_SYS_OBJECT))
        {
            continue;
        }

        if (this->type == CONTAINER &&
            this->inv)
        {
            object_t *that = ThingNoDiscardContainer(who, this);

            if (that)
            {
                return that;
            }
        }

        if (QUERY_FLAG(this, FLAG_NO_DROP))
        {
            ndi(NDI_UNIQUE, 0, who, "First remove all ~NO-DROP~ items from %s!",
               query_name(what, who, ARTICLE_DEFINITE, 0));
            return this;
        }
        else if (QUERY_FLAG(this, FLAG_INV_LOCKED))
        {
            ndi(NDI_UNIQUE, 0, who, "First remove all locked items from %s!",
               query_name(what, who, ARTICLE_DEFINITE, 0));
            return this;
        }
    }

    return NULL;
}

/* thing_declare() is used to 'identify' one or more things. Identify does not
 * necessarily mean what you think.
 *
 * Here is an overview of what declare means:
 *
 * Objects have a few flags which broadly indicate specific info is (set) or
 * is not (clear) known about them. This knowledge applies to /all/ future
 * observers, which is ridiculous if you think about it (but that's a well
 * established mechanic in this sort of game so lets go with it). So we'll say
 * the object 'declares' itself as whatever even though this is usually down
 * to, eg, an identify spell. An object may declare as known_magical,
 * known_cursed, or identified. Identified implies known_*. Further known_*
 * declares may be added in future. For an object to be known_* it must be *
 * in the first place!
 *
 * who is the object that ultimately causes the declaration (eg, a spell).
 * where is an object, the inventory of which (in whole or in part) is
 * declared, or NULL. what is a thing to declare, or NULL. level is, eg, the
 * level of the identify spell. mask is some combination of
 * THING_DECLARE_BIT_*.
 *
 * The return is the number of actual declares. */
/* TODO: Write proper docs. */
sint32 thing_declare(object_t *who, object_t *where, object_t *what, sint32 level, uint32 mask, objectlink_t **list)
{
    sint32 nrof = 0;

    /* Sanity. */
    if (!OBJECT_INPLAY(who) ||
        (OBJECT_INPLAY(where) &&
         OBJECT_INPLAY(what) &&
         where != what &&
         where != what->env) ||
        level <= 0 ||
        !list)
    {
        LOG(llevBug, "BUG:: thing_declare(): Sanity!\n");
        return -1;
    }

    /* No where and no what. Declare all things on same msp as e. */
    if (!where &&
        !what)
    {
        object_t *e;
        object_t *this;
        object_t *next;
        object_t *ownr = (OBJECT_VALID(who->owner, who->owner_count))
            ? get_owner(who) : who;

        for (e = who; e->env; e = e->env);

        FOREACH_OBJECT_IN_MSP(this, MSP_KNOWN(e), next)
        {
            if (this == e)
            {
                continue;
            }

            if (ThingDeclare(ownr, this, level, mask, *list))
            {
                nrof++;
            }
        }
    }
    /* where and either no what or what is where. Declare normal inventory of
     * where (descending into containers or not). */
    else if (!what ||
        what == where)
    {
        object_t *this;
        object_t *next;
        object_t *container = what;
        object_t *wh = (where->type != CONTAINER) ? where : who;
        object_t *ownr = (OBJECT_VALID(wh->owner, wh->owner_count))
            ? get_owner(wh) : wh;

        FOREACH_OBJECT_IN_OBJECT(this, where, next)
        {
            ITERATIVE_BROWSE_NORMAL_INVENTORY(container, this, ownr, next);

            if (QUERY_FLAG(this, FLAG_SYS_OBJECT))
            {
                continue;
            }

            if (ThingDeclare(ownr, this, level, mask, *list))
            {
                nrof++;
            }
        }
    }
    /* May be where or not but always what (if where then what must be
     * directly in its inventory). Declare single object (what). */
    else
    {
        object_t *wh = (where &&
            where->type != CONTAINER) ? where : who;
        object_t *ownr = (OBJECT_VALID(wh->owner, wh->owner_count))
            ? get_owner(wh) : wh;

        if (ThingDeclare(ownr, what, level, mask, *list))
        {
            nrof++;
        }
    }

    return nrof;
}

/* thing_pick_up() is called when who attempts to pick up nrof * what.
 * If where is non-NULL we "pick up" to player-container (applied and open).
 * otherwise what is moved into who's inv (pick up to inventory).
 * who can also be a container without player, so mappers can do funny things.
 *
 * As a special case, when what is of type LOOT we loop through the inventory
 * of what, picking up each of those objects. The empty loot object is then
 * removed (but if who is a player he is messaged that he picked up the loot
 * object, not each of its contents). In this way we can pick up many items
 * with one call.
 *
 * The return is what (but possibly with a different ->nrof, certainly with a
 * different ->env, etc than before the function) if what was picked up or NULL
 * if it wasn't. */
object_t *thing_pick_up(object_t *who, object_t *what, object_t *where, uint32 nrof)
{
    player_t    *pl = NULL;
    object_t    *from,
                *to = who,
                *outof,
                *marked = NULL;
    uint32      tmp_nrof;

    // who must be a container, monster or player.
    if (!who || who->type != CONTAINER && who->type != MONSTER && (who->type != PLAYER || !(pl = CONTR(who))))
        return NULL;
    // we need a what
    if (!what)
        return NULL;
    // when we have a where, we need a linked player container (applied and open) or a marked container for autoloot logic
    if (where)
    {
        marked = find_marked_object(who);
        if (!pl || where != pl->container && where != marked)
            return NULL;
    }

    /* Make sure who can reach what (and where if there is one) */
    if (!(from = ThingCanReach(who, what)) ||
        (where &&
         !(to = ThingCanReach(who, where))))
    {
        return NULL;
    }

    outof = what->env;

    /* Ensure nrof is a sensible value. */
    nrof = MAX(1, MIN(nrof, MAX_OBJ_NROF));

    if (nrof > what->nrof)
    {
        /* In shops any number of unpaid items can be picked up off the floor,
         * regardless of stack size. */
        if (!MSP_KNOWN(who) ||
            !what->map ||
            !QUERY_FLAG(what, FLAG_UNPAID))
        {
            nrof = what->nrof;
        }
    }

    if (where &&
        !where->env &&
        where->map &&
        QUERY_FLAG(what, FLAG_NO_DROP))
    {
        ndi(NDI_UNIQUE, 0, who, "You cannot put a no-drop item into this container.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
        return NULL;
    }

    if (what->map)
    {
        msp_t *msp = MSP_KNOWN(what);
        object_t *shop;
        MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

        // If the shop floor is identified, identify any items atop it.
        if (shop && QUERY_FLAG(shop, FLAG_IDENTIFIED) && QUERY_FLAG(what, FLAG_UNPAID))
        {
            THING_IDENTIFY(what);
        }
    }

    // LOOT is a loot package with an inv pointer, similiar to containers
    // we try to pickup the content and discard the LOOT env
    // todo : sa is handled here as a normal player
    // todo : sa could also theoretically grab loot package outside other players, then we miss a fix_player_weight
    if (what->type == LOOT)
    {
        object_t *looted, *next;
        int flag_no_fix_player_set_intern = 0; // if extern calls handle the FLAG_NO_FIX_PLAYER, we can't touch it here
        if (pl)
        {
            if (!QUERY_FLAG(who, FLAG_NO_FIX_PLAYER))
            {
                SET_FLAG(who, FLAG_NO_FIX_PLAYER);
                flag_no_fix_player_set_intern = 1;
            }
        }

        // try to pick up
        FOREACH_OBJECT_IN_OBJECT(looted, what, next)
        {
            if (looted->type == LOOT)
            {
                remove_ob(looted); // discard nested loot
                // doing such things silently, makes finding nested loot bugs close to impossible
            }
            else
            {
                uint32 nr = MAX(1, MIN(looted->nrof, MAX_OBJ_NROF));
                (void)ThingPickUp(who, looted, where, nr, from, to);
                // we void and check later, if we have still unhandled loot
            }
        }

        if (what->inv) // unhandled loot
        {
            // when loot is being given, extern logic(script) need to handle the left over
            // I personally don't think a scripter want handle the left over
            if (QUERY_FLAG(from, FLAG_IS_GIVING))
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "You receive as much of %s as you can.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
            }
            else
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "You take what you can of %s and leave the rest.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }

                 // insert left over in map or env
                if (what->map)
                {
                    FOREACH_OBJECT_IN_OBJECT(looted, what, next)
                    {
                        remove_ob(looted);
                        looted->x = what->x;
                        looted->y = what->y;
                        (void)insert_ob_in_map(looted, what->map, NULL, INS_NO_WALK_ON);
                    }
                }
                else if (what->env)
                {
                    // todo : loot could be theoretically in another player and sa grabs this
                    // then other player would miss fix_player_weight
                    FOREACH_OBJECT_IN_OBJECT(looted, what, next)
                    {
                        remove_ob(looted);
                        (void)insert_ob_in_ob(looted, what->env);
                    }
                }
            }
        }

        if (!(QUERY_FLAG(what, FLAG_REMOVED)))
        {
            remove_ob(what); // remove the type LOOT object
        }

        if (flag_no_fix_player_set_intern)
        {
            CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);
            fix_player_weight(who); // fix encumbrance and speed
        }
        return what;
    }
    else // no type LOOT
    {
        // monsters and SA don't need/want "get all"
        if (pl && !(pl->gmaster_mode & GMASTER_MODE_SA))
        {
            // "get all" logic - only triggers on non pickable applied CONTAINER_CORPSE
            if (what->type == CONTAINER &&
               (what->subtype & SUBTYPE_CONTAINER_CORPSE) &&
                QUERY_FLAG(what, FLAG_NO_PICK))
            {
                // we only continue, if container is applied, so we don't need to check all again, if container is ours ...
                if (QUERY_FLAG(what, FLAG_APPLIED))
                {
                    object_t *this, *next;
                    int success = 0;

                    SET_FLAG(who, FLAG_NO_FIX_PLAYER);
                    FOREACH_OBJECT_IN_OBJECT(this, what, next)
                    {
                        uint32 nr = MAX(1, MIN(this->nrof, MAX_OBJ_NROF));
                        if (ThingPickUp(who, this, where, nr, from, to))
                        {
                            success++;

                            // Manually include weight (this is always autoloot to player root inv)
                            who->carrying += WEIGHT_OVERALL_NROF(this, this->nrof);
                        }
                    }
                    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);

                    if (success > 0)
                    {
                        fix_player_weight(where); // fix encumbrance and speed
                        ndi(NDI_UNIQUE, 0, who, "You pickup %d item(s) from %s.", success, what->name);
                    }
                    return NULL; // we return NULL here also for success?
                }  // if applied
            } // if container
        } // if player

        // no type LOOT and no "get all", try to pick it up
        if (!(what = ThingPickUp(who, what, where, nrof, from, to)))
        {
            return NULL; // if this fails, return NULL
        }
    }

    /* Give players an appropriate message to tell them what they've done. */
    /* TODO: Currently the client plays a pick up sound whenever a pick up is
     * attempted. This means when the server decides the attempt has failed, a
     * sound is still played. This should be moved server-side. Then also the
     * client can handle the 'you pick up...' messages on receipt of the sound
     * cmd. */
    if (pl)
    {
        char    buf[LARGE_BUF];
        object_t *into = (what->env &&
            what->env->type == CONTAINER) ? what->env : where;

        tmp_nrof = what->nrof;
        what->nrof = nrof;

        if (from != who &&
            QUERY_FLAG(from, FLAG_IS_GIVING))
        {
            sprintf(buf, "%s %s you %s",
                QUERY_SHORT_NAME(from, who),
                (from->nrof > 1) ? "give" : "gives",
                query_name(what, who, ARTICLE_DEFINITE, 0));

            if (into)
            {
                sprintf(strchr(buf, '\0'), " and you put %s into %s",
                    (nrof > 1) ? "them" : "it",
                    query_name(into, who, ARTICLE_DEFINITE, 0));
            }
        }
        else
        {
            if (outof &&
                outof != who)
            {
                sprintf(buf, "Taking %s out of %s, you ",
                    (nrof > 1) ? "them" : "it",
                    query_name(outof, who, ARTICLE_DEFINITE, 0));
            }
            else
            {
                sprintf(buf, "You ");
            }

            if (from == who)
            {
                sprintf(strchr(buf, '\0'), "%s %s into %s",
                    (to == who) ? "transfer" : "put",
                    query_name(what, who, ARTICLE_DEFINITE, 0),
                    (into) ? query_name(into, who, ARTICLE_DEFINITE, 0) : "your inventory");
            }
            else
            {
                // lets try this. if we have a marked container we probably use autoloot
                // then we change the picked up objects to color yellow, to make it better readable.
                if (marked)
                    sprintf(strchr(buf, '\0'), "pick up |%s|",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                else
                    sprintf(strchr(buf, '\0'), "pick up %s",
                        query_name(what, who, ARTICLE_DEFINITE, 0));

                if (into)
                {
                    sprintf(strchr(buf, '\0'), " and put %s into %s",
                        (nrof > 1) ? "them" : "it",
                        query_name(into, who, ARTICLE_DEFINITE, 0));
                }
            }
        }

        what->nrof = tmp_nrof;

        ndi(NDI_UNIQUE, 0, who, "%s.", buf);
    }

    return what;
}

/* thing_drop_to_floor() is called when who attempts to drop nrof * what.
 *
 * The return is what (but possibly with a different ->nrof, certainly with a
 * different ->env and ->map, etc than before the function) if what was dropped
 * or NULL if it wasn't. */
object_t *thing_drop_to_floor(object_t *who, object_t *what, uint32 nrof)
{
    player_t *pl = NULL;
    msp_t    *msp;
    object_t *shop,
             *from,
             *outof;
    int       reinsert = 1;

    /* Sanity checks: must be a who and only players and monsters can drop
     * things; must be a what. */
    if (!who ||
        (who->type != MONSTER &&
         (who->type != PLAYER ||
          !(pl = CONTR(who)))) ||
        !what)
    {
        return NULL;
    }

    for (from = what; from->env; from = from->env)
    {
        ;
    }

    /* who can't drop what unless it is in (a container in) who's inventory. */
    if (from != who)
    {
        return NULL;
    }

    outof = what->env;
    msp = MSP_KNOWN(who);
    MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

    /* In a shop a container that is not empty cannot be dropped. */
    if (shop &&
        what->type == CONTAINER &&
        what->inv)
    {
        if (pl)
        {
            ndi(NDI_UNIQUE, 0, who, "First take everything out of %s!",
                query_name(what, who, ARTICLE_DEFINITE, 0));
        }

        return NULL;
    }

    /* Sometimes who cannot discard what -- see ThingCanDiscard(). */
    if (!ThingCanDiscard(who, what))
    {
        return NULL;
    }

    /*
     * CONTAINER UNLINKING ON DROP:
     * When a container is dropped onto the floor, active views must be closed.
     *
     * Primary Case: A player drops an open container from their inventory.
     * Fallback Guard: If a non-player (monster, script, etc.) drops a container that
     * somehow still has players attached (attacked_by != NULL), force-unlink everyone.
     */

    if (what->type == CONTAINER)
    {
        /* Handle the primary case: Active player dropping their open container */
        if (pl && pl->container == what)
        {
            container_unlink_player(pl);
        }

        /* Catch-All Safety Guard: Should never trigger for non-players or unlinked containers */
        if (what->attacked_by)
        {
            LOG(llevInfo, "INFO: thing_drop_to_floor() triggered fallback unlinking for container <%s> dropped by <%s>!\n",
                STRING_OBJ_NAME(what), STRING_OBJ_NAME(who));

            container_unlink_all(what);
        }
    }

    /* what can have a DROP script on it which, if it returns true, aborts the
     * actual drop. */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_DROP, what, who, NULL, NULL, nrof, 0, 0))
    {
        return NULL;
    }

    /* Dropping things interrupts resting. */
    if (pl)
    {
        pl->rest_mode = 0;
    }

    /* Below here is the actual code to move what to the map (specifically the
     * sqaure beneath who's feet). Also we send some appropriate messages to
     * the client. */
    if (nrof &&
        what->nrof != nrof)
    {
        what = get_split_ob(what, nrof);

        /* If the client is mistaken in how many of the item the player has,
         * the server will return NULL in get_split_ob. */
        if (what == NULL)
        {
            ndi(NDI_UNIQUE, 0, who, "You do not have that many.\n");
            return NULL;
        }
    }
    else if (!QUERY_FLAG(what, FLAG_REMOVED))
    {
        remove_ob(what);
    }

    /* Give players an appropriate message to tell them what they've done. */
    /* TODO: Currently the client plays a drop sound whenever a drop is
     * attempted. This means when the server decides the attempt has failed, a
     * sound is still played. This should be moved server-side. Then also the
     * client can handle the 'you drop...' message on receipt of the sound
     * cmd. */
    if (pl)
    {
        char buf[MEDIUM_BUF];

        if (outof &&
            outof != who)
        {
            sprintf(buf, "Taking %s out of %s, you",
                (nrof > 1) ? "them" : "it", query_name(outof, who, ARTICLE_DEFINITE, 0));
        }
        else
        {
            sprintf(buf, "You ");
        }

        ndi(NDI_UNIQUE, 0, who, "%s drop %s.",
            buf, query_name(what, who, ARTICLE_DEFINITE, 0));
    }

    /* No drops vanish for non-SAs. */
    if (pl &&
        !(pl->gmaster_mode & GMASTER_MODE_SA) &&
        QUERY_FLAG(what, FLAG_NO_DROP))
    {
        ndi(NDI_UNIQUE, 0, who, "~NO-DROP~: %s vanishes to nowhere!",
            query_name(what, who, ARTICLE_DEFINITE, 0));
        reinsert = 0;
    }
    /* In a shop there are special rules. */
    else if (shop &&
             !QUERY_FLAG(what, FLAG_SYS_OBJECT) &&
             what->layer)
    {
        sint64 price;

        /* An unpaid item is just put back in the shop. */
        if (QUERY_FLAG(what, FLAG_UNPAID))
        {
            if (pl)
            {
                ndi(NDI_UNIQUE, 0, who, "The shop magic puts %s back in storage.",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
            }

            reinsert = 0;
        }
        /* Coins and worthless items just drop to the floor like normal but
         * everything else is sold to the shop. */
        else if (what->type != MONEY &&
                 (price = query_cost(what, who, F_SELL)) > 0)
        {
            // player has applied a magical bankcard? then try to sell to bank account, if bankcard don't work pay in coins
            int payed_to_bankaccount = 0;
            object_t *item;
            if (pl && (item=pl->equipment[PLAYER_EQUIP_ITEM]) && item->type==TYPE_ITEM && item->subtype==1 &&
                QUERY_FLAG(item, FLAG_IS_MAGICAL))
            {
                object_t *this, *next;
                FOREACH_OBJECT_IN_OBJECT(this, who, next)
                {
                    if (this->name &&
                    this->arch == archetype_global._player_info &&
                    !strcmp(this->name, "BANK_GENERAL"))
                    {
                      this->value+=price;
                      payed_to_bankaccount = 1;
                      ndi(NDI_UNIQUE, 0, who, "You sell %s for ~%s~.",
                          query_name(what, who, ARTICLE_DEFINITE, 0),
                          query_cost_string(what, who, F_SELL, COSTSTRING_FULL));
                      ndi(NDI_UNIQUE, 0, who, "Your fee is transferred to your bank account.");
                      reinsert = 0;
                      break;
                    }
                }
            }

            if (!payed_to_bankaccount)
            {
                moneyblock_t  money;
                object_t       *loot;

                (void)enumerate_coins(price, &money);
                loot = create_financial_loot(&money, who, MODE_NO_INVENTORY);

                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "You sell %s for ~%s~.",
                        query_name(what, who, ARTICLE_DEFINITE, 0),
                        query_cost_string(what, who, F_SELL, COSTSTRING_FULL));
                }

                SHSTR_FREE_AND_ADD_STRING(loot->name, "your fee");
                (void)thing_pick_up(who, loot, NULL, 1);
                reinsert = 0;
            }
        }
    }

    /* Yay! we're finally done. Insert what into its new map if necessary. */
    if (reinsert)
    {
        what->x = who->x;
        what->y = who->y;
        what = insert_ob_in_map(what, who->map, who, 0);

    }

    return what;
}

// this needs more rework, logics around examine, query_name and (old)describe_item were spaghetti
// also unnecessary usage of 2 buffers
// using strcat or strstr(.., "\0") we search again and again for end of strings
// this is not necessary, using sprintf we get a return value, where we can calculate next write pos much faster
// I also removed "unreadable" macros
// I build some sub functions for better readable

// decribe functions can be used with intern/extern buffer
// intern buffer functions check for overflow at end and return pointer to intern buffer (start of string)
// extern buffer functions return pos pointer (end of string)

#define DESCRIBE_TERRAIN_BUFFER 128
static char *describe_terrain(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_TERRAIN_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    if (op->terrain_flag & TERRAIN_AIRBREATH)
    {
        val = sprintf(pos, "(air breathing)");
        if (val > 0) pos += val;
    }
    if (op->terrain_flag & TERRAIN_WATERWALK)
    {
        val = sprintf(pos, "(water walking)");
        if (val > 0) pos += val;
    }
    if (op->terrain_flag & TERRAIN_FIREWALK)
    {
        val = sprintf(pos, "(fire walking)");
        if (val > 0) pos += val;
    }
    if (op->terrain_flag & TERRAIN_CLOUDWALK)
    {
        val = sprintf(pos, "(cloud walking)");
        if (val > 0) pos += val;
    }
    if (op->terrain_flag & TERRAIN_WATERBREATH)
    {
        val = sprintf(pos, "(water breathing)");
        if (val > 0) pos += val;
    }
    if (op->terrain_flag & TERRAIN_FIREBREATH)
    {
        val = sprintf(pos, "(fire breathing)");
        if (val > 0) pos += val;
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_TERRAIN_BUFFER)
        LOG(llevError, "ERROR: describe_terrain(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

// newline = 0 generates in format: (resists: .. , ..)
// newline = 1 generates in format: ..\n..\n
#define DESCRIBE_RESISTANCE_BUFFER 512 // item with 32 negative xx stats is >300 chars
char *describe_resistance(object_t *op, int newline, char *extern_buffer)
{
    static char buffer[DESCRIBE_RESISTANCE_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    int first_done = 0;
    int i;
    for (i = 0; i < NROFATTACKS; i++)
    {
        if (op->resist[i])
        {
            if (!newline)
            {
                if (!first_done)
                {
                    val = sprintf(pos, "(resists: ");
                    first_done = 1;
                }
                else
                {
                    val = sprintf(pos, ", ");
                }
                if (val > 0) pos += val;
            }

            val = sprintf(pos, "%s%+d%%%s",
                attack_name[i].abbr, op->resist[i], newline ? "\n" :"");
            if (val > 0) pos += val;
        }
    }
    if (!newline && first_done)
    {
        val = sprintf(pos, ") ");
        if (val > 0) pos += val;
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_RESISTANCE_BUFFER)
        LOG(llevError, "ERROR: describe_resistance(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

// newline = 0 generates in format: (attacks: .. , ..)
// newline = 1 generates in format: ..\n..\n
#define DESCRIBE_ATTACK_BUFFER 512 // item with 32 negative xx stats is >300 chars
char *describe_attack(object_t *op, int newline, char *extern_buffer)
{
    static char buffer[DESCRIBE_ATTACK_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    int first_done = 0;
    int i;
    for (i = 0; i < NROFATTACKS; i++)
    {
        if (op->attack[i])
        {
            if (!newline)
            {
                if (!first_done)
                {
                    val = sprintf(pos, "(attacks: ");
                    first_done = 1;
                }
                else
                {
                    val = sprintf(pos, ", ");
                }
                if (val > 0) pos += val;
            }

            val = sprintf(pos, "%s%+d%%%s",
                attack_name[i].abbr, op->attack[i], newline ? "\n" :"");
            if (val > 0) pos += val;
        }
    }

    if (!newline && first_done)
    {
        val = sprintf(pos, ") ");
        if (val > 0) pos += val;
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_ATTACK_BUFFER)
        LOG(llevError, "ERROR: describe_attack(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

#define DESCRIBE_SPECIAL_FLAGS_BUFFER 512
char *describe_special_flags(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_SPECIAL_FLAGS_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    if (QUERY_FLAG(op, FLAG_SEE_INVISIBLE))
    {
        val = sprintf(pos, "(see invisible)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_MAKE_ETHEREAL))
    {
        val = sprintf(pos, "(makes ethereal)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_IS_ETHEREAL))
    {
        val = sprintf(pos, "(ethereal)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_MAKE_INVISIBLE))
    {
        val = sprintf(pos, "(makes invisible)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_IS_INVISIBLE))
    {
        val = sprintf(pos, "(invisible)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_XRAYS))
    {
        val = sprintf(pos, "(xray-vision)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_SEE_IN_DARK))
    {
        val = sprintf(pos, "(infravision)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_LIFESAVE))
    {
        val = sprintf(pos, "(lifesaving)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_REFL_CASTABLE))
    {
        val = sprintf(pos, "(reflect castables)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_REFL_MISSILE))
    {
        val = sprintf(pos, "(reflect missiles)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_STEALTH))
    {
        val = sprintf(pos, "(stealth)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_FLYING))
    {
        val = sprintf(pos, "(flying)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_LEVITATE))
    {
        val = sprintf(pos, "(levitate)");
        if (val > 0) pos += val;
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_SPECIAL_FLAGS_BUFFER)
        LOG(llevError, "ERROR: describe_special_flags(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

#define DESCRIBE_PLAYER_BUFFER 1024
char *describe_player(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_PLAYER_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    player_t *pl = CONTR(op);
    pos = describe_terrain(op, pos);
    val = sprintf(pos, "(regen: hp %+d, mana %+d, grace %+d)",
        pl->gen_hp, pl->gen_sp, pl->gen_grace);
    if (val > 0) pos += val;

    pos = describe_special_flags(op, pos);

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_PLAYER_BUFFER)
        LOG(llevError, "ERROR: describe_player(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

#define DESCRIBE_MONSTER_BUFFER 1024
char *describe_monster(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_MONSTER_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    pos = describe_terrain(op, pos);

    if (QUERY_FLAG(op, FLAG_UNDEAD))
    {
        val = sprintf(pos, "(undead)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_INVULNERABLE))
    {
        val = sprintf(pos, "(invulnerable)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_SPAWN_IMMUNE))
    {
        val = sprintf(pos, "(spawn immune)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_NO_ATTACK))
    {
        val = sprintf(pos, "(never attacks)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_CAN_PASS_THRU))
    {
        val = sprintf(pos, "(pass through doors)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_SEE_INVISIBLE))
    {
        val = sprintf(pos, "(see invisible)");
        if (val > 0) pos += val;
    }

    if (QUERY_FLAG(op, FLAG_USE_WEAPON))
    {
        val = sprintf(pos, "(melee attack)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_READY_BOW))
    {
        val = sprintf(pos, "(range attack)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_USE_ARMOUR))
    {
        val = sprintf(pos, "(wear armour)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_USE_RING))
    {
        val = sprintf(pos, "(wear ring)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_FRIENDLY))
    {
        val = sprintf(pos, "(NPC)");
        if (val > 0) pos += val;
    }

    if (QUERY_FLAG(op, FLAG_UNAGGRESSIVE))
    {
        val = sprintf(pos, "(unaggressive)");
        if (val > 0) pos += val;
    }
    else
    {
        val = sprintf(pos, "(aggressive)");
        if (val > 0) pos += val;
    }

    if (QUERY_FLAG(op, FLAG_HITBACK))
    {
        val = sprintf(pos, "(hitback)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_READY_SPELL))
    {
        val = sprintf(pos, "(spellcaster)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_CAN_OPEN_DOOR))
    {
        val = sprintf(pos, "(open doors)");
        if (val > 0) pos += val;
    }
    if (QUERY_FLAG(op, FLAG_RANDOM_MOVE))
    {
        val = sprintf(pos, "(wandering)");
        if (val > 0) pos += val;
    }

        // check inv for ABILITY objects.
        object_t *tmp, *next;
        FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
        {
            if (tmp && tmp->type == ABILITY)
            {
                val = sprintf(pos, "(%s)", STRING_SAFE(tmp->name));
                if (val > 0) pos += val;
            }
        }

        if (ABS(op->speed) > MIN_ACTIVE_SPEED)
        {
            switch ((int) (ABS(op->speed) * 15))
            {
                case 0:
                    val = sprintf(pos, "(very slow)");
                    break;
                case 1:
                    val = sprintf(pos, "(slow)");
                    break;
                case 2:
                    val = sprintf(pos, "(normal speed)");
                    break;
                case 3:
                case 4:
                    val = sprintf(pos, "(fast)");
                    break;
                case 5:
                case 6:
                    val = sprintf(pos, "(very fast)");
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                    val = sprintf(pos, "(extremely fast)");
                    break;
                default:
                    val = sprintf(pos, "(lightning fast)");
                    break;
            }
            if (val > 0) pos += val;
        }

    pos = describe_special_flags(op, pos);

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_MONSTER_BUFFER)
        LOG(llevError, "ERROR: describe_monster(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

// name should be "Attuned", "Repelled" or "Denied"
// path should be op->path_attuned, op->path_repelled or op->path_denied
#define DESCRIBE_PATH_BUFFER 128
char *describe_path(char* name, uint16 path, char *extern_buffer)
{
    static char buffer[DESCRIBE_PATH_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    if (path)
    {
      val = sprintf(pos, "(%s: ", name);
      if (val > 0) pos += val;

      int first_done = 0;
      int i;
      for (i = 0; i < NRSPELLPATHS; i++)
      {
          if (path & (1<<i))
          {
              val = sprintf(pos, "(%s%s)", first_done?", ":"" , spellpathnames[i]);
              if (val > 0) pos += val;
              first_done = 1;
          }
      }

      val = sprintf(pos, ")");
      if (val > 0) pos += val;
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_PATH_BUFFER)
        LOG(llevError, "ERROR: describe_path(): buffer overflow\n");

    return buffer;
}

#define DESCRIBE_ITEM_BUFFER 4096 // todo do we need 4096?
char *describe_item(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_ITEM_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    int more_info = 0, id_true = 0;

    if (QUERY_FLAG(op, FLAG_IDENTIFIED) || QUERY_FLAG(op, FLAG_BEEN_APPLIED))
        id_true = 1;

    if (op->item_level)
    {
        if (op->item_skill)
        {
          val = sprintf(pos, "(req. level %d in %s)",
              op->item_level, STRING_SAFE(skillgroups[op->item_skill - 1]->clone.name));
              // STRING_OBJ_NAME(skillgroups[op->item_skill - 1]));
        }
        else
        {
            val = sprintf(pos, "(req. level %d)", op->item_level);
        }
        if (val > 0) pos += val;
    }

    if (op->item_quality)
    {
        if (id_true)
            val = sprintf(pos, "(Qua: %d)(Con: %d%%)", op->item_quality, op->item_condition);
        else
            val = sprintf(pos, "(Con: %d%%)", op->item_condition);
        if (val > 0) pos += val;
    }

    if (id_true && op->terrain_type)
        pos = describe_terrain(op, pos);

    switch (op->type)
    {
        case WAND:
        case ROD:
        case HORN:
            if (id_true)
            {
                    val = sprintf(pos, "(%1.2f sec)", (float)op->last_grace / pticks_second);
                    if (val > 0) pos += val;
                    if (op->type != WAND)
                    {
                        val = sprintf(pos, "(spellpoints %d/%d)", op->stats.hp, op->stats.maxhp);
                        if (val > 0) pos += val;
                    }
            }
            break;
        // Armor type objects
        case ARMOUR:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case SHIELD:
        case BOOTS:
        case GLOVES:
        case GIRDLE:
        case BRACERS:
        case CLOAK:
        case TYPE_ITEM:
            if (id_true)
            {
                if (op->last_sp)
                {
                    val = sprintf(pos, "(encumbrance%+.1f%%)", op->last_sp / 10.0);
                    if (val > 0) pos += val;
                }

                if (op->last_heal)
                {
                    val = sprintf(pos, "(casting penalty%+.1f%%)", op->last_heal / 10.0);
                    if (val > 0) pos += val;
                }
            }
        // fall through
        case WEAPON:
        case RING:
        case AMULET:
        case FORCE:
            if (op->stats.hp || op->stats.sp || op->stats.grace)
            {
                more_info = 1;
            }
        // fall through
        case BOW:
        case ARROW:
             if (id_true)
             {
                 float dps_swing = 0.0f;

                 if (op->type == BOW || op->type == ARROW)
                     dps_swing = ((float) op->last_grace * WEAPON_SWING_TIME);

                 if (op->stats.dam)
                 {
                     int i, tmp_dam = 0;

                     /* Show DPS */
                     /* These are "direct" damage dealers where we have a swing speed & dmg */
                     if (op->type == WEAPON || (op->type == ARROW && op->subtype > 127) || op->type == BOW ||
                         op->type == PLAYER || op->type == MONSTER)
                     {
                         float dps = (float)op->stats.dam;

                         /* adjust damage with magic bonus. DON'T adjust by /10 - this will
                          * give us a better value. Docs has to explain that the DPS of weapons
                          * is shown for a (ideal) level 10 char. Note that ->magic will be added
                          * to dam AND wc - for dam it will be handled as 0.1 additional damage.
                          * For this items this is only the "base DPS"
                          */
                         if (op->type == WEAPON || op->type == ARROW || op->type == BOW)
                             dps += op->magic;

                         if (!dps_swing) /* not a bow or arrow then use weapon_speed as swing speed */
                                 dps_swing = op->weapon_speed;

                         if (dps_swing)
                             dps /= dps_swing;

                         /* we can have more as one attack - and so more as 100% damage (or less)
                          * so we need to "collect" and multiply the attack damage
                          * ONLY use the real damage attack forms
                          */
                         for (i = 0; i <= LAST_ATNR_ATTACK; i++)
                             tmp_dam += op->attack[i];
                         tmp_dam += op->attack[ATNR_INTERNAL];

                         if (tmp_dam)
                             dps *= ((float)tmp_dam)/100.0f;

                         val = sprintf(pos, "(dps %.1f)", dps);
                     } /* all what a player can apply has dam*10 value */
                     else if( op->type == AMULET || op->type == RING ||
                         op->type == BOOTS || op->type == HELMET || op->type == BRACERS || op->type == GIRDLE ||
                         op->type == CLOAK || op->type == ARMOUR || op->type == SHIELD || op->type == GLOVES ||
                         op->type == SHOULDER || op->type == LEGS || (op->type == ARROW && op->subtype < 127))
                     {
                         val = sprintf(pos, "(dam%+.1f)", ((float)op->stats.dam) / 10.0f);
                     }
                     else
                     {
                         val = sprintf(pos, "(dam%+d)", op->stats.dam);
                     }
                     if (val > 0) pos += val;
                 }

                 if (op->stats.wc)
                 {
                     val = sprintf(pos, "(wc%+d)", op->stats.wc);
                     if (val > 0) pos += val;
                 }

                 if (op->stats.ac)
                 {
                     val = sprintf(pos, "(ac%+d)", op->stats.ac);
                     if (val > 0) pos += val;
                 }

                 if (op->type == ARROW || op->type == BOW)
                 {
                     if(op->last_grace)
                     {
                         val = sprintf(pos, "(%1.2f sec)", dps_swing);
                         if (val > 0) pos += val;
                     }

                     if (op->last_sp)
                     {
                         val = sprintf(pos, "(range%+d)", op->last_sp);
                         if (val > 0) pos += val;
                     }
                 }
                 else if (op->type == WEAPON)
                 {
                     val = sprintf(pos, "(%1.2f sec)", op->weapon_speed);
                     if (val > 0) pos += val;

                     if (op->level > 0)
                     {
                         val = sprintf(pos, "(improved %d/%d)", op->last_eat, op->level);
                         if (val > 0) pos += val;
                     }
                 }

                 // changed logic : trigger this no more on unidentified items
                 pos = describe_resistance(op, 0, pos);

                 // changed logic : this is redundant here, we handle attack at the end
                 // pos = describe_attack(op, 0, pos);
             }
             break;

        case FOOD:
        case DRINK:
             if (id_true)
             {
                 if (op->last_eat <= 0)
                 {
                     val = sprintf(pos, "(no restorative qualities)");
                 }
                 else
                 {
                     val = sprintf(pos, "(health per second for %d seconds: hp %+d, mana %+d, grace %+d)",
                         op->last_eat, op->stats.hp, op->stats.sp, op->stats.grace);
                 }
                 if (val > 0) pos += val;
            }
            break;

        case POTION:
            if (id_true)
            {
                // atm we can not throw potions
                /*if (op->last_sp)
                {
                    val = sprintf(pos, "(range%+d)", op->last_sp);
                    if (val > 0) pos += val;
                }*/
            }
            /* potions, scrolls, ...*/
        // fall through
        default:
            // no more infos for all items we don't have handled in the switch
            id_true = 0;
            break;
    }

    // these counts for every "normal" item a player deals with - most times equipment
    if (id_true)
    {
        int i, v;
        for (i = 0; i < 7; i++)
        {
            if ((v = get_stat_value(&(op->stats), i)) != 0)
            {
                val = sprintf(pos, "(%s%+d)", short_stat_name[i], v);
                if (val > 0) pos += val;
            }
        }

        if (op->stats.exp)
        {
            val = sprintf(pos, "(speed %+d)", op->stats.exp);
            if (val > 0) pos += val;
        }

        // some special info for some kind of identified items
        if (more_info)
        {
            val = sprintf(pos, "(regen: hp %+d, mana %+d, grace %+d)",
                op->stats.hp, op->stats.sp, op->stats.grace);
            if (val > 0) pos += val;
        }

        pos = describe_special_flags(op, pos);

        if (op->slaying)
        {
            val = sprintf(pos, "(slay %s)", op->slaying);
            if (val > 0) pos += val;
        }

        pos = describe_attack(op, 0, pos); // todo why we have this again here?

        pos = describe_path("Attuned", op->path_attuned, pos);
        pos = describe_path("Repelled", op->path_repelled, pos);
        pos = describe_path("Denied", op->path_denied, pos);

        // todo is this not also interesting on mobs/player ?
        if (op->deflect_castable)
        {
            val = sprintf(pos, "(%d%% castable deflection)", op->deflect_castable);
            if (val > 0) pos += val;
        }

        if (op->deflect_missile)
        {
            val = sprintf(pos, "(%d%% missile deflection)", op->deflect_missile);
            if (val > 0) pos += val;
        }

        if ((op->type != HORN && op->type != ROD && op->type != WAND) &&
            (op->stats.maxhp || op->stats.maxsp || op->stats.maxgrace))
        {
            val = sprintf(pos, "(health: hp %+d, mana %+d, grace %+d)",
                op->stats.maxhp, op->stats.maxsp, op->stats.maxgrace);
            if (val > 0) pos += val;
        }
    }

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_ITEM_BUFFER)
        LOG(llevError, "ERROR: describe_item(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

// todo make this also usable with extern buffer
#define DESCRIBE_OBJECT_BUFFER 4096
char *describe_object(object_t *op)
{
    static char buffer[DESCRIBE_OBJECT_BUFFER];
    char *pos;

    *buffer = '\0';
    pos = buffer;

    if (op->type == PLAYER)
    {
        pos = describe_player(op, pos);
    }
    else if (op->type == MONSTER)
    {
        pos = describe_monster(op, pos);
    }
    else
    {
        pos = describe_item(op, pos);
    }

    if (pos >= buffer + DESCRIBE_OBJECT_BUFFER)
        LOG(llevError, "ERROR: describe_object(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}
