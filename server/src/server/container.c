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

/* this file manages container handling. Every object can have a inventory and
 * works "like a container". A CONTAINER is nothing more as a explicit object
 * type with inventory used to store items. But technical every object is a
 * container. */

/* Frees a monster trapped in container when opened by a player */
/* FIXME: This is quite a nice idea but implemented wrong. Monsters must not
 * have environments and  (I think) this will fail/cause problems with
 * multiparts anyway. The containef monster should be a spawn point.
 *
 * -- Smacky 20140323 */
static void free_container_monster(object_t *monster, object_t *op)
{
    object_t *container = monster->env;
    map_t    *m;
    sint16    x,
              y;
    msp_t    *msp;
    sint8     i;

    if (container == NULL)
        return;

    remove_ob(monster); /* in container, no walk off check */
    m = op->map;
    x = monster->x = container->x;
    y = monster->y = container->y;
    msp = MSP_GET2(m, x, y);
    i = overlay_find_free(msp, monster, 0, OVERLAY_3X3, 0);

    if (i != -1)
    {
        monster->x += OVERLAY_X(i);
        monster->y += OVERLAY_Y(i);
    }

    FIX_MONSTER(monster, "free_container_monster"); // todo atm code is not targeted
    // we need also better monster summoning for this,
    // building first a clean spawn point and when monster is dying or map unloaded
    // also decay the spawn-point
    // this can also be extendend to wiz /create /spawn command
    // working logic spawning trolls or other mobs with spawn points is in scripts of unholy hole map

    if (insert_ob_in_map(monster, op->map, monster, 0))
    {
        ndi(NDI_UNIQUE, 0, op, "%s jumps out of %s!",
           QUERY_SHORT_NAME(monster, op),
           QUERY_SHORT_NAME(container, op));
    }
}

/* a player has opened a container - link him to the
 * list of players which have (perhaps) it opened too.
 * Returns: 1 if the player is the first one to open the container,
 * 0 if others already have it open OR if the link failed (e.g. death by trap).
 */
// first player opening means EVERY time a player is opening a container without another player linked to it
// this is a lot of overload for players opening their containers in apartments
// beside this function is also called each time a player opens a container in his inventory
// see also apply.c ApplyContainer
int container_link(player_t *const pl, object_t *const sack)
{
    int ret = 0;

    /* for safety reasons, lets check this is valid */
    if (sack->attacked_by)
    {
        if (sack->attacked_by->type != PLAYER
            || !CONTR(sack->attacked_by)
            || CONTR(sack->attacked_by)->container != sack)
        {
            LOG(llevBug, "BUG: container_link() - invalid player linked: <%s>\n", STRING_OBJ_NAME(sack->attacked_by));
            sack->attacked_by = NULL;
        }
    }

    /* the open/close logic should be handled elsewhere.
     * for that reason, this function should only be called
     * when valid - broken open/close logic elsewhere is bad.
     * so, give a bug warning out! */
    if (pl->container)
    {
        LOG(llevBug, "BUG: container_link() - called from player with open container!: <%s> sack:<%s>\n",
            STRING_OBJ_NAME(sack->attacked_by), STRING_OBJ_NAME(sack));
        container_unlink(pl, sack);
    }

    /* ok, at this point we are SURE a player opens this container.
     * here we kick in the check for quest item given for container access-
     * = container (apply) event.*/
    if ((sack->event_flags & PLUGIN_EVENT_FLAG(PLUGIN_EVENT_SPECIAL_QUEST)))
    {
        object_t *this, *next;
        FOREACH_OBJECT_IN_OBJECT(this, sack, next)
        {
            if (this->type == TYPE_QUEST_TRIGGER &&
                (this->subtype == SUBTYPE_QUEST_TRIGGER_NORMAL ||
                 this->subtype == SUBTYPE_QUEST_TRIGGER_ITEM))
            {
                process_quest_trigger(pl->ob, this);
            }
        }
    }

    // if we get problems, moving this three lines behind the trap checking, we need to rethink this step
    // we will see this on longer test runs

    // pl->container = sack;
    // pl->container_count = sack->count;
    // pl->container_above = sack->attacked_by;

    // note:
    // sack->attacked_by is the first player linked to this container
    // pl->container_above is the pointer to a player in the link list BEHIND
    // pl->container_below is the pointer to a player in the link list BEFORE
    // todo : clean this twist

    if (sack->attacked_by)
        CONTR(sack->attacked_by)->container_below = pl->ob; // link us before this other player (we can do this here, we can't die here)
    else /* we are the first one opening this container */
    {

        // TRAP CHECK: Search & explode runes. This might kill the player!
        tag_t op_tag = pl->ob->count; // save tag to catch a killing trap
        container_trap(pl->ob, sack); /* search & explode a rune in the container */

        // If a trap is deadly don't continue with the container link
        // sanity (not sure if this will ever trigger on a player dead by a trap)
        if (!OBJECT_VALID(pl->ob, op_tag))
        {
            LOG(llevDebug, "DEBUG: container_link() - Objekt killed(removed) by trap. Aborting.\n");
            return 0;
        }
        // player is dead check
        if (pl->last_death_tick == pticks)
        {
            LOG(llevDebug, "DEBUG: container_link() - Player killed by trap. Aborting.\n");
            return 0;
        }

        /* NOTE: If someone ever implements non-lethal teleport traps,
         * we should also check if (pl->ob->map != sack->map || pl->ob->x != sack->x ...)
         * here to prevent the container from opening while the player is away. */

        uint16 flags = 0;

        SET_FLAG(sack, FLAG_APPLIED);

        // Handle face/animation changes for open containers
        if (sack->other_arch) /* faking open container face */
        {
            sack->face = sack->other_arch->clone.face;
            sack->animation_id = sack->other_arch->clone.animation_id;

            if (sack->animation_id)
                SET_ANIMATION(sack, (NUM_ANIMATIONS(sack) / NUM_FACINGS(sack)) * sack->direction);

            flags = UPD_FACE | UPD_ANIM;
        }

        OBJECT_UPDATE_UPD(sack, flags | UPD_FLAGS);

        ret = 1; /* First applier success */
    }

    // Set the reach-authorization before Autoloot, so ThingCanReach() succeeds.
    // We do this only AFTER we know the player survived any potential traps.
    pl->container = sack;
    pl->container_count = sack->count;

    // --- Autoloot Section ---
    // triggers only with a marked container and only on corpse on maps

    // a player in sa mode applying a container will not search & explode runes in above logic.
    // because we skipped redundant prechecking here "if someone is allowed to pickup something",
    // and used the existing "thing_pick_up" machinery, we now run in a problem.
    // sa will autoloot traps or other normally non lootable items.
    // means atm it is best to NOT allow autolooting for players running around in sa mode with a marked container.
    if (!(pl->gmaster_mode & GMASTER_MODE_SA) && sack->subtype & SUBTYPE_CONTAINER_CORPSE && sack->map)
    {
        object_t *mark = find_marked_object(pl->ob);
        if (mark && mark->type == CONTAINER)
        {
            object_t *this, *next;
            int success = 0;
            SET_FLAG(pl->ob, FLAG_NO_FIX_PLAYER);
            FOREACH_OBJECT_IN_OBJECT(this, sack, next)
            {
                // looks like thing_pick_up doesn't filter out system items? We catch this here.
                if (QUERY_FLAG(this, FLAG_SYS_OBJECT)) continue;
                // we only precheck race, we don't want the messages here from thing_pick_up
                if (!mark->race || mark->race == this->race)
                {
                    // thing_pick_up handle all other. it's also adjust nrof, when we have nrof 0 items.
                    if (thing_pick_up(pl->ob, this, mark, this->nrof))
                    {
                        success++;
                    }
                }
            }
            CLEAR_FLAG(pl->ob, FLAG_NO_FIX_PLAYER);
            if (success)
            {
                fix_player_weight(pl->ob); // fix encumbrance and speed
            }
        }
    }

    // FINAL LINKING & CLIENT NOTIFICATION
    // Now that players survived possible traps and auto looting is done, we officially link into the list and tell
    // the client to open the container.
    // note: the link to the other player pl->container_below is done above in code

    // todo : not sure if this need to be done before esrv_open_container, would be cleaner code to do it behind
    pl->container_above = sack->attacked_by;

    esrv_open_container(pl, sack);
    pl->container_below = NULL; /* we are first element */
    sack->attacked_by = pl->ob;
    sack->attacked_by_count = pl->ob->count;

    return ret;
}

/* remove a player from the container list.
* unlink is a bit more tricky - pl OR sack can be NULL.
* if pl == NULL, we unlink ALL players from sack.
* if sack == NULL, we unlink the current container from pl.
*/
int container_unlink(player_t *const pl, object_t *sack)
{
    object_t *tmp, *tmp2;

    if (pl == NULL && sack == NULL)
    {
        LOG(llevBug, "BUG: container_unlink() - *pl AND *sack == NULL!\n");
        return 0;
    }

    if (pl)
    {
        if (!pl->container)
            return 0;

        if (pl->container->count != pl->container_count)
        {
            pl->container = NULL;
            pl->container_count = 0;
            return 0;
        }

        sack = pl->container;
        OBJECT_UPDATE_UPD(sack, UPD_FACE);
        esrv_close_container(pl);

        /* ok, there is a valid container - unlink the player now */
        if (!pl->container_below && !pl->container_above) /* we are only applier */
        {
            if (pl->container->attacked_by != pl->ob) /* we should be that object... */
            {
                LOG(llevBug, "BUG: container_unlink() - container link don't match player!: <%s> sack:<%s> (%s)\n",
                    STRING_OBJ_NAME(pl->ob), STRING_OBJ_NAME(sack->attacked_by), STRING_OBJ_NAME(sack));
                return 0;
            }

            pl->container = NULL;
            pl->container_count = 0;

            CLEAR_FLAG(sack, FLAG_APPLIED);
            if (sack->other_arch)
            {
                sack->face = sack->arch->clone.face;
                sack->animation_id = sack->arch->clone.animation_id;
                if (sack->animation_id)
                    SET_ANIMATION(sack, (NUM_ANIMATIONS(sack) / NUM_FACINGS(sack)) * sack->direction);
            }
            sack->attacked_by = NULL;
            sack->attacked_by_count = 0;
            OBJECT_UPDATE_UPD(sack, UPD_FLAGS | UPD_FACE);
            return 1;
        }

        /* because there is another player applying that container, we don't close it */

        if (!pl->container_below) /* we are first player in list */
        {
            /* mark above as first player applying this container */
            sack->attacked_by = pl->container_above;
            sack->attacked_by_count = pl->container_above->count;
            CONTR(pl->container_above)->container_below = NULL;

            pl->container_above = NULL;
            pl->container = NULL;
            pl->container_count = 0;
            return 0;
        }

        /* we are somehwere in the middle or last one - it don't matter */
        CONTR(pl->container_below)->container_above = pl->container_above;
        if (pl->container_above)
            CONTR(pl->container_above)->container_below = pl->container_below;

        pl->container_below = NULL;
        pl->container_above = NULL;
        pl->container = NULL;
        pl->container_count = 0;
        return 0;
    }

    CLEAR_FLAG(sack, FLAG_APPLIED);
    if (sack->other_arch)
    {
        sack->face = sack->arch->clone.face;
        sack->animation_id = sack->arch->clone.animation_id;
        if (sack->animation_id)
            SET_ANIMATION(sack, (NUM_ANIMATIONS(sack) / NUM_FACINGS(sack)) * sack->direction);
    }

    OBJECT_UPDATE_UPD(sack, UPD_FLAGS | UPD_FACE);
    tmp = sack->attacked_by;
    sack->attacked_by = NULL;
    sack->attacked_by_count = 0;

    /* if we are here, we are called with (NULL,sack) */
    while (tmp)
    {
        if (!CONTR(tmp) || CONTR(tmp)->container != sack) /* valid player in list? */
        {
            LOG(llevBug, "BUG: container_unlink() - container link list mismatch!: player?:<%s> sack:<%s> (%s)\n",
                STRING_OBJ_NAME(tmp), STRING_OBJ_NAME(sack), STRING_OBJ_NAME(sack->attacked_by));
            return 1;
        }

        tmp2 = CONTR(tmp)->container_above;
        CONTR(tmp)->container = NULL;
        CONTR(tmp)->container_count = 0;
        CONTR(tmp)->container_below = NULL;
        CONTR(tmp)->container_above = NULL;
        esrv_close_container(CONTR(tmp));
        tmp = tmp2;
    }
    return 1;
}

/* examine the items in a container which gets readied or opened by player .
* Explode or trigger every trap & rune in there and free trapped monsters.
*/
int container_trap(object_t *const op, object_t *const container)
{
    int ret = 0;
    object_t *tmp, *next;
    tag_t tag = op->count; // Store the object tag to detect if object is no more valid
    FOREACH_OBJECT_IN_OBJECT(tmp, container, next)
    {
        if (tmp->type == RUNE) /* search for traps & runes */
        {
            ret++;
            spring_trap(tmp, op);

            // If object is no longer valid, it is likely killed by the trap (mainly theoretically happen for monsters)
            // We must abort to avoid using a stale pointer.
            if (!OBJECT_VALID(op, tag))
            {
                return ret;
            }

            // If a player is killed by the trap and teleported away, we break here.
            // I skip the pl != NULL validation, we need to trust. that a type player has a a valid custom attribut set
            // we cannot check on 1000 places, if this object is valid, when only some few places manipulate the ob = pl->ob and pl = CONTR(op) pointers
            // the few core manipulators need to work clean and not the rest of server code need to validate these connections
            if (op->type == PLAYER && CONTR(op)->last_death_tick == pticks)
            {
                return ret;
            }
        }
        else if (tmp->type == MONSTER) /* search for monsters living in containers */
        {
            ret++;
            free_container_monster(tmp, op);
            // Currently, monsters only deal damage during their own server tick.
            // However, if free_container_monster is ever updated to trigger
            // instant damage on-spawn, a safety check should be added here too.
        }
    }

    return ret;/* ret=0 -> no trap or monster found/exploded/freed */
}
