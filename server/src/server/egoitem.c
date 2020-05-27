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

/* OVERVIEW
 *
 * An egoitem is any non-system object which is not an entity (but see below
 * for more exact criteria) which is, actually or potentially, bound to the
 * 'ego' of a player, guild, or clan.
 *
 * REPRESENTATION
 *
 * This is represented by two attributes.
 *
 * ->egomode is the mode of the egoitem where:
 *
 * -1 (EGOITEM_MODE_UNBOUND) (or lower) means the object may be bound but
 * isn't (yet).
 *
 * 1 (EGOITEM_MODE_PLAYER), 2 (EGOITEM_MODE_GUILD), and 3 (EGOITEM_MODE_CLAN)
 * mean the object is bound to a particular ego.
 *
 * 0 means the object is not and can not be bound to an ego, ie, is not an
 * egoitem (but see scripts below).
 *
 * ->egoname is the ego (name, obviously) to which the egoitem is bound.
 *
 * There is also a flag, egolock. When set, a bound egoitem CAN NOT be
 * un/rebound. While the egolock flag can be set by a script (see
 * object:MakeEgo()), it CAN NOT be cleared except by special server code or
 * directly editing, eg. a player save file.
 *
 * As described below, just about any object (besides players) can have any or
 * all of ->egomode, ->egonamw, and egolock set. though only a limited subset
 * can be egoitems. This subset may grow in future and it is recommended that
 * the three attributes are NOT hijacked for use other than described here.
 *
 * USING AN EGOITEM
 *
 * A player cannot pick up, apply, or otherwise use an egoitem bound to the
 * wrong ego (see below). However, he can drop or unapply such an egoitem
 * already in his inv -- so no guild ego manacles when you leave the guild.
 *
 * The references to apply/use are important. The most common kind of egoitem
 * is an item of equipment in a player's inv, such as a ring or a hat. More
 * specifically this is a portable object whose use can be toggled with
 * /apply. In fact, any manually appliable object can be an egoitem, including
 * single use items, such as a potion, and non-portable things, such as an
 * exit. The egoitem can only be applied when the player DOES share the ego.
 *
 * Egoitems have been extended to include things which are triggered by an 
 * entity moving on/off them (or vice versa). In these cases the egoitem will
 * only activate when the entity DOES NOT share the ego (but any side effects
 * will affect any entity, regardless of ego).
 *
 * Doors can also be egoitems. Only an entity which DOES share the ego can
 * open it (but any entity can pass through whilst open, regardless of ego).
 *
 * Monsters can neither be egoitems nor directly be the subject ego. However,
 * they can have ->egomode and ->egoname which allow them to similar access to
 * the above egoitems as appropriately egoed players. Additionally, an
 * ->egoname of "*" allows access to any bound egoitem of the same mode (and,
 * if ->egomode is EGOITEM_MODE_UNBOUND, any bound egoitem of any mode).
 *
 * BINDING AN EGOITEM
 *
 * Players can bind an unbound egoitem to themselves only, and once only, with
 * the /egobind command. They can not unbind. The item must be in the player's
 * inv.
 *
 * Maps and arches and code can obviously fiddle about with the attributes as
 * they please. While scripts can only read the relevant attributes directly,
 * they can use the object:MakeEgo() method to write them (adhering to the
 * rules above). Therefore */

#include "global.h"

/* egoitem_check() queries whether who can perform the type of action
 * specified on what.
 *
 * who should be an entity.
 *
 * what should not be an entity. It may or may not be an egoitem (that's kinda
 * what the function determines).
 *
 * action is <0 for apply or similar, >0 for get or similar, or =0 for
 * unapply, drop, or anything not covered previously.
 *
 * The return is:
 *     -1 = what is unbound egoitem but only if action is <0
 *      1 = what is egoitem bound to wrong player
 *      2 = what is egoitem bound to wrong guild
 *      3 = what is egoitem bound to wrong clan
 *
 * In all other cases (including where what is not an egoitem), the return is
 * 0. */
sint8 egoitem_check(object_t *who, object_t *what, sint32 action)
{
    player_t *pl;
    sint8     mode;
    shstr_t  *name;

    /* Sanity. */
    if (!who ||
        !what)
    {
        LOG(llevBug, "BUG:: egoitem_check(): Sanity!\n");
        return EGOITEM_MODE_PLAYER;
    }

    /* Where action is not relevant to ego or who is not an entity or what is
     * an entity always return 0. In practice, in these cases probably this
     * function should not be called at all, but JIC. */
    if (action == 0 ||
        (who->type != PLAYER &&
         who->type != MONSTER) ||
        (what->type == PLAYER &&
         what->type == MONSTER))
    {
        return 0;
    }

    /* SA/GM are not affected by ego. */
    if ((pl = (who->type == PLAYER) ? CONTR(who) : NULL) &&
        (pl->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)))
    {
        return 0;
    }

    mode = what->egomode;
    name = what->egoname;

    if (mode > 0)
    {
        if (pl)
        {
            if ((mode == EGOITEM_MODE_PLAYER &&
                 who->name != name) ||
                (mode == EGOITEM_MODE_GUILD &&
                 (!pl->guild_force ||
                  pl->guild_force->slaying != name)) ||
                (mode >= EGOITEM_MODE_CLAN &&
                 1)) // TODO: player clans unimplemented
            {
                ndi(NDI_UNIQUE, 0, who, "%s is not bound to your ego!",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
                return mode;
            }
        }
        else
        {
            if (mode == EGOITEM_MODE_PLAYER ||
                (who->egomode != EGOITEM_MODE_UNBOUND &&
                 who->egomode != mode) ||
                (who->egoname != shstr_cons.any &&
                 who->egoname != name))
            {
                return mode;
            }
       }
    }
    /* Here, any other value is interpreted as UNBOUND (for robustness). */
    else if (mode < 0 &&
        action < 0)
    {
        ndi(NDI_UNIQUE, 0, who, "This is an unbound ego item!\nType \"/egobind\" for more info about applying it!");
        return EGOITEM_MODE_UNBOUND;
    }

    return 0;
}

/* egoitem_old_to_new() is a non-ideal way to update old style egoitems to
 * new. */
void egoitem_old_to_new(object_t *what)
{
    char  buf[MEDIUM_BUF];
    char *cp;

    /* Sanity. */
    if (!what)
    {
        LOG(llevBug, "BUG:: egoitem_old_to_new(): Sanity!\n");
        return;
    }

    if (what->egomode <= 0 ||
        what->egoname ||
        !what->name ||
        !strcpy(buf, what->name) ||
        !(cp = strchr(buf, '\'')))
    {
        LOG(llevMapbug,"OBJBUG:: Object %s thinks it is an egoitem but is misconfigured!\n",
            STRING_OBJ_NAME(what));
        return;
    }

    *cp ='\0';
    cp += 3;
    SHSTR_FREE_AND_ADD_STRING(what->name, cp);
    SHSTR_FREE_AND_ADD_STRING(what->egoname, buf);
}

int command_egobind ( object_t *op, char *params)
{
    object_t *mark;

    /* Sanity. */
    if (!op ||
        op->type != PLAYER)
    {
        LOG(llevBug, "BUG:: command_egobind(): Sanity!\n");
        return COMMANDS_RTN_VAL_ERROR;
    }

    /* There are 3 criteria to egobind an item. */
    /* #1: Need to mark an item first. */
    if (!(mark = find_marked_object(op)))
    {
        ndi(NDI_UNIQUE, 0,op, "First mark an ego item, then type: ~/egobind~");
        return COMMANDS_RTN_VAL_ERROR;
    }
    /* #2: Marked item must be egobindable. */
    else if (mark->egomode != EGOITEM_MODE_UNBOUND)
    {
        ndi(NDI_UNIQUE, 0,op, "Your marked item %s is not an unbound ego item!",
            QUERY_SHORT_NAME(mark, NULL));
        return COMMANDS_RTN_VAL_ERROR;
    }
    /* #3: Must explicitly confirm marked item's count. */
    if (!params ||
        mark->count != (uint32)strtoul(params, NULL, 10))
    {
        ndi(NDI_UNIQUE, 0,op, "To bind %s type: ~/egobind %u~",
            QUERY_SHORT_NAME(mark, op), mark->count);
        return COMMANDS_RTN_VAL_ERROR;
    }

    ndi(NDI_UNIQUE, 0, op, "You have bound %s to your ego!",
        query_name(mark, op, ARTICLE_DEFINITE, 0));
    mark->egomode = EGOITEM_MODE_PLAYER;
    SHSTR_FREE_AND_ADD_REF(mark->egoname, op->name);
    play_sound_player_only(CONTR(op), SOUND_LEARN_SPELL, SOUND_NORMAL, 0, 0);
    return COMMANDS_RTN_VAL_OK;
}
