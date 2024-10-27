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

/* This is a WIP. This file will be renamed thing.c and here will be
 * essentially entry point functions for the basic but high level manipulation
 * of things. TODO: MMore later. */

#include "global.h"

static object_t *ThingDeclare(object_t *ownr, object_t *what, sint32 level, uint32 mask, objectlink_t *list);
static object_t *ThingCanReach(object_t *who, object_t *what);
static object_t *ThingCanPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof);
static object_t *ThingPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof, object_t *from, object_t *to);
static object_t *ThingCanDiscard(object_t *who, object_t *what);
static object_t *ThingNoDiscardContainer(object_t *who, object_t *what);
static void      ThingFixAsNeeded(object_t *who, object_t *to, object_t *from, object_t *what);

static object_t *ThingDeclare(object_t *ownr, object_t *what, sint32 level, uint32 mask, objectlink_t *list)
{
    sint32 ok = 0;

    if (QUERY_FLAG(what, FLAG_UNIDENTIFIABLE))
    {
        return NULL;
    }

    if (level < what->level)
    {
        if (ownr->type == PLAYER)
        {
            if (mask & THING_DECLARE_BIT_IDENTIFIED && !QUERY_FLAG(what, FLAG_IDENTIFIED))
            {
                ndi(NDI_UNIQUE, 0, ownr, "%s %s too high level!",
                    query_name(what, ownr, ARTICLE_INDEFINITE, 0),
                    (what->nrof > 1) ? "are" : "is");
            }
        }
        return NULL;
    }

    /* what is declared according to mask. This is a bit verbose because
     * REMOVE/BECOME/DETECT are inclusive, in that order.
     *
     * Also, we avoid false positive/redundant declares by querying relevant
     * flags and setting ok, then returning what/NULL accordingly. */
    if ((mask & THING_DECLARE_BIT_REMOVE))
    {
        if ((mask & (THING_DECLARE_BIT_MAGICAL | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (QUERY_FLAG(what, FLAG_IS_MAGICAL))
            {
                ok = 1;
                CLEAR_FLAG(what, FLAG_IS_MAGICAL);
                CLEAR_FLAG(what, FLAG_KNOWN_MAGICAL);
            }
        }

        if ((mask & (THING_DECLARE_BIT_DAMNED | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (QUERY_FLAG(what, FLAG_CURSED) ||
                QUERY_FLAG(what, FLAG_DAMNED))
            {
                ok = 1;
                CLEAR_FLAG(what, FLAG_CURSED);
                CLEAR_FLAG(what, FLAG_DAMNED);
                CLEAR_FLAG(what, FLAG_KNOWN_CURSED);
            }
        }

        if ((mask & THING_DECLARE_BIT_IDENTIFIED))
	{
            if (QUERY_FLAG(what, FLAG_IDENTIFIED))
            {
                ok = 1;
                CLEAR_FLAG(what, FLAG_IDENTIFIED);
            }
        }
    }

    if ((mask & THING_DECLARE_BIT_BECOME))
    {
        if ((mask & (THING_DECLARE_BIT_MAGICAL | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (!QUERY_FLAG(what, FLAG_IS_MAGICAL))
            {
                ok = 1;
                SET_FLAG(what, FLAG_IS_MAGICAL);
            }
        }

        if ((mask & (THING_DECLARE_BIT_DAMNED | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (!QUERY_FLAG(what, FLAG_CURSED) &&
                !QUERY_FLAG(what, FLAG_DAMNED))
            {
                ok = 1;
                SET_FLAG(what, FLAG_CURSED);
                SET_FLAG(what, FLAG_DAMNED);
            }
        }

        if ((mask & THING_DECLARE_BIT_IDENTIFIED))
	{
            if (!QUERY_FLAG(what, FLAG_IDENTIFIED))
            {
                ok = 1;
                SET_FLAG(what, FLAG_IDENTIFIED);
            }
        }
    }

    if ((mask & THING_DECLARE_BIT_DETECT))
    {
        if ((mask & (THING_DECLARE_BIT_MAGICAL | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (QUERY_FLAG(what, FLAG_IS_MAGICAL))
            {
                ok = 1;
                SET_FLAG(what, FLAG_KNOWN_MAGICAL);
            }
        }

        if ((mask & (THING_DECLARE_BIT_DAMNED | THING_DECLARE_BIT_IDENTIFIED)))
        {
            if (QUERY_FLAG(what, FLAG_CURSED) ||
                QUERY_FLAG(what, FLAG_DAMNED))
            {
                ok = 1;
                SET_FLAG(what, FLAG_KNOWN_CURSED);
            }
        }

        if ((mask & THING_DECLARE_BIT_IDENTIFIED))
	{
            if (!QUERY_FLAG(what, FLAG_IDENTIFIED))
            {
                ok = 1;
                SET_FLAG(what, FLAG_IDENTIFIED);
            }
        }
    }

    if (ok != 0)
    {
        objectlink_t *link = objectlink_get(OBJLNK_FLAG_OB);

        link->objlink.ob = what;
        (void)objectlink_link(&list, NULL, NULL, list, link); // FIFO
        OBJECT_UPDATE_UPD(what, UPD_FLAGS);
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
    sint32 tmp_nrof;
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
        object_t *from;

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

        for (from = what; from->env; from = from->env)
        {
            ;
        }

        /* When what is not already in (a container in) who's inv, check who
         * can lift it. */
        if (from != who)
        {
            sint32 who_limit = (who->type == PLAYER) ?
                (sint32)CONTR(who)->weight_limit :
                ((who->weight_limit > 0) ? who->weight_limit : 20000);

            // Hack to allow WEIGHT_OVERALL to not account for full stack.
            // TODO: Change WEIGHT_OVERALL
            tmp_nrof = what->nrof;
            what->nrof = nrof;
            weight = (sint32)(WEIGHT_OVERALL(what));
            what->nrof = tmp_nrof;

            if (who_limit < who->carrying + weight)
            {
                if (who->type == PLAYER)
                {
                    ndi(NDI_UNIQUE, 0, who, "%s %s too heavy to pick up!",
                        query_name(what, who, ARTICLE_DEFINITE, 0),
                        (what->nrof > 1) ? "are" : "is");
                }

                return NULL;
            }
        }
        /* If what is applied and can't be unapplied (eg, it's cursed) then it
        * can't be picked up. */
        if (QUERY_FLAG(what, FLAG_APPLIED) &&
            apply_equipment(who, what, AP_UNAPPLY))
        {
            return NULL;
        }
    }

    return what;
}

/* ThingPickUp() is the business end of picking up an object -- see thing_pick_up(). */
static object_t *ThingPickUp(object_t *who, object_t *what, object_t *where, uint32 nrof, object_t *from, object_t *to)
{
    player_t   *pl = (who->type == PLAYER) ? CONTR(who) : NULL;
    msp_t *msp;
    sint32 weight, tmp_nrof;

    /* For a pick up to inv (ie, where is NULL), who might have an appropriate
     * readied container in his inventory, so check that. */
    if (!where &&
        from != who)
    {
        object_t *this,
               *next;
        sint32  extra_weight = WEIGHT_OVERALL(what);

        FOREACH_OBJECT_IN_OBJECT(this, who, next)
        {
            /* The container must be applied (ready/open). */
            if (this->type == CONTAINER &&
                QUERY_FLAG(this, FLAG_APPLIED))
            {
                /* It must have enough space for what. */
                if (this->weight_limit >= this->carrying + extra_weight)
                {
                    /* Some containers can only hold specific classes of item
                     * (eg, pouches for valuables) while others can hold any.
                     * If we find a specific container that matches the item
                     * class being picked up, use that. Otherwise, use the
                     * first generic one found. */
                    /* TODO: Improve and expand these specific containers. */
                    if (!where &&
                        !this->race)
                    {
                        where = this;
                    }
                    else if (this->race == what->race)
                    {
                        where = this;
                        break;
                    }
                }
            }
        }
    }

    /* Check that who actually can pick up nrof * what. There are several
     * reasons why what can't be picked up -- see ThingCanPickUp(). */
    if (!ThingCanPickUp(who, what, where, nrof))
    {
        return NULL;
    }

    /* At this point we've determined that its theoretically OK for who to pick
     * up nrof * what. Now we need to determine the type of pick up (to
     * inventory or to container), either of which involves further side
     * effects/checks. */
    /* If where is (still) NULL (see above) we're trying to pick up what to
     * who's inv. */
    if (!where)
    {
        /* If what is a container be sure to unlink (close) it for all players
         * viewing it. */
        if (what->type == CONTAINER)
        {
            container_unlink(NULL, what);
        }
    }
    /* When where is non-NULL we're trying to put what in it. */
    else
    {
        tmp_nrof = what->nrof;
        what->nrof = nrof;
        weight = (sint32)(WEIGHT_OVERALL(what));
        what->nrof = tmp_nrof;

        /* Apart from corpses, certain types of object can not be put in
         * containers. */
        if ((where->subtype & 1) != SUBTYPE_CONTAINER_CORPSE)
        {
            /* Containers can't be put in other containers. As per #00099 from
             * Shroud, corpses are an exception to this. */
            if (what->type == CONTAINER)
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "Containers can't be put in other containers!");
                }

                return NULL;
            }
            /* where may be a container which cannot hold what. */
            else if (where->race &&
                     where->race != what->race)
            {
                if (pl)
                {
                    ndi(NDI_UNIQUE, 0, who, "Only ~%s~ can be put into %s!",
                        where->race, query_name(where, who, ARTICLE_DEFINITE, 0));
                }

                return NULL;
            }
        }

        /* Check that where has enough space for what. */
        /* TODO: If nrof > 1 perhaps split what to fit? */
        if (where->weight_limit < where->carrying + weight)
        {
            if (pl)
            {
                // query_name always output object->nrof except we use ARTICLE_NONE
                // this leads to problems on output message when nrof is not object->nrof
                // example you try only to transfer 501 copper to a pouch from a bigger pile,
                // then you don't get the message the 501 copper don't fit, instead you get the amount of the bigger pile
                // but we want the article from this functions, so we shortly hack the object->nrof
                // funny to calculate WEIGHT_OVERALL above they used same hack
                tmp_nrof=what->nrof;
                what->nrof=nrof;
                ndi(NDI_UNIQUE, 0, who, "%s %s too heavy to fit in %s!",
                   query_name(what, who, ARTICLE_DEFINITE, 0),
                   (nrof > 1) ? "are" : "is",
                   query_name(where, who, ARTICLE_DEFINITE, 0));
                what->nrof=tmp_nrof;
            }

            return NULL;
        }

        /* If an applyable light is lit (has glow_radius) force it to be
         * FLAG_APPLIED so we can unapply it below. This prevents players storing
         * lit torches in bags. */
        if (what->type == TYPE_LIGHT_APPLY &&
            what->glow_radius)
        {
            SET_FLAG(what, FLAG_APPLIED);
            apply_light(who, what);
        }

        /* Picking up to a container not in who's inventory is similar to
         * dropping in some respects so do the necessary checks -- see
         * ThingCanDiscard(). */
        if (to != who &&
            !ThingCanDiscard(who, what))
        {
            return NULL;
        }
    }

    /* Now we've determined the pick up is possible, so lets do it! */
    /* When a monster is picked up, it becomes a homeless mob. */
    if (what->type == MONSTER &&
        !QUERY_FLAG(what, FLAG_HOMELESS_MOB))
    {
        make_mob_homeless(what);
    }

    /* what can have a PICKUP script on it which, if it returns true, aborts
     * the actual pick up. */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PICKUP, what, who, where, NULL, nrof, 0, 0))
    {
        return NULL;
    }

    /* where can also have a PICKUP script on it which, if it returns true,
     * aborts the actual pick up. */
    if (where &&
        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PICKUP, where, who, what, NULL, nrof, 0, 0))
    {
        return NULL;
    }

    /* Picking things up from or to outside of who's inventory interrupts
     * resting. */
    if ((from != who ||
         to != who) &&
        pl)
    {
        pl->rest_mode = 0;
    }

    /* Below here is the actual code to move what to a new environment (either
     * where or who). Also we send some appropriate messages to the client. */
    /* Picking up unpaid items from a shop floor is preliminary to buying
     * them. */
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
        if (nrof < what->nrof)
        {
            if (pl)
            {
                SET_FLAG(who, FLAG_NO_FIX_PLAYER);
            }

            what = get_split_ob(what, nrof);
        }
        else if (!QUERY_FLAG(what, FLAG_REMOVED))
        {
            if (what->map)
            {
                remove_ob(what);

                if (move_check_off(what, NULL, MOVE_FLAG_VANISHED) > MOVE_RETURN_SUCCESS)
                {
                    return NULL;
                }
            }
            else
            {
                if (pl)
                {
                    SET_FLAG(who, FLAG_NO_FIX_PLAYER);
                }

                remove_ob(what);
            }
        }
    }

    /* As long as what is not LOOT, insert it into its new environment. */
    if (what->type != LOOT)
    {
        what = insert_ob_in_ob(what, (where) ? where : who);
    }

    return what;
}

/* ThingCanDiscard() determines if who can discard what.
 *
 * The return is what if who can discard it, or NULL if who can't.
 *
 * If who is a player an ndi is sent to the player when what can't be
 * discarded. */
static object_t *ThingCanDiscard(object_t *who, object_t *what)
{
    /* Players have a few specific rules. */
    if (who->type == PLAYER)
    {
        /* Locked items can't be dropped. */
        if (QUERY_FLAG(what, FLAG_INV_LOCKED))
        {
            ndi(NDI_UNIQUE, 0, who, "%s %s locked!",
                query_name(what, who, ARTICLE_DEFINITE, 0),
                (what->nrof > 1) ? "are" : "is");
            return NULL;
        }

        /* Under some circumstances a player cannot discard a container with
         * something in it. */
        if (what->type == CONTAINER)
        {
            /* Always, certain contents prevent dropping. */
            if (ThingNoDiscardContainer(who, what))
            {
                return NULL;
            }
        }
    }
    /* Monsters can't drop no drops. */
    else if (QUERY_FLAG(what, FLAG_NO_DROP))
    {
        return NULL;
    }

    /* If what is applied and can't be unapplied (eg, it's cursed) then it
     * can't be discarded. */
    if (QUERY_FLAG(what, FLAG_APPLIED))
    {
        if (apply_equipment(who, what, AP_UNAPPLY))
        {
            return NULL;
        }

        if (!QUERY_FLAG(what, FLAG_SYS_OBJECT)) // else called later
        {
            FIX_PLAYER(who, "ThingCanDiscard");
        }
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
/* ThingFixAsNeeded() carries out any necessary fixing post-pick up/drop. */
/* TODO: While I think this works well enough, ALL fixing needs
 * reworking/making more efficient. But that is a separate job. */
/* TODO: Currently monster encumbrance probably isn't handled. */
static void ThingFixAsNeeded(object_t *who, object_t *to, object_t *from, object_t *what)
{
    object_t *needfixing[4];
    uint8   i;
    int     is_sys_object = QUERY_FLAG(what, FLAG_SYS_OBJECT);

    if (from == who ||
        from == to)
    {
        from = NULL;
    }

    if (to == who)
    {
        to = NULL;
    }

    needfixing[0] = who;
    needfixing[1] = to;
    needfixing[2] = from;
    needfixing[3] = NULL;

    for (i = 0; i <= 3; i++)
    {
        object_t *this = needfixing[i];

        if (!this)
        {
            return;
        }

        if (this->type == PLAYER)
        {
            CLEAR_FLAG(this, FLAG_NO_FIX_PLAYER);
        }

        if (is_sys_object)
        {
            FIX_PLAYER(this, "pick up/drop"); // also fixes monsters
        }
        else if (this->type == PLAYER)
        {
            fix_player_weight(this);
        }
    }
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

    /* Make sure who can reach what (and where if there is one) -- see
     * ThingCanReach(). */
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

    /* When what is loot we go through a special process. */
    if (what->type == LOOT)
    {
        object_t *looted,
                 *next;

        if (pl)
        {
            SET_FLAG(who, FLAG_NO_FIX_PLAYER);
        }

        FOREACH_OBJECT_IN_OBJECT(looted, what, next)
        {
            /* Nested loots will be thrown away. */
            if (looted->type == LOOT)
            {
                remove_ob(looted);
            }
            /* Attempt to pick up each of the contents of the loot. */
            else
            {
                uint32 nr = MAX(1, MIN(looted->nrof, MAX_OBJ_NROF));

                (void)ThingPickUp(who, looted, where, nr, from, to);
            }
        }

        /* If there is still loot we couldn't pick up... */
        if (what->inv)
        {
            /* When the loot is being given we want to give the script a chance
             * to deal with anything left over. */
            if (QUERY_FLAG(from, FLAG_IS_GIVING))
            {
                /* If who is a player, keep him uptodate with what is going on
                 * (he already knows why).  */
                if (pl)
                {
                    pl = NULL; // prevents futher 'you pick up...' messages
                    ndi(NDI_UNIQUE, 0, who, "You receive as much of %s as you can.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }
            }
            /* Otherwise... */
            else
            {
                /* If who is a player, keep him uptodate with what is going on
                 * (he already knows why).  */
                if (pl)
                {
                    pl = NULL; // prevents futher 'you pick up...' messages
                    ndi(NDI_UNIQUE, 0, who, "You take what you can of %s and leave the rest.",
                        query_name(what, who, ARTICLE_DEFINITE, 0));
                }

                /* Insert all the remaining contents of the loot in wherever the
                 * loot itself is. */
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
            remove_ob(what);
        }
    }
    else // no loot
    {
        // monsters and SA don't need/want "get all"
        if (pl && !(pl->gmaster_mode & GMASTER_MODE_SA))
        {
            // "get all" logic - only triggers on non pickable applied CONTAINER_CORPSE
            if (what->type==CONTAINER &&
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
                            // looks like we better call ThingFixAsNeeded for each object we picked up
                            ThingFixAsNeeded(who, to, from, this);
                            success++;
                        }
                    }
                    CLEAR_FLAG(who, FLAG_NO_FIX_PLAYER);

                    if (success>0)
                    {
                        ndi(NDI_UNIQUE, 0, who, "You pickup %d item(s) from %s.", success, what->name);
                    }
                    return NULL;
                }  // if applied
            } // if container
        } // if player

        /* When what is not loot, try to pick it up -- see ThingPickUp(). If this fails,
         * just return NULL. */
        if (!(what = ThingPickUp(who, what, where, nrof, from, to)))
        {
            return NULL;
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

    /* Fix any involved players/monsters who need it -- see ThingFixAsNeeded(). */
    ThingFixAsNeeded(who, to, from, what);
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

    /* Now we've determined the drop is possible, so lets do it! */
    /* If what is a container be sure to unlink (close) it for all players
     * viewing it. */
    if (what->type == CONTAINER)
    {
        container_unlink(NULL, what);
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

        /* Reinsert who at the top of the object list. */
        // don't need this any more with new insert_ob_in_map
        /*SET_FLAG(who, FLAG_NO_APPLY);
        remove_ob(who);
        (void)insert_ob_in_map(who, who->map, who, INS_NO_MERGE | INS_NO_WALK_ON);
        CLEAR_FLAG(who, FLAG_NO_APPLY);*/
    }

    /* Fix any involved players/monsters who need it -- see ThingFixAsNeeded(). */
    ThingFixAsNeeded(who, NULL, NULL, what);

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

#define DESCRIBE_THACM_BUFFER 32
char *describe_thacm(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_THACM_BUFFER];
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

    if (op->stats.thacm >= 126)
    {
        val = sprintf(pos, "(always fumble)");
    }
    else if (op->stats.thacm <= -126)
    {
        val = sprintf(pos, "(never fumble)");
    }
    else
    {
        val = sprintf(pos, "(fumble%+d)", op->stats.thacm);
    }
    if (val > 0) pos += val;

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_THACM_BUFFER)
        LOG(llevError, "ERROR: describe_thacm(): buffer overflow %s\n", STRING_OBJ_NAME(op));

    return buffer;
}

#define DESCRIBE_THAC0_BUFFER 32
char *describe_thac0(object_t *op, char *extern_buffer)
{
    static char buffer[DESCRIBE_THAC0_BUFFER];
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

    if (op->stats.thac0 >= 126)
    {
        val = sprintf(pos, "(never direct hit)");
    }
    else if (op->stats.thac0 <= -126)
    {
        val = sprintf(pos, "(always direct hit)");
    }
    else
    {
        val = sprintf(pos, "(direct hit%+d)", -op->stats.thac0);
    }
    if (val > 0) pos += val;

    if (extern_buffer) return pos;

    if (pos >= buffer + DESCRIBE_THAC0_BUFFER)
        LOG(llevError, "ERROR: describe_thac0(): buffer overflow %s\n", STRING_OBJ_NAME(op));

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

      val = sprintf(pos, ")", name);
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

                         /* adjust damage with quality. DON'T adjust by /10 - this will
                          * give us a better value. Docs has to explain that the DPS of weapons
                          * is shown for a (ideal) level 10 char. Note that ->magic will be added
                          * to dam AND wc - for dam it will be handled as 0.1 additional damage.
                          * For this items this is only the "base DPS"
                          */
                         if (op->type == WEAPON || op->type == ARROW || op->type == BOW)
                             dps = (dps * QUALITY_FACTOR(op->item_quality)) + op->magic;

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

                 if (op->stats.thacm)
                 {
                     pos = describe_thacm(op, pos);
                 }

                 if (op->stats.thac0)
                 {
                     pos = describe_thac0(op, pos);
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
                 if (op->stats.thacm)
                 {
                     pos = describe_thacm(op, pos);
                 }

                 if (op->stats.thac0)
                 {
                     pos = describe_thac0(op, pos);
                 }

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
                if (op->stats.thacm)
                {
                    pos = describe_thacm(op, pos);
                }

                if (op->stats.thac0)
                {
                    pos = describe_thac0(op, pos);
                }

                // atm we can not threw potions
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
