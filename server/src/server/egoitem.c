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
 * An egoitem is any non-system object bound to the 'ego' of a player, account, guild, or clan.
 *
 * egomode
 *
 * -1 (EGOITEM_MODE_UNBOUND) means the object must be bind to EGOITEM_MODE_PLAYER to use it
 * 0 can be bind for fun to a player EGOITEM_MODE_FUN
 * 1 (EGOITEM_MODE_PLAYER), 2 (EGOITEM_MODE_GUILD), 3 (EGOITEM_MODE_CLAN)
 * 4 (EGOITEM_MODE_ACCOUNT), 5 (EGOITEM_MODE_FUN)
 *
 * egoname can be playername, accountname, guildname, clanname or * for monsters
 *
 * egolock is deprecated and not used in server code
 *
 * USING AN EGOITEM
 *
 * A player cannot pick up, apply, or otherwise use an egoitem bound to the wrong ego.
 * But he can drop or unapply such an egoitem already in his inventory.
 *
 * The references to apply/use are important. The egoitem can only be applied when the player share the ego.
 *
 * Egoitems have been extended to include things which are triggered by an
 * entity moving on/off them (or vice versa). In these cases the egoitem will
 * only activate when the entity DOES NOT share the ego (but any side effects
 * will affect any entity, regardless of ego).
 *
 * Doors can also be egoitems. Only player/monster with same ego can open. When open all can pass through.
 *
 * Monsters can not the subject ego. Instead Egomode and egoname is used to allow them access to egoitems.
 * This is restricted to EGOITEM_MODE_GUILD and EGOITEM_MODE_CLAN.
 * egoname * allows access to any bound egoitem of the same mode.
 *
 * BINDING AN EGOITEM
 *
 * Players can bind to themselves only, with the /egobind command.
 * They can also unbind EGOITEM_MODE_FUN items.
 * To unbind other bindings they need SA or scripts.
 *
 * Maps and arches and code can obviously fiddle about with the attributes as they please.
 * for example egoname is used for player instanced maps
 * While scripts can only read the relevant attributes directly,
 * they must use the object:MakeEgo() or object:ChangeEgomode() method to write them. */

#include "global.h"

/* egoitem_check() queries whether who can perform the type of action specified on what.
 *
 * who should be an entity.
 *
 * what should not be an entity. It may or may not be an egoitem (that's kinda
 * what the function determines).
 *
 * action is <0 for apply ... , >0 for get ... , 0 for unapply, drop, ...
 *
 * The return is:
 *     -1 = what is unbound egoitem but only if action is <0
 *      1 or 5 = what is egoitem bound to wrong player
 *      2 = what is egoitem bound to wrong guild
 *      3 = what is egoitem bound to wrong clan
 *      4 = what is egoitem bound to wrong account
 *      0 = what is not restricted to use it
 */
int8_t egoitem_check(object_t *who, object_t *what, int32_t action)
{
    player_t *pl;
    int8_t     mode;
    shstr_t  *name;

    /* Sanity. */
    if (!who ||
        !what)
    {
        LOG(llevBug, "BUG:: egoitem_check(): Sanity!\n");
        return EGOITEM_MODE_PLAYER;
    }

    /* Action is not relevant to ego or who is not PLAYER/MONSTER or what is PLAYER/MONSTER*/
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
            if (((mode == EGOITEM_MODE_PLAYER || mode == EGOITEM_MODE_FUN) && who->name != name) ||
                (mode == EGOITEM_MODE_GUILD && (!pl->guild_force || pl->guild_force->slaying != name)) ||
                (mode == EGOITEM_MODE_CLAN) || // TODO: player clans unimplemented
                (mode == EGOITEM_MODE_ACCOUNT && (!pl->account_name || pl->account_name != name)))
            {
                ndi(NDI_UNIQUE, 0, who, "%s is not bound to your ego!",
                    query_name(what, who, ARTICLE_DEFINITE, 0));
                return mode;
            }
        }
        else
        {
            // non players have no access to player only modes
            // non players are restricted to guild/clan mode here
            if (mode == EGOITEM_MODE_PLAYER || mode == EGOITEM_MODE_FUN || mode == EGOITEM_MODE_ACCOUNT ||
                (who->egomode != mode) || // non players have only access, when they share mode
                (who->egoname != shstr_cons.any && who->egoname != name)) // only allowed when name is * or same
            {
                return mode;
            }
       }
    }
    // not allowed to apply
    else if (mode < 0 && action < 0)
    {
        ndi(NDI_UNIQUE, 0, who, "This is an unbound ego item!\nType \"/egobind\" for more info about applying it!");
        return EGOITEM_MODE_UNBOUND;
    }

    return 0;
}

/* egoitem_old_to_new() is a non-ideal way to update old style egoitems to new. */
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

// command for players to egobind items, also to unbind EGOITEM_MODE_FUN items
// player can't bind/unbind to guild, clan, account, this must be done by SA or scripts
int command_egobind(object_t *op, char *params)
{
    object_t *mark;

    /* Sanity. */
    if (!op ||
        op->type != PLAYER)
    {
        LOG(llevBug, "BUG:: command_egobind(): Sanity!\n");
        return COMMANDS_RTN_VAL_ERROR;
    }

    // Need to mark an item first.
    if (!(mark = find_marked_object(op)))
    {
        ndi(NDI_UNIQUE, 0,op, "First mark an ego item, then type: ~/egobind~");
        return COMMANDS_RTN_VAL_ERROR;
    }

    // EGOITEM_MODE_FUN are allowed to be unbound
    if (mark->egomode == EGOITEM_MODE_FUN)
    {
        // but we need to check, if this is really our item
        if (egoitem_check(op, mark, 0))
        {
            ndi(NDI_UNIQUE, 0,op, "You have not the power to unbind %s!",
                QUERY_SHORT_NAME(mark, NULL));
            return COMMANDS_RTN_VAL_ERROR;
        }

        ndi(NDI_UNIQUE, 0, op, "You have unbound %s!",
        query_name(mark, op, ARTICLE_DEFINITE, 0));
        mark->egomode = 0;
        SHSTR_FREE(mark->egoname);
        play_sound_player_only(CONTR(op), SOUND_LEARN_SPELL, SOUND_NORMAL, 0, 0);
        OBJECT_UPDATE_UPD(mark, UPD_NAME);
        return COMMANDS_RTN_VAL_OK;
    }
    if (mark->egomode > 0)
    {
        ndi(NDI_UNIQUE, 0,op, "You have not the power to unbind %s!",
                QUERY_SHORT_NAME(mark, NULL));
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (mark->egomode < 0) // egomode=0 items need not the extra "type in count" logic
    {
        // EGOITEM_MODE_UNBOUND items needs explicitly a confirm marked item's count.
        if (!params ||
            mark->count != (uint32_t)strtoul(params, NULL, 10))
        {
            ndi(NDI_UNIQUE, 0,op, "To bind %s type: ~/egobind %u~",
                QUERY_SHORT_NAME(mark, op), mark->count);
            return COMMANDS_RTN_VAL_ERROR;
        }
    }

    ndi(NDI_UNIQUE, 0, op, "You have bound %s to your ego!",
        query_name(mark, op, ARTICLE_DEFINITE, 0));
    mark->egomode = mark->egomode?EGOITEM_MODE_PLAYER:EGOITEM_MODE_FUN; // 0 mode goes to fun, all others to player
    SHSTR_FREE_AND_ADD_REF(mark->egoname, op->name);
    play_sound_player_only(CONTR(op), SOUND_LEARN_SPELL, SOUND_NORMAL, 0, 0);
    OBJECT_UPDATE_UPD(mark, UPD_NAME);
    return COMMANDS_RTN_VAL_OK;
}

// !this is only for SA to manipulate ego items
// op is the operator, obj the object to ego bind
// mode is mode we want - mode sanity check should be outside (command_change_attribute egomode, GameObject_Change_Egomode)
// pl could be an optional target, then the item is bound to this players ego, guild, clan, account
// todo
// someone designed this "nice" special handling for monsters and SA can pickup monsters and mark them
// so SA can also change monsters. Normally for monsters its only "allowed" to ego to guild or clan
// so SA should watch here, if they want to use this command on monsters.
// There is also no implementation to write * to monster ego name (mode to allow monster every egobinded item to guild/clan)
// did we anywhere use this feature or is this only blowing up code (never used/useless)?
// Also it would make more sense to ego monsters to the players (pets, summoned monsters) instead of abusing ego this old way
// Perhaps could be both, monster can be egoed to clan/guilds so they can interact with clan/guild binded objects
// Monster can be bound to players, then they are their pets/summoned creatures
// also the implementation of this extra * logic for monsters is questionable, when we can only bind them to guild/clans
// then there is no need for a * , instead the guildname/clanname should be binded
// where is the sense to bind to guilds/clans and then say, ey you can pick up every guild/clan item, independent the guild/clan you are in?
int change_egomode(object_t *op, object_t *obj, int mode, player_t *pl)
{
    if (!op || !obj) return 1;
    if (!pl) pl=CONTR(op); // if no player is send, we do the operation on operator player object
    if (!pl || !pl->ob) return 1;
    // so now we need for sure pl->ob to access the correct player object
    // and op is the player where we must send ndi messages, if we want do this.

    // first free old string bindings and make this item unbound
    // so we can fix for sure also bugged objects or error scenarios, like no guild in, ...
    if (obj->egoname) SHSTR_FREE(obj->egoname);
    obj->egomode = 0;

    // then build the new string bindings if needed
    if (mode == EGOITEM_MODE_PLAYER || mode == EGOITEM_MODE_FUN)
    {
        if (!pl->ob->name) return 1;
        SHSTR_FREE_AND_ADD_REF(obj->egoname, pl->ob->name);
    }
    else if (mode == EGOITEM_MODE_GUILD)
    {
        if (!pl->guild_force || !pl->guild_force->slaying) return 1;
        SHSTR_FREE_AND_ADD_REF(obj->egoname, pl->guild_force->slaying);
    }
    else if (mode == EGOITEM_MODE_CLAN)
    {
        // clan is not implemented, but someone loved to implement clan bindings
        // looks like we need to build this same way like guilds, with a kind of clan_force
        // atm EGOITEM_MODE_CLAN has no egoname, we allow to set this without names for testing this feature
    }
    else if (mode == EGOITEM_MODE_ACCOUNT)
    {
        if (!pl->account_name) return 1;
        SHSTR_FREE_AND_ADD_REF(obj->egoname, pl->account_name);
    } // everything else only set new obj->egomode

    // finally we can set the new mode
    obj->egomode = mode;
    return 0;
}