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

// say
/* This function is not to understimate when player talk alot
 * in areas which alot if map objects... This is one of this little extra cpu eaters
 * which adds cpu time here and there.
 * i added MSP_FLAG_MAGIC_EAR as map flag - later we should use a chained list in the map headers
 * perhaps. I also removed the npcs from the map search and use the target system.
 * This is needed because in a lot of cases in the past you were not able to target the
 * npc you want - if the search routine find another npc first, the other was silenced.
 * MT-2003
 */

// this is called from /say command and from plugin communicate wrapper
// todo logic has code for monsters, is this still used?
void communicate(object_t *op, char *txt)
{
    object_t *mark, *target;

    if (!txt)
        return;

    if (op->type == PLAYER)
    {
        /* Players can chat with a marked object in their inventory */
        if ((mark = find_marked_object(op)))
            if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_SAY, mark, op, NULL, txt, 0, 0, 0, NULL))
                return;
    }
    else if (*txt == '/') // op->type != PLAYER
    {
        /* npc chars can hook in here with monster:Communicate("/kiss Fritz"). */

        CommArray_s *csp;
        char        *cp; // no need to NULL here, strchr will do

        // split txt in command and parameter string
        if ((cp = strchr(++txt, ' '))) // strchr returns NULL if it finds no whitespace
        {
            *(cp++) = '\0'; // same as *cp = '\0'; cp++;

            // skip whitespaces
            while (*cp == ' ')
                cp++;

            if (*cp == '\0') // empty string or only whitespaces in string
                cp = NULL;
        }

        if ((csp = find_command_element(txt, EmoteCommands, EmoteCommandsSize)))
            csp->func(op, cp);

        return;
    }

    // this code can be reached with op->type != PLAYER && first char != '/'
    // monsters saying something to other monsters or magic ears? is this working and used somewhere?

    /* Search nearby for NPCs and magic ears. */
    // close area check with no priorities
    // multiply objects in say range could disturb the logics of each other

    int i;
    for (i = 0; i <= OVERLAY_5X5; i++)
    {
        map_t *m = op->map;
        sint16 x = op->x + OVERLAY_X(i),
               y = op->y + OVERLAY_Y(i);
        msp_t *msp = MSP_GET2(m, x, y);

        if (!msp)
            continue;

        if (msp->flags & (MSP_FLAG_MAGIC_EAR | MSP_FLAG_MONSTER)) /* quick check we have a magic ear */
        {
            object_t *next;

            /* ok, browse now only on demand */
            FOREACH_OBJECT_IN_MSP(target, msp, next)
            {
                /* search but avoid talking to self */
                if ((target->type == MAGIC_EAR ||
                     target->type == MONSTER ||
                     QUERY_FLAG(target, FLAG_SENTIENT)) &&
                     op != target)
                {
                    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_SAY, target, op, NULL, txt, 0, 0, 0, NULL))
                        return;
                }
            }
        }
    }

    /* Broadcast the say to others (players) nearby. */
    int flags = NDI_WHITE;

    if (op->type == PLAYER)
        flags |= (NDI_SAY | NDI_PLAYER);

    ndi_map(flags, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, NULL, "%s says: %s",
        QUERY_SHORT_NAME(op, NULL), txt);
}

/* Handle a player attempting to /talk.
 *
 * The way it all works is:
 *
 * When a player gives a /talk command first the server checks if he has a
 * marked inv item to talk to. If not, it checks his target. If he doesn't have
 * one or it's a player or invalid, we do a normal target cycle but ignoring
 * players (so both enemies and friends are fine),
 *
 * If we still can't find a target, a message is given (There's no-one around
 * to talk to!).
 *
 * If we found, or already had, a target, try to talk to it. Here we query its
 * sensing range (which is halved if the mob is asleep). If it's not in range
 * (or is out of LOS) we say so.
 *
 * If it is in range, we run the attached talk script, if any, as normal. After
 * this is run we wake up the mob. This means the script can check me.f_sleep
 * and respond accordingly if the player woke up the mob. ;) */
void talk_to_npc(player_t *pl, char *topic)
{
    object_t *mark, *target;

    if (!topic) // no topic we send client info to close the gui
    {
        gui_npc(pl->ob, GUI_NPC_MODE_NO, NULL);
        return;
    }

    /* If we have a marked, talkable object in the inventory, talk to it. */
    if ((mark = find_marked_object(pl->ob)) &&
        (mark->event_flags & PLUGIN_EVENT_FLAG(PLUGIN_EVENT_OBJECT_TALK)))
    {
        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TALK, mark, pl->ob, NULL, topic, 0, 0, 0, NULL);
        return;
    }

    /* If we have no or an invalid target or a valid target which is a player
     * (talk is player-mob only), look for a new one. */
     // todo if target is out of view (range 8) also search for a new target
    if (!OBJECT_VALID(pl->target_ob, pl->target_tag) ||
        pl->target_ob->type == PLAYER)
    {
        los_find_target(pl, LOS_TARGET_TALK, pl->target_index - 1, pl->socket.mapx * pl->socket.mapy - 1, 0, 0);
    }

    target = pl->target_ob;
    if (target && target->type != PLAYER)
    {
        rv_t rv;

        // we have sometimes a crash bug, happens very rarely, where we try to read from illegal memory
        // could be our objects have a invalid map pointer or x/y are not correct and MSP_RAW calcs a non allowed pointer
        // I add some lines to check the target object, before we call RV_GET_OBJ_TO_OBJ() to try to prevent crashing.
        if (!target->map)
        {
            LOG(llevBug, "BUG::talk_to_npc(): object >%s< has no map pointer.\n", target->name?target->name:"");
            return;
        }
        if (target->x < 0 || target->x >= target->map->width)
        {
            LOG(llevBug, "BUG::talk_to_npc(): object >%s< has invalid x = %d.\n", target->name?target->name:"", target->x);
            return;
        }
        if (target->y < 0 || target->y >= target->map->height)
        {
            LOG(llevBug, "BUG::talk_to_npc(): object >%s< has invalid y = %d.\n", target->name?target->name:"", target->y);
            return;
        }

        /* Is the target on this mapset and not too far away? */
        if (RV_GET_OBJ_TO_OBJ(pl->ob, target, &rv, RV_FLAG_DIAGONAL_D))
        {
            // great we use wisdom for monster agro and for talk range
            unsigned int range = MAX(1, target->stats.Wis);

            if (QUERY_FLAG(target, FLAG_SLEEP))
            {
                range = MAX(1, range / 2);
            }

            if (rv.distance <= range)
            {
                sint16 x = pl->socket.mapx_2 + rv.distance_x,
                       y = pl->socket.mapy_2 + rv.distance_y;

                /* Is it visible to the player? */
                if (!(pl->los_array[x][y] & (LOS_FLAG_BLOCKED | LOS_FLAG_OUT_OF_MAP)))
                {
                    if ((target->event_flags & PLUGIN_EVENT_FLAG(PLUGIN_EVENT_OBJECT_TALK)))
                    {
                        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_TALK, target, pl->ob, NULL, topic, 0, 0, 0, NULL);
                    }
                    else
                    {
                        gui_npc(pl->ob, GUI_NPC_MODE_NO, NULL);

                        if (target->msg)
                        {
                            ndi(NDI_NAVY | NDI_UNIQUE, 0, pl->ob, "%s",
                                          target->msg);
                        }
                        else
                        {
                            ndi(NDI_NAVY | NDI_UNIQUE, 0,
                                                 pl->ob, "%s has nothing to say.",
                                                 QUERY_SHORT_NAME(target, pl->ob));
                        }
                    }

                    /* Wake up target. Do it hear so the script can check
                     * me.f_sleep to see if the player's yakking interrupted
                     * the mob's snooze. */
                    CLEAR_FLAG(target, FLAG_SLEEP);

                    return;
                }
            }
        }

        ndi(NDI_UNIQUE, 0, pl->ob, "Your talk target is not in range!");
    }
    else
    {
        ndi(NDI_UNIQUE, 0, pl->ob, "There's no-one around to talk to!");
    }

    gui_npc(pl->ob, GUI_NPC_MODE_NO, NULL);

    return;
}

/* give order to client to open/close a (npc) gui communication interface */
// client sided gui communication interface is sending back user choices via talk command (see commands.c cs_cmd_talk)
void gui_npc(object_t *who, uint8 mode, const char *text)
{
    NewSocket *ns = &CONTR(who)->socket;

    SOCKBUF_REQUEST_BUFFER(ns, SOCKET_SIZE_SMALL);

    if (mode == GUI_NPC_MODE_NO ||
        mode >= GUI_NPC_MODE_END)
    {
        SockBuf_AddChar(ACTIVE_SOCKBUF(ns), GUI_NPC_MODE_NO); // close
    }
    else
    {
        SockBuf_AddChar(ACTIVE_SOCKBUF(ns), mode);

        if (text)
        {
            SockBuf_AddString(ACTIVE_SOCKBUF(ns), text, strlen(text)); // open
        }
    }

    SOCKBUF_REQUEST_FINISH(ns, SERVER_CMD_INTERFACE, SOCKBUF_DYNAMIC);
}
