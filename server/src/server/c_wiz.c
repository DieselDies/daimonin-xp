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

#ifndef WIN32 /* ---win32 exclude unix headers */
#include <sys/types.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#endif /* end win32 */

#ifdef HAVE_ARPA_INET_H
#include <arpa/inet.h>
#endif

typedef enum {
    CREATE,
    GENERATE,
    SPAWN
} CreateMode_t;

/* Declare some local helper functions for command_ban() */
static int BanList(object_t *op, ENUM_BAN_TYPE ban_type);
static int BanAdd(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int s);
static int BanAddToBanList(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int s);
static int BanRemove(object_t *op, ENUM_BAN_TYPE ban_type, char *str);
static int BanRemoveFromBanList(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int mute);

static int CreateObject(object_t *op, char *params, CreateMode_t mode);
static int CheckAttributeValue(char *var, char *val, CreateMode_t mode);

/*
 * Helper function get an object somewhere in the game
 * Returns the object_t which has the count-variable equal to the argument.
 */

static object_t * find_object(int i)
{
    /* i is the count - browse ALL and return the object_t */
    return NULL;
}

int command_kick(object_t *op, char *params)
{
    player_t     *pl;
    const char *kicker_name,
               *kickee_name;
    int         ticks;

    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    if (!(pl = find_player(params)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player.");

        return COMMANDS_RTN_VAL_ERROR;
    }

#if 0 // Kicking yourself is funny, a real votewinner :)
    if (pl->ob == op)
    {
        ndi(NDI_UNIQUE, 0, op, "You can't kick yourself!");

        return COMMANDS_RTN_VAL_ERROR;
    }
#endif

    /* Remember the names before we get kickhappy. */
    kicker_name = STRING_OBJ_NAME(op);
    kickee_name = STRING_OBJ_NAME(pl->ob);

    /* Get kickhappy. */
    pl->socket.status = Ns_Dead;
    pl->state |= ST_KICKED;

    /* Hopefully impossible. */
    if ((pl = find_player(params)))
    {
        LOG(llevBug, "BUG:: %s/command_kick(): %s is kickproof!\n",
            __FILE__, kickee_name);
        ndi(NDI_UNIQUE, 0, op, "%s has resisted your kick!",
                             kickee_name);

        return COMMANDS_RTN_VAL_ERROR;
    }

    /* we kicked player params succesfull.
     * Now we give him a 1min temp ban, so he can
     * think about it.
     * If its a "technical" kick, the 10 sec is a protection.
     * Perhaps we want reset a map or whatever. */
    ticks = (int)(pticks_second * 60); // pticks_second is uint32, then *60 and then the typcast to int (sint32)? luckyly pticks_seconds is mostly around 8
    add_ban_entry(NULL, params, NULL, ticks, ticks); // Note - obviously no need to call remove_ban_entry() here

    return COMMANDS_RTN_VAL_OK;
}

int command_reboot(object_t *op, char *params)
{
    char  *cp = NULL;
    shstr_t *subcommand = NULL;
    int    time = 300;

    if (!op ||
        op->type != PLAYER ||
        !CONTR(op))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    /* No subcommand? Default to restart. */
    if (!params)
    {
        SHSTR_FREE_AND_ADD_STRING(subcommand, subcommands.restart);
    }
    /* Otherwise we need to make a working copy of params (because we may write
     * to it), and take the first word as the shstr_t subcommand. */
    else
    {
        char buf[MEDIUM_BUF];

        sprintf(buf, "%s", params);

        if ((cp = strchr(buf, ' ')))
        {
            *(cp++) = '\0';

            while (*cp == ' ')
            {
                cp++;
            }
        }

        SHSTR_FREE_AND_ADD_STRING(subcommand, buf);
    }

    /* Cancel scheduled reboot. */
    if (subcommand == subcommands.cancel)
    {
        SHSTR_FREE(subcommand);
        shutdown_agent(-2, SERVER_EXIT_NORMAL, CONTR(op), NULL);

        return COMMANDS_RTN_VAL_OK_SILENT;
    }
    /* Restart server. */
    else if (subcommand == subcommands.restart)
    {
        SHSTR_FREE(subcommand);
#if defined DAI_DEVELOPMENT_CODE
        time = 15;
#elif defined DAI_DEVELOPMENT_CONTENT
        time = 60;
#else
        time = 300;
#endif

        if (cp)
        {
            sscanf(cp, "%d", &time);
        }

        /* Gmasters below SA have a minimum reboot time of 30s. */
        if (!(CONTR(op)->gmaster_mode & GMASTER_MODE_SA) &&
            time < 30)
        {
            time = 30;
        }

        shutdown_agent(time, SERVER_EXIT_RESTART, CONTR(op),
                       "Server will recompile and arches and maps will be updated.");

        return COMMANDS_RTN_VAL_OK_SILENT;
    }
    /* Shutdown server. */
    else if (subcommand == subcommands.shutdown)
    {
        SHSTR_FREE(subcommand);

        /* Shutdown is special so we restrict it further (hopefully to people
         * who can start it up again). */
        if (!(CONTR(op)->gmaster_mode & GMASTER_MODE_SA))
        {
            ndi(NDI_UNIQUE, 0, op, "You have insufficient permission to shutdown the server.");

           return COMMANDS_RTN_VAL_ERROR;
        }

        time = 0;

        if (cp)
        {
            sscanf(cp, "%d", &time);
        }

        shutdown_agent(time, SERVER_EXIT_SHUTDOWN, CONTR(op),
                       "Server will shutdown and not reboot.");

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    /* Unknown subcommand. */
    SHSTR_FREE(subcommand);

    return COMMANDS_RTN_VAL_SYNTAX;
}

/* command_goto() causes the player op to relocate to the coordinates specified
 * in params. These should be of the form '<path>[ <x> <y>]'.
 *
 * <x> <y> default to -1 -1 and if outside the map (determined by <path>)
 * boundaries they are reset to that map's default entry coordinates.
 *
 * <path> determines the map. Currently this is only designed to work with
 * multiplayer or (in limited circumstances) unique maps (read apartments). Ie,
 * not instances.
 *
 * If <path> starts with '/' it is read as an absolute path in maps. Otherwise,
 * it is relative to the map op is currently on. Eg,
 * '/planes/demon_plane/world_0000' is absolute but 'world_0000' works the same
 * if op is already on /planes/demon_plane/world_1111. Perhaps more usefully,
 * 'underground_city/main_map_0000' also works and '../world_1111' to  get back.
 *
 * In any case these are always loaded as multiplayer maps.
 *
 * If no <path> is specified, op's save point is used.
 *
 * If <path> is @NAME then the named player's (if online) apt is used (a unique
 * map). Only GMs/SAs can goto apts. */
int command_goto(object_t *op, char *params)
{
    player_t    *pl;
    char       name[MAXPATHLEN] = {"\0"},
               buf[MAXPATHLEN];
    sint16     x = -1,
               y = -1;
    shstr_t     *orig_path_sh = NULL,
              *path_sh = NULL;
    uint32     flags = 0;
    map_t *m = NULL;
    msp_t  *msp;

    if (!op ||
        op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (params)
    {
        sscanf(params, "%s %hd %hd", name, &x, &y);
    }

    if (name[0] == '@')
    {
        player_t *other = find_player(name + 1);
        object_t *this,
               *next;

        if (!other)
        {
            ndi(NDI_UNIQUE, 0, op, "No such player!");

            return COMMANDS_RTN_VAL_OK_SILENT;
        }

        FOREACH_OBJECT_IN_OBJECT(this, other->ob, next)
        {
            if (this->name &&
                this->arch == archetype_global._player_info &&
                !strcmp(this->name, "APARTMENT_INFO"))
            {
                break;
            }
        }

        if (!this)
        {
            ndi(NDI_UNIQUE, 0, op, "|%s| has no apartment so you're not going there!",
                other->quick_name);

            return COMMANDS_RTN_VAL_OK_SILENT;
        }

        orig_path_sh = create_safe_path_sh(this->title);
        path_sh = create_unique_path_sh(other->ob->name, orig_path_sh);
        flags = MAP_STATUS_UNIQUE;
        m = ready_map_name(path_sh, orig_path_sh, flags, op->name, 0);
        SHSTR_FREE(orig_path_sh);
        SHSTR_FREE(path_sh);

        if (!m)
        {
            ndi(NDI_UNIQUE, 0, op, "Map '%s' does not exist! You're going nowhere!",
                buf);
            return COMMANDS_RTN_VAL_ERROR;
        }
        else if ((m->status & MAP_STATUS_UNIQUE) &&
                 m->reference != op->name &&
                 !(pl->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)))
        {
            ndi(NDI_UNIQUE, 0, op, "You don't have permission to enter someone else's apartment!");
            return COMMANDS_RTN_VAL_OK_SILENT;
        }
    }
    else
    {
        /* No path: Goto savebed. */
        if (name[0] == '\0')
        {
            SHSTR_FREE_AND_ADD_STRING(orig_path_sh, CONTR(op)->orig_savebed_map);
            SHSTR_FREE_AND_ADD_STRING(path_sh, CONTR(op)->savebed_map);
            flags = CONTR(op)->bed_status;
            x = CONTR(op)->bed_x;
            y = CONTR(op)->bed_y;
        }
        /* Absolute. */
        else if (name[0] == '/')
        {
            if (check_path(normalize_path("/", name, buf), 1) != -1)
            {
                orig_path_sh = create_safe_path_sh(buf);
                SHSTR_FREE_AND_ADD_REF(path_sh, orig_path_sh);
                flags = MAP_STATUS_MULTI;
            }
        }
        /* Relative. */
        else
        {
            if (check_path(normalize_path(CONTR(op)->orig_map, name, buf), 1) != -1)
            {
                orig_path_sh = create_safe_path_sh(buf);
                SHSTR_FREE_AND_ADD_REF(path_sh, orig_path_sh);
                flags = MAP_STATUS_MULTI;
            }
        }

        if (path_sh)
        {
            m = ready_map_name(path_sh, orig_path_sh, flags, op->name, 0);
            SHSTR_FREE(orig_path_sh);
            SHSTR_FREE(path_sh);
        }

        if (!m)
        {
            ndi(NDI_UNIQUE, 0, op, "Map '%s' does not exist! You're going nowhere!",
                buf);
            return COMMANDS_RTN_VAL_ERROR;
        }
    }

    if (OUT_OF_REAL_MAP(m, x, y))
    {
        x = MAP_ENTER_X(m);
        y = MAP_ENTER_Y(m);
    }

    msp = MSP_RAW(m, x, y);
    (void)enter_map(op, msp, NULL, OVERLAY_FORCE | OVERLAY_FIRST_AVAILABLE | OVERLAY_FIXED, 0);
    SHSTR_FREE(orig_path_sh);
    SHSTR_FREE(path_sh);
    return COMMANDS_RTN_VAL_OK_SILENT;
}

int command_create(object_t *op, char *params)
{
    return CreateObject(op, params, CREATE);
}

int command_generate(object_t *op, char *params)
{
    return CreateObject(op, params, GENERATE);
}

int command_spawn(object_t *op, char *params)
{
    return CreateObject(op, params, SPAWN);
}

// [/command] is handled extern and set the mode (SPAWN, GENERATE, CREATE)
// command params is handled intern and uses the format [nrof] [magic] [arch name] [attributename attributevalue] [attributename attributevalue] ...
// also [amask ...] is possible, like "/create sandals amask boots_damage_7"
// type is not allowed
// first parameter must be quantity value (nrof) or arch name
// if first is nrof, second must be magic value or arch name
// if second is magic, third must be arch name
// GENERATE can not be used to spawn monsters or generate system/donation items

// I cleaned function, added clone looping instead of parse looping and prevent server looping over 100
// nrof cap for non stackable is 100, for stackable is 100000
// "/create 10 dagger" will generate 10 non stacked daggers, where "/create dagger nrof 10" will create 10 stacked daggers
// these daggers only stack initial once, such stacks should not be given to players
// set_abs_magic capping magic range from -10 to 10, also when coming from attribute/mask definition
// the logic around negativ magic values leading to cursed items is no where used atm, but interesting concept perhaps?
// I am not sure if we want keep this system?
// Parsing uses string buffers and sscanf, this could be optimized for more speed, lesser memory usage and more savety
// but it's a frequently rar used wiz command here, atm we have more important things todo
static int CreateObject(object_t *op, char *params, CreateMode_t mode)
{
    int        nrof, magic, set_magic, set_nrof, i;
    char      *cp,
               str[MEDIUM_BUF],
               var[LARGE_BUF] = "",
               val[LARGE_BUF] = "";
    object_t    *tmp, *tmp2;
    archetype_t *at;
    artifact_t  *art;

    if (op == NULL || op->type != PLAYER) // no player
        return COMMANDS_RTN_VAL_ERROR;

    if (params == NULL)
        return COMMANDS_RTN_VAL_SYNTAX; // NULL params

    cp = get_token(params, str, 0);
    if (str[0] == '\0')
        return COMMANDS_RTN_VAL_SYNTAX; // empty params

    set_nrof = 0; // flag
    set_magic = 0; // flag
    magic = 0; // for value coming from wiz command

    if (sscanf(str, "%d", &nrof)) // if first parameter is valid number it is the quantity(nrof)
    {
        if (nrof < 1)
        {
            ndi(NDI_UNIQUE, 0, op, "First parameter must be nrof > 0 or archetype name.");
            return COMMANDS_RTN_VAL_ERROR;
        }
        set_nrof = 1;

        // Second parameter may be magic bonus (only if quantity was specified), or blank
        cp = get_token(cp, str, 0);
        if (str[0] == '\0')
            return COMMANDS_RTN_VAL_SYNTAX; // missing params

        if (sscanf(str, "%d", &magic))
        {
            set_magic = 1;
            // restrict magic in range -10 to 10 is done in set_abs_magic in treasure.c

            // Next parameter *must* be arch name
            cp = get_token(cp, str, 0);
            if (str[0] == '\0')
                return COMMANDS_RTN_VAL_SYNTAX;
        }
    }
    else
    {
        nrof = 1; // default
    }
    // when coming here, str should be the arch name

    // Check if str is a valid archetype
    at = find_archetype(str);
    if (at == NULL)
    {
        ndi(NDI_UNIQUE, 0, op, "No such archetype name: %s.", str);
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (at->more)
    {
        ndi(NDI_UNIQUE, 0, op, "Can't create multiparts.");
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (at->clone.type == PLAYER)
    {
        ndi(NDI_UNIQUE, 0, op, "Can't create players!");
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (mode == GENERATE)
    {
        if (at->clone.type == MONSTER)
        {
            ndi(NDI_UNIQUE, 0, op, "Generate cannot be used to create mobs.");
            return COMMANDS_RTN_VAL_ERROR;
        }
        else if (QUERY_FLAG(&at->clone, FLAG_SYS_OBJECT))
        {
            ndi(NDI_UNIQUE, 0, op, "Generate cannot be used to create system objects.");
            return COMMANDS_RTN_VAL_ERROR;
        }
        else if (QUERY_FLAG(&at->clone, FLAG_DONATION_ITEM)) // this don't work, when donation items miss the flag
        {
            ndi(NDI_UNIQUE, 0, op, "Generate cannot be used to create donation items.");
            return COMMANDS_RTN_VAL_ERROR;
        }
    }

    if (mode == SPAWN)
        if (at->clone.type != MONSTER)
        {
            ndi(NDI_UNIQUE, 0, op, "Spawn must only be used to create mobs.");
            return COMMANDS_RTN_VAL_ERROR;
        }

    tmp = arch_to_object(at); // start object data with the arch data

    // Read the remaining attribute / value pairs
    art = NULL;
    do
    {
        cp = get_token(cp, str, 0);

        if (str[0] == '\0')
            break;
        // amask is handled differently to other attributes
        else if (!strcmp(str, "amask"))
        {
            cp = get_token(cp, str, 0);

            if (str[0] == '\0')
                return COMMANDS_RTN_VAL_SYNTAX;

            // Does this arch actually have any artifacts?
            if (find_artifactlist(at->clone.type) == NULL)
                ndi(NDI_UNIQUE, 0, op, "No artifact list for type %d\n", at->clone.type);
            else
            {
                // Only allowed to apply one amask to each arch
                if (!art)
                {
                    art = find_artifact(str);

                    if (art)
                        if (legal_artifact_combination(tmp, art))
                            give_artifact_abilities(tmp, art);
                        else
                        {
                            ndi(NDI_UNIQUE, 0, op, "Illegal artifact combination ([%d] of %s)", at->clone.type, str);
                            art = NULL;
                        }
                    else
                        ndi(NDI_UNIQUE, 0, op, "No such artifact ([%d] of %s)", at->clone.type, str);
                }
            }
        }  // end of str == amask
        else if (!strcmp(str, "type"))
        {
            ndi(NDI_UNIQUE, 0, op, "Cannot set type -- choose a different archetype instead!");
            return COMMANDS_RTN_VAL_ERROR;
        }
        else
        { // any other parameter
            strcpy(var, str); // Save the variable name
            cp = get_token(cp, str, 1);

            if (str[0] == '\0')
                return COMMANDS_RTN_VAL_SYNTAX;

            strcpy(val, str); // Save the value

            // Check for restrictions
            if (CheckAttributeValue(var, val, mode))
            {
                if (set_variable(var, val, tmp) < 0)
                    ndi(NDI_UNIQUE, 0, op, "Unknown variable '%s'", var);
                else
                    ndi(NDI_UNIQUE, 0, op, "(%s#%d)->%s=%s", tmp->name, tmp->count, var, val);
            }
            else
                ndi(NDI_UNIQUE, 0, op, "Not allowed to set variable '%s'", var);
        }
    }  // end of reading parameter string
    while (cp);

    if (set_magic == 1) // a sent magic parameter is prioritized higher than a magic value from arch, amask or parameter string
        tmp->magic = magic; // allow also to override with magic 0
    // this also works for monsters, but makes atm no difference for the spawned monsters

    if (tmp->magic != 0 && tmp->type != MONSTER) // and only call set_abs_magic for magic not 0 for non monsters
        set_abs_magic(tmp, tmp->magic); // I added no check for sa wants to set magic on system/donation objects

    i = 0; // init i with don't trigger clone loop
    if (set_nrof == 1) // a sent nrof parameter is prioritized higher than a nrof value from arch, amask or parameter string
    {
        if (at->clone.nrof && QUERY_FLAG(tmp, FLAG_CAN_STACK)) // arch definition allow direct set of nrof and is stackable
        {
            if (nrof > 100000)
            {
                ndi(NDI_UNIQUE, 0, op, "capping nrof for stackables to 100000");
                nrof = 100000;
            }

            tmp->nrof = nrof;
            // don't trigger clone loop
        }
        else
        {
            if (nrof > 100)
            {
                ndi(NDI_UNIQUE, 0, op, "capping nrof for non stackables to 100");
                nrof = 100;
            }
            i = nrof - 1; // don't trigger clone loop for nrof 1 and do the loop -1 iteration.
            // we do last iteration outside. no need to clone last object.
        }
    }

    while (i > 0)
    {
       i--;
       // create a clone
       tmp2 = get_object();
       copy_object_data(tmp, tmp2);

       if (tmp2->type == MONSTER)
       {
            if (at->clone.randomitems)
            {
                create_treasure_list(at->clone.randomitems, tmp2, GT_APPLY, tmp2->level, ART_CHANCE_UNSET, 0);
            }

            if (at->clone.abilities)
            {
                create_treasure_list(at->clone.abilities, tmp2, GT_APPLY, tmp2->level, ART_CHANCE_UNSET, 0);
            }

            tmp2->x = op->x;
            tmp2->y = op->y;
            tmp2->map = op->map;
            make_mob_homeless(tmp2);
            insert_ob_in_map(tmp2, op->map, op, INS_NO_MERGE | INS_NO_WALK_ON);
        }
        else
        {
            if (at->clone.randomitems)
            {
                create_treasure_list(at->clone.randomitems, tmp2, GT_APPLY, get_enviroment_level(tmp2), ART_CHANCE_UNSET, 0);
            }

            if (at->clone.abilities)
            {
                create_treasure_list(at->clone.abilities, tmp2, GT_APPLY, get_enviroment_level(tmp2), ART_CHANCE_UNSET, 0);
            }

            insert_ob_in_ob(tmp2, op);
        }
    } // while

    if (tmp->type == MONSTER)
    {
        if (at->clone.randomitems)
        {
            create_treasure_list(at->clone.randomitems, tmp, GT_APPLY, tmp->level, ART_CHANCE_UNSET, 0);
        }

        if (at->clone.abilities)
        {
            create_treasure_list(at->clone.abilities, tmp, GT_APPLY, tmp->level, ART_CHANCE_UNSET, 0);
        }

        tmp->x = op->x;
        tmp->y = op->y;
        tmp->map = op->map;
        make_mob_homeless(tmp);
        insert_ob_in_map(tmp, op->map, op, INS_NO_MERGE | INS_NO_WALK_ON);
    }
    else
    {
        if (at->clone.randomitems)
        {
            create_treasure_list(at->clone.randomitems, tmp, GT_APPLY, get_enviroment_level(tmp), ART_CHANCE_UNSET, 0);
        }

        if (at->clone.abilities)
        {
            create_treasure_list(at->clone.abilities, tmp, GT_APPLY, get_enviroment_level(tmp), ART_CHANCE_UNSET, 0);
        }

        insert_ob_in_ob(tmp, op);
    }

// old code "produced" multitiles, only to say later "multitiles are not allowed"
// I keep this logic in comments, perhaps we want allow spawn multitile mobs
// for sure this don't work anymore this way, but could be helpful information
/*  archetype_t *atmp;
    object_t *prev = NULL, *head = NULL;

    // Create head and, if they exist, tail (more) objects
    for (atmp = at; atmp != NULL; atmp = atmp->more)
    {
        tmp = arch_to_object(atmp);
        if (head == NULL)
            head = tmp;  // For simple objects, we'll only get head

        tmp->x = op->x + tmp->arch->clone.x;
        tmp->y = op->y + tmp->arch->clone.y;
        tmp->map = op->map;

        if (at->clone.nrof)
            tmp->nrof = nrof;

        if (head != tmp)
            tmp->head = head, prev->more = tmp;

        prev = tmp;
    }*/

    return COMMANDS_RTN_VAL_OK;
}

static int CheckAttributeValue(char *var, char *val, CreateMode_t mode)
{
    int i;

    if (!strcmp(var, "name"))
        return 1; // Everyone can do this

    if (!strcmp(var, "title"))
        return 1; // Everyone can do this

    if (!strcmp(var, "level"))
    {
        if (sscanf(val, "%d", &i) == 1)
        {
            i = MAX(1, MIN(i, 127));  // Apply some sensible limits to i
            sprintf(val, "%d", i);    // and put i back into val, incase i was just changed

            if (mode == CREATE) return 1;
            if (mode == SPAWN) return 1;
        }
    }

    if (!strcmp(var, "item_condition"))
    {
        if (sscanf(val, "%d", &i) == 1)
        {
            i = MAX(1, MIN(i, 200));
            sprintf(val, "%d", i);

            if (mode == CREATE) return 1;
            if (mode == SPAWN) return 1;
        }
    }

    if (!strncmp(var, "attack_", 7))
    {
        // We won't bother checking for valid attack/resist types,
        // as this is done by set_variable() later anyway
        if (sscanf(val, "%d", &i) == 1)
        {
            i = MAX(0, MIN(i, 200));
            sprintf(val, "%d", i);

            if (mode == CREATE) return 1;
            if (mode == SPAWN) return 1;
        }
    }

    if (!strncmp(var, "resist_", 7))
    {
        // We won't bother checking for valid attack/resist types,
        // as this is done by set_variable() later anyway
        if (sscanf(val, "%d", &i) == 1)
        {
            i = MAX(-100, MIN(i, 100));
            sprintf(val, "%d", i);

            if (mode == CREATE) return 1;
            if (mode == SPAWN) return 1;
        }
    }

    // Anything else can be set by Create command
    // Note:  We don't do this check first, as we wanted to do the checks on valid level, etc.
    if (mode == CREATE) return 1;

    return 0;
}

/* List all the available object names; helps player when using /create
 * Restrict the print out to objects of a certain type */
int command_listarch(object_t *op, char *params)
{
    int             atype;
    archetype_t      *at;
    artifactlist_t   *al;
    artifact_t       *art = NULL;
    char            buf[MEDIUM_BUF] = "";

    /* This command runs too slowly / sends too much data to client in one go,
     * so is temporarily removed for main servers - I will try to re-write later
     * ~ Torchwood Feb 2012 */
#ifndef DAI_DEVELOPMENT_CONTENT
    return COMMANDS_RTN_VAL_OK_SILENT;
#else

    if (!op || op->type != PLAYER)
        return COMMANDS_RTN_VAL_ERROR;

    if (!params || (sscanf(params, "%d", &atype) != 1))
        return COMMANDS_RTN_VAL_SYNTAX;

    // For info: This code was 'inspired' by the dump_arch code

    for (at = first_archetype; at != NULL; at = (at->more == NULL) ? at->next : at->more)
    {
        if (at->clone.type == atype)
        {
            // Print the results in batches
            if (strlen(buf) + strlen(STRING_OBJ_ARCH_NAME(&at->clone)) > 42)
            {
                ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "%s", buf);
                buf[0] = '\0';
            }
            sprintf(strchr(buf, '\0'), " %s ~/~", STRING_OBJ_ARCH_NAME(&at->clone));
        }
    }

    // Print out the last batch ...
    ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "%s", buf);
    buf[0] = '\0';

    for (al = first_artifactlist; al != NULL; al = al->next)
    {
        art = al->items;
        do
        {
            if(art->flags&ARTIFACT_FLAG_HAS_DEF_ARCH )
            {
                if (art->def_at.clone.type == atype)
                {
                    // Print the results in batches
                    if (strlen(buf) + strlen(STRING_OBJ_ARCH_NAME(&art->def_at.clone)) > 42)
                    {
                        ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "%s", buf);
                        buf[0] = '\0';
                    }
                    sprintf(strchr(buf, '\0'), " %s ~/~", STRING_OBJ_ARCH_NAME(&art->def_at.clone));
                }
            }
            art = art->next;
        }
        while (art != NULL);
    }

    ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "%s", buf);

    return COMMANDS_RTN_VAL_OK;
#endif
}

#ifndef USE_CHANNELS
int command_mutelevel(object_t *op, char *params)
{
    int lvl = 0;

    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    if (!params || (sscanf(params, "%d", &lvl) != 1))
        return COMMANDS_RTN_VAL_SYNTAX;

    if ((CONTR(op)->gmaster_mode & GMASTER_MODE_VOL) &&
        !(CONTR(op)->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)) &&
        lvl > 10)
    {
        ndi(NDI_UNIQUE, 0, op, "WARNING: Maximum mutelevel for VOLs is 10.");
        lvl = 10;
    }

    settings.mutelevel = lvl;
    return COMMANDS_RTN_VAL_OK;
}
#else
// mutelevel does nothing if channels are in use
int command_mutelevel(object_t *op, char *params)
{
    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    ndi(NDI_UNIQUE, 0, op, "Mutelevel command is non-functional when channels are in use.");

    return COMMANDS_RTN_VAL_OK_SILENT;
}
#endif

int command_connections(object_t *op, char *params)
{
    int nr = 2;

    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    if (!params || (sscanf(params, "%d", &nr) != 1))
        return COMMANDS_RTN_VAL_SYNTAX;

    if(nr < 2)
    {
        ndi(NDI_UNIQUE, 0, op, "WARNING: Miminum connections from single IP must be at least 2.");
        nr = 2;
    }

    settings.max_cons_from_one_ip = nr;
    return COMMANDS_RTN_VAL_OK;
}

int command_summon(object_t *op, char *params)
{
    player_t   *pl;
    msp_t *msp;

    if (!op ||
        op->type != PLAYER ||
        !CONTR(op))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (!params)
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }
    else if (!(pl = find_player(params)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player.");
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (pl->ob == op)
    {
        ndi(NDI_UNIQUE, 0, op, "You can't summon yourself next to yourself.");
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (!(pl->state & ST_PLAYING))
    {
        ndi(NDI_UNIQUE, 0, op, "That player can't be summoned right now.");
        return COMMANDS_RTN_VAL_ERROR;
    }

    msp = MSP_KNOWN(op);

    if (enter_map(pl->ob, msp, op, OVERLAY_WITHIN_LOS | OVERLAY_FIRST_AVAILABLE, 0) == MOVE_RETURN_SUCCESS)
    {
        ndi(NDI_UNIQUE, 0, pl->ob, "You are summoned.");
        ndi(NDI_UNIQUE, 0, op, "OK.");
    }

    return COMMANDS_RTN_VAL_OK;
}

int command_teleport(object_t *op, char *params)
{
    player_t   *pl,
             *other;
    msp_t *msp;

    if (!op ||
        op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (!params)
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }
    else if (!(other = find_player(params)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player!");
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (other->ob == op)
    {
        ndi(NDI_UNIQUE, 0, op, "You can't teleport yourself next to yourself!");
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (!(other->state & ST_PLAYING))
    {
        ndi(NDI_UNIQUE, 0, op, "You can't teleport to that player right now!");
        return COMMANDS_RTN_VAL_ERROR;
    }
    else if ((other->ob->map->status & MAP_STATUS_UNIQUE) &&
             other->ob->map->reference != op->name &&
             !(pl->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)))
    {
        ndi(NDI_UNIQUE, 0, op, "You don't have permission to enter someone else's apartment!");
        return COMMANDS_RTN_VAL_ERROR;
    }

    msp = MSP_KNOWN(other->ob);
    (void)enter_map(op, msp, NULL, OVERLAY_FIRST_AVAILABLE, 0);
    ndi(NDI_UNIQUE, 0, op, "OK.");
    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* FIXME: Badly written and broken. */
int command_inventory(object_t *op, char *params)
{
    object_t *inv = NULL;
    int     i;
    object_t *tmp;
    char   *in;
    int     items = 0, length;

    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    // TODO - find_object() is not yet implemented, so will always return NULL
    // Manual file only shows /inventory, no mention of parameters, until this is done
    /* TODO: Should scan params for a player name and do find_player() -- the
     * whole point of this function. */
    if (params &&
        (!sscanf(params, "%d", &i) ||
         !(inv = find_object(i))))
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    tmp = inv ? inv->inv : op->inv;

    while (tmp)
    {
        if ((!QUERY_FLAG(tmp, FLAG_SYS_OBJECT) &&
             (inv == NULL ||
              inv->type == CONTAINER ||
              QUERY_FLAG(tmp, FLAG_APPLIED))))
        {
            items++;
        }

        tmp = tmp->below;
    }
    if (inv == NULL)
    {
        /* player's inventory */
        if (items == 0)
        {
            ndi(NDI_UNIQUE, 0, op, "You carry nothing.");
            return COMMANDS_RTN_VAL_OK_SILENT;
        }
        else
        {
            length = 28;
            in = "";
            ndi(NDI_UNIQUE, 0, op, "Inventory:");
        }
    }
    else
    {
        if (items == 0)
            return COMMANDS_RTN_VAL_OK_SILENT;
        else
        {
            length = 28;
            in = "  ";
        }
    }

    if (op)
    {
        object_t *next;

        if (!inv)
        {
            inv = op;
        }

        FOREACH_OBJECT_IN_OBJECT(tmp, inv, next)
        {
            if ((QUERY_FLAG(tmp, FLAG_SYS_OBJECT) ||
                 (inv &&
                  inv->type != CONTAINER &&
                  !QUERY_FLAG(tmp, FLAG_APPLIED))))
            {
                continue;
            }

            ndi(NDI_UNIQUE, 0, op, "%s- %s[%d] %6.1f",
                in, query_name(tmp, op, ARTICLE_NONE, 1), TAG(tmp),
                0.001f * WEIGHT_OVERALL(tmp));
        }

        if (!inv)
        {
            ndi(NDI_UNIQUE, 0, op, "Total weight: %6.1f",
                0.001f * WEIGHT_OVERALL(tmp));
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}


int command_dump(object_t *op, char *params)
{
    int     i;
    object_t *tmp;

    if (!op)
        return COMMANDS_RTN_VAL_ERROR;

    // TODO - find_object() is not yet implemented, so will always return NULL
    // Manual file only shows /dump me, until this is done
    if (params && !strcmp(params, "me"))
        tmp = op;
    else if (!params ||
             !sscanf(params, "%d", &i) ||
             !(tmp = find_object(i)))
        return COMMANDS_RTN_VAL_SYNTAX;

    dump_object(tmp);
    ndi(NDI_UNIQUE, 0, op, "%s", errmsg);

    return COMMANDS_RTN_VAL_OK_SILENT;
}

static int AddExp(object_t *op, char *params, const char *command)
{
    int     n;
    char    name[MEDIUM_BUF];
    int     snr,
            exp;
    player_t *pl;

    if (!params ||
        (n = sscanf(params, "%s %d %d", name, &snr, &exp)) == 0)
    {
        ndi(NDI_UNIQUE, 0, op, "Usage: %s <name> <skill> <%s>",
            command, (*command == 'a') ? "exp" : "level");

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    if (!(pl = find_player(name)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player.");

        return COMMANDS_RTN_VAL_ERROR;
    }

    if (n >= 2 &&
        (snr < 0 ||
         snr >= NROFSKILLS))
    {
        ndi(NDI_UNIQUE, 0, op, "No such skill.");

        return COMMANDS_RTN_VAL_ERROR;
    }

    if (n <= 2)
    {
        int  i;

        for (i = 0; i < NROFSKILLS; i++)
        {
            if (pl->skill_ptr[i])
            {
                ndi(NDI_UNIQUE | NDI_GREEN, 0, op, "%d\t%s (%d/%d)",
                    i, skills[i]->clone.name, pl->skill_ptr[i]->stats.exp,
                    pl->skill_ptr[i]->level);
            }
            else
            {
                ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "%d\t%s",
                    i, skills[i]->clone.name);
            }
        }

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    if (*command == 's')
    {
        int level = MAX(0, MIN(exp, MAXLEVEL));
        object_t *skill = pl->skill_ptr[snr];

        if (!skill) /* we don't have the skill - learn it*/
        {
            learn_skill(pl->ob, snr);
            skill = pl->skill_ptr[snr];
        }
        else if (!level)/* if level is 0 we unlearn the skill! */
        {


            return COMMANDS_RTN_VAL_OK;
        }

        exp = exp_threshold[level] - skill->stats.exp;
    }

    (void)exp_adjust(pl, snr, exp, 1);

    return COMMANDS_RTN_VAL_OK;
}

/* Similar to addexp, but we set here the skill level explicit
 * If the player doesn't have the skill, we add it.
 * if level is 0 we remove the skill (careful!!)
*/
int command_setskill(object_t *op, char *params)
{
    return AddExp(op, params, "setskill");
}

int command_addexp(object_t *op, char *params)
{
    return AddExp(op, params, "addexp");
}

/* '/serverspeed' reports the current server speed.
 * '/serverspeed <number>' sets server speed to <number>. */
int command_serverspeed(object_t *op, char *params)
{
    sint32 i;

    if (!params)
    {
        ndi(NDI_UNIQUE, 0, op, "Current server speed is %u ums per round (%u rounds per second)", pticks_ums, pticks_second);
        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    if (!sscanf(params, "%d", &i))
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    set_pticks_time(i);
    GETTIMEOFDAY(&last_time);
    ndi(NDI_UNIQUE, 0, op, "Set server speed to %u ums per round (%u rounds per second)", pticks_ums, pticks_second);
    return COMMANDS_RTN_VAL_OK;
}

/**************************************************************************/
/* Mods made by Tyler Van Gorder, May 10-13, 1992.                        */
/* CSUChico : tvangod@cscihp.ecst.csuchico.edu                            */
/**************************************************************************/

int command_stats(object_t *op, char *params)
{
    player_t *pl;

    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    if (!(pl = find_player(params)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player.");

        return COMMANDS_RTN_VAL_ERROR;
    }

    ndi(NDI_UNIQUE, 0, op,
                  "Str : %-2d      H.P. : %-4d  MAX : %d\n"
                  "Dex : %-2d      S.P. : %-4d  MAX : %d\n"
                  "Con : %-2d        AC : %-4d  WC  : %d\n"
                  "Int : %-2d       EXP : %d\n"
                  "Wis : %-2d      Food : %d\n"
                  "Pow : %-2d    Damage : %d\n"
                  "Cha : %-2d     Grace : %d",
                  pl->ob->stats.Str, pl->ob->stats.hp, pl->ob->stats.maxhp,
                  pl->ob->stats.Dex, pl->ob->stats.sp, pl->ob->stats.maxsp,
                  pl->ob->stats.Con, pl->ob->stats.ac, pl->ob->stats.wc,
                  pl->ob->stats.Int, pl->ob->stats.exp,
                  pl->ob->stats.Wis, pl->ob->stats.food,
                  pl->ob->stats.Pow, pl->ob->stats.dam,
                  pl->ob->stats.Cha, pl->ob->stats.grace);

    return COMMANDS_RTN_VAL_OK_SILENT;
}

int command_setstat(object_t *op, char *params)
{
    char    player_name[20],
            stat_name[20];
    int     v;
    player_t *pl;
    shstr_t  *hash_name = NULL;

    if (!params ||
        sscanf(params, "%s %s %d", player_name, stat_name, &v) != 3)
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    if (!(pl = find_player(player_name)))
    {
        ndi(NDI_UNIQUE, 0, op, "No such player!");

        return COMMANDS_RTN_VAL_ERROR;
    }

    hash_name = shstr_add_string(stat_name);

    if (v < MIN_STAT ||
        v > MAX_STAT)
    {
        ndi(NDI_UNIQUE, 0, op, "Illegal range of stat!");

        return COMMANDS_RTN_VAL_ERROR;
    }

    if (hash_name == shstr_cons.stat_strength)
    {
        pl->orig_stats.Str = v;
    }
    else if (hash_name == shstr_cons.stat_dexterity)
    {
        pl->orig_stats.Dex = v;
    }
    else if (hash_name == shstr_cons.stat_constitution)
    {
        pl->orig_stats.Con = v;
    }
    else if (hash_name == shstr_cons.stat_intelligence)
    {
        pl->orig_stats.Int = v;
    }
    else if (hash_name == shstr_cons.stat_wisdom)
    {
        pl->orig_stats.Wis = v;
    }
    else if (hash_name == shstr_cons.stat_power)
    {
        pl->orig_stats.Pow = v;
    }
    else if (hash_name == shstr_cons.stat_charisma)
    {
        pl->orig_stats.Cha = v;
    }
    else
    {
        ndi(NDI_UNIQUE , 0, op,  "Unrecognised stat!");
        SHSTR_FREE(hash_name);

        return COMMANDS_RTN_VAL_ERROR;
    }

    SHSTR_FREE(hash_name);
    ndi(NDI_UNIQUE, 0, op, "%s has been altered.", pl->ob->name);
    FIX_PLAYER(pl->ob, "command setstat");

    return COMMANDS_RTN_VAL_OK;
}

/* Resets (reloads from source) a map. A countdown (seconds) and the absolute
 * path of the map to be reset may be specified. DDefaults are 0 and the map op
 * is on. */
int command_resetmap(object_t *op, char *params)
{
    map_t *m;
    sint32     secs = 0;
    char       path[MAXPATHLEN] = "";
    shstr_t     *path_sh = NULL;

    if (params)
    {
        if (sscanf(params, "%d %s", &secs, path) != 2)
        {
            if (sscanf(params, "%d", &secs) != 1)
            {
                sscanf(params, "%s", path);
            }
        }
    }

    if (path[0])
    {
        SHSTR_FREE_AND_ADD_STRING(path_sh, path);
    }
    else
    {
        SHSTR_FREE_AND_ADD_REF(path_sh, op->map->path);
    }

    m = map_is_in_memory(path_sh);
    SHSTR_FREE(path_sh);

    if (!m)
    {
        ndi(NDI_UNIQUE, 0, op, "No such map.");

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    m->status |= MAP_STATUS_MANUAL_RESET | MAP_STATUS_RELOAD;

    if (secs < 1) // if 0 or < 0 force an instant reload(reset)
    {
        map_manuell_reset(m);
    }
    else // sec > 0 adjust the reset time
    {
        map_set_reset_time_extern(m, (uint32)secs);
    }

    return COMMANDS_RTN_VAL_OK;
}

/* warning: these function is for heavy debugging.
 * Its somewhat useless under windows.
 */
int command_check_fd(object_t *op, char *params)
{
    struct stat buf;
    int         handle_max,
                fh;

    handle_max = (socket_info.max_filedescriptor < 100) ? 100 :
                 socket_info.max_filedescriptor;

    /* remember, max_filedescriptor don't works under windows */
    ndi(NDI_UNIQUE, 0, op, "check file handles from 0 to %d.",
                         handle_max);
    LOG(llevSystem, "check file handles from 0 to %d.",
        handle_max);

    for (fh = 0; fh <= handle_max; fh++)
    {
        /* Check if statistics are valid: */
        if (!fstat(fh, &buf))
        {
            /* no ttyname() under windows... well,
                     * debugging fh's is always more clever on linux.
                     */
#ifdef WIN32
            LOG(llevSystem, "FH %d ::(%d) size     : %ld\n",
                fh, isatty(fh), buf.st_size);
#else
            player_t *pp;
            char   *name1 = NULL;

            /* collect some senseless handle numbers... */
            for (pp = first_player; pp; pp = pp->next)
            {
                if (pp->socket.fd == fh)
                    break;
            }

            name1 = ttyname(isatty(fh));

            LOG(llevSystem, "FH %d ::(%s) (%s) size: %ld\n",
                fh, (name1) ? name1 : "><",
                (pp) ? ((pp->ob) ? STRING_OBJ_NAME(pp->ob) : ">player<") : "",
                buf.st_size);
#endif
        }
    }

    return COMMANDS_RTN_VAL_OK;
}

/* a muted player can't shout/say/tell/reply for the
 * amount of time.
 * we have 2 kinds of mute: shout/say & tell/gsay/reply.
 * a player can be muted through this command and/or
 * automatic by the spam agent.
 * note - this is a 'global' mute; channels also have their own 'local' mutes
 */
int command_mute(object_t *op, char *params)
{
    char        name[MEDIUM_BUF] = "";
    int         seconds = 0;
    player_t     *pl;

    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    sscanf(params, "%s %d", name, &seconds);

    if (!(pl = find_player(name)))
    {
        ndi(NDI_UNIQUE, 0, op, "mute command: can't find player %s",
                             name);

        return COMMANDS_RTN_VAL_ERROR;
    }

    if(seconds < 0)
    {
        ndi(NDI_UNIQUE, 0, op, "mute command: illegal seconds parameter (%d)",
                             seconds);

        return COMMANDS_RTN_VAL_ERROR;
    }

    if(!seconds) /* unmute player */
    {
        ndi(NDI_UNIQUE, 0, op, "mute command: unmuting player %s!",
                             name);
        pl->mute_counter = 0;
    }
    else
        pl->mute_counter = pticks + seconds * (1000000 / MAX_TIME);

    return COMMANDS_RTN_VAL_OK;
}

/* a silenced player can't shout or tell or say
 * but the he don't know it. A own shout will be shown
 * to him as normal but not to others.
 */
int command_silence(object_t *op, char *params)
{
    return COMMANDS_RTN_VAL_OK;
}

// "get word length" (only checks for space or end of string)
// returns word len
int word_len(char *pos)
{
    int count = 0;
    while (*pos != '\0' && *pos != ' ')
    {
        count++;
        pos++;
    }
    return count;
}

/* /ban usage:
 *    /ban list (/ban without any parameters is same then /ban list)
 *    /ban <+/-> <pl / ac / ch / ip> <str> <time>
 *    /ban without +/- is default + mode, but using a 0 time value is leading to - mode
 *    between str and time we need at least one space
 *    time format is a value directly followed by a char 'd' 'h' 'm' 's' (no char means seconds)
 *    Note:  /ban pl will ban account, character and IP. Player must be online.
 *    Note:  <seconds> = -1 means permanent ban (GMs and SAs only) */
// I used atoi and atoi returned value can not differ between 0 and invalid input
// so I added a small extra 0 check behind, if atoi returns 0
int command_ban(object_t *op, char *params)
{
    if (!op)
       return COMMANDS_RTN_VAL_ERROR;

    char *pos = params;
    int seconds = 60; // default
    int ban_mode; // mode 1 is '+" mode 0 is '-'
    ENUM_BAN_TYPE ban_type; // player, account, char, ip

    if (params)
        while (*pos == ' ') pos++; // ignore spaces.

    if (!params || leftstring_is_same(pos, "list", 4))
    {
        ndi(NDI_UNIQUE, 0, op, "Ban List");
        ndi(NDI_UNIQUE, 0, op, "--- --- ---");

        BanList(op, BANTYPE_ACCOUNT); // Print list of banned names
        BanList(op, BANTYPE_CHAR); // Print list of banned names
        BanList(op, BANTYPE_IP);  // Print list of banned IPs

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    // old command syntax +/-
    if (*pos == '+')
    {
        ban_mode = 1;
        pos++; // update pos
    }
    else if (*pos == '-')
    {
         ban_mode = 0;
         pos++; // update pos
    }
    else // new command syntax, we use ban_mode 1 when we have no + and no -
    {
        ban_mode = 1;
    }

    while (*pos == ' ') pos++; // ignore spaces.

    if (leftstring_is_same(pos, "pl", 2))
        ban_type = BANTYPE_PLAYER;
    else if (leftstring_is_same(pos, "ac", 2))
        ban_type = BANTYPE_ACCOUNT;
    else if (leftstring_is_same(pos, "ch", 2))
        ban_type = BANTYPE_CHAR;
    else if (leftstring_is_same(pos, "ip", 2))
        ban_type = BANTYPE_IP;
    else
        return COMMANDS_RTN_VAL_SYNTAX;

    pos += 2; // update pos

    while (*pos == ' ') pos++; // ignore spaces.

    int ban_str_len = word_len(pos);
    if (!ban_str_len)
        return COMMANDS_RTN_VAL_SYNTAX;

    char *ban_str = pos; // this not a 0 terminated string, we need the ban_str_count to know where string ends

    pos += ban_str_len; // update pointer

    if (ban_mode)
    {
        // Get time if specified

        while (*pos == ' ') pos++; // ignore spaces.

        int time_str_len = word_len(pos);
        if (time_str_len)
        {
           char *end = pos + time_str_len - 1;

           if (*end == 'd')

           {
              *end = '\0';
              seconds = atoi(pos);
              *end = 'd';
              if (seconds > 0)
                  seconds *= 86400; // 24 * 60 * 60
              else if (!seconds && *pos == '0') ban_mode = 0; // allow 0 to unban
           }
           else if (*end == 'h')
           {
              *end = '\0';
              seconds = atoi(pos);
              *end = 'h';
              if (seconds > 0)
                  seconds *= 3600; // 60 * 60
              else if (!seconds && *pos == '0') ban_mode = 0; // allow 0 to unban
           }
           else if (*end == 'm')
           {
              *end = '\0';
              seconds = atoi(pos);
              *end = 'm';
              if (seconds > 0)
                  seconds *= 60;
              else if (!seconds && *pos == '0') ban_mode = 0; // allow 0 to unban
           }
           else if (*end == 's')
           {
              *end = '\0';
              seconds = atoi(pos);
              *end = 's';
              if (!seconds && *pos == '0') ban_mode = 0; // allow 0 to unban
           }
           else if (*(end + 1) == '\0' || *(end + 1) == ' ')
           {
              seconds = atoi(pos);
              if (!seconds && *pos == '0') ban_mode = 0; // allow 0 to unban
           }
           else
               return COMMANDS_RTN_VAL_SYNTAX;
        }

        if (ban_mode)
        {
            if (seconds < 1 && seconds != -1)
                return COMMANDS_RTN_VAL_SYNTAX;

            // temporary null terminate ban_str to call BanAdd
            // looks ugly, but it's for sure faster and lesser memory usage, than work with multiply buffers and memcopy in the logics before.
            pos = ban_str + ban_str_len;
            char tmp = *pos; // remember this char
            *pos = '\0';
            int b = BanAdd(op, ban_type, ban_str, seconds);
            *pos = tmp;
            return b;
        }
    }
    if (!ban_mode)
    {
        pos = ban_str + ban_str_len;
        char tmp = *pos; // remember this char
        *pos = '\0';
        int b = BanRemove(op, ban_type, ban_str);
        *pos = tmp;
        return b;
    }

    return COMMANDS_RTN_VAL_ERROR;
}

/* Helper functions for the main ban command */
static int BanList(object_t *op, ENUM_BAN_TYPE ban_type)
{
    objectlink_t *ol;

    ndi(NDI_UNIQUE, 0, op, "%s",ban_type == BANTYPE_ACCOUNT ? "~Accounts~" :
                                          ban_type == BANTYPE_CHAR ? "~Characters~" : "~IPs~");

    for(ol = (ban_type == BANTYPE_ACCOUNT ? ban_list_account :
              ban_type == BANTYPE_CHAR ? ban_list_player : ban_list_ip); ol; ol = ol->next)
    {
        if (ol->objlink.ban->ticks_init != -1 &&
            pticks >= ol->objlink.ban->ticks)
        {
            remove_ban_entry(ol); /* is not valid anymore, gc it on the fly */
        }
        else
        {
            if (ol->objlink.ban->ticks_init == -1)
            {
                ndi(NDI_UNIQUE, 0, op, "%s -> Permanently banned",
                              (ban_type == BANTYPE_ACCOUNT ? ol->objlink.ban->account :
                               ban_type == BANTYPE_CHAR ? ol->objlink.ban->name : ol->objlink.ban->ip));
            }
            else
            {
                /* FIXME: Bans should rely on real time, not server rounds (pticks). */
                ndi(NDI_UNIQUE, 0, op, "%s -> %u left (of %d) sec",
                              (ban_type == BANTYPE_ACCOUNT ? ol->objlink.ban->account :
                               ban_type == BANTYPE_CHAR ? ol->objlink.ban->name : ol->objlink.ban->ip),
                              (ol->objlink.ban->ticks - pticks) / 8,
                              (ol->objlink.ban->ticks_init) / 8);
            }
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* Add a player to the ban list, using account, name or IP, or PL (which does all 3) */
static int BanAdd(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int s)
{
    int tmp;

    /* Check for permanent ban restrictions */
    if (!(CONTR(op)->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)) &&
         (s == -1))
    {
        ndi(NDI_UNIQUE, 0, op, "Only GMs and SAs can permanently ban or unban!");
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (ban_type == BANTYPE_PLAYER)
    {
        player_t     *pl = find_player(str);   // str must be the character name
        char        ac_name[MEDIUM_BUF] = "";

        /* For "pl" command, player must be online ... */
        if (!pl)
        {
            ndi(NDI_UNIQUE, 0, op,
                          "Can't find the player %s!\nCheck spelling, or ban the account, character or IP directly.",
                          STRING_SAFE(str));

            return COMMANDS_RTN_VAL_ERROR;
        }

        sprintf(ac_name, "%s", pl->account_name);  // need a simple, non-shared string

       /* add account to the ban list */
        tmp = BanAddToBanList(op, BANTYPE_ACCOUNT, ac_name, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

       /* add char name to the ban list */
        tmp = BanAddToBanList(op, BANTYPE_CHAR, str, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

        /* add ip to the ban list */
        tmp = BanAddToBanList(op, BANTYPE_IP, pl->socket.ip_host, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

        pl->socket.status = Ns_Dead;
        pl->state |= ST_KICKED;
    }
    else if (ban_type == BANTYPE_ACCOUNT)
    {
        Account *ac;
        player_t  *pl;
        int      i;

       /* add account to the ban list */
        tmp = BanAddToBanList(op, BANTYPE_ACCOUNT, str, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

        // See if this account is online, and if so kick all its characters
        if ((ac = find_account(str)))
        {
            for(i=0; i < ACCOUNT_MAX_PLAYER; i++)
            {
                if(ac->level[i])
                {
                    if ((pl = find_player(ac->charname[i])))
                    {
                        pl->socket.status = Ns_Dead;
                        pl->state |= ST_KICKED;
                        /* We can't kick the player; if there is more than 1 player
                         * on this IP, and we kick them both, we crash the server! */
                         /* TODO: Not sure if the above is true or outdated! */
                    }
                }
            }
        }
    }
    else if (ban_type == BANTYPE_CHAR)
    {
        player_t *pl;

        /* add name to the ban list */
        tmp = BanAddToBanList(op, BANTYPE_CHAR, str, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

        if ((pl = find_player(str)))
        {
            pl->socket.status = Ns_Dead;
            pl->state |= ST_KICKED;
        }
    }
    else /* ban_type == BANTYPE_IP */
    {
        unsigned char  ip_terms[16];
        int            mask_pos[2];
        int            allowed = 1;
        objectlink_t    *ip_list,
                      *ol;
        player_t        *pl = NULL;

        if (!parse_ip(str, ip_terms, mask_pos))
            return COMMANDS_RTN_VAL_SYNTAX;

        /* VOL can only ban specific address,
         * GM can ban x.x.x.*,
         * SA can ban x.x.*.x
         */

        /* Do we have a mask set? */
        if (mask_pos[0] != -1)
        {
            if (CONTR(op)->gmaster_mode & GMASTER_MODE_SA)
            {
                /* This only works for IPv4 !! */
                if (mask_pos[0] < 14) allowed = 0;
            }
            else if (CONTR(op)->gmaster_mode & GMASTER_MODE_GM)
            {
                if (mask_pos[0] < 15) allowed = 0;
            }
            else
            {
                allowed = 0;
            }

            if (!allowed)
            {
                ndi(NDI_UNIQUE, 0, op, "You have insufficient privileges to ban that IP range.");
                return COMMANDS_RTN_VAL_ERROR;
            }
        }

        tmp = BanAddToBanList(op, BANTYPE_IP, str, s);
        if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
            return tmp;

        /* Kick all players who have this IP */
        ip_list = find_players_on_ip(str);

        for (ol = ip_list ; ol; ol = ol->next)
        {
            pl = CONTR(ol->objlink.ob);

            if (pl)
            {
                pl->socket.status = Ns_Dead;
                pl->state |= ST_KICKED;
                /* We can't kick the player; if there is more than 1 player
                 * on this IP, and we kick them both, we crash the server! */
                 /* TODO: Not sure if the above is true or outdated! */
            }
        }

        /* Now clear out our temporary list */
        free_iplist(ip_list);
    }

    save_ban_file();

    return COMMANDS_RTN_VAL_OK;
}

static int BanAddToBanList(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int s)
{
    char buf[SMALL_BUF];
    char ban_buf[SMALL_BUF];
    int  tmp;

    // First, remove the existing entry, if it exists (might not!)
    tmp = BanRemoveFromBanList(op, ban_type, str, 1);
    if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
        return tmp;

    if (s != -1)
        if (s < (2*60))
            sprintf(ban_buf, "for %d seconds.", s);
        else if (s < (2*60*60))
            sprintf(ban_buf, "for %d minutes.", s/60);
        else if (s < (2*60*60*24))
            sprintf(ban_buf, "for %d hours.", s/(60*60));
        else
            sprintf(ban_buf, "for %d days.", s/(60*60*24));
    else
        sprintf(ban_buf, "permanently.");

    if (ban_type == BANTYPE_ACCOUNT)
        sprintf(buf, "Account %s is now banned %s", str, ban_buf);
    else if (ban_type == BANTYPE_CHAR)
        sprintf(buf, "Character %s is now banned %s", str, ban_buf);
    else
        sprintf(buf, "IP %s is now banned %s", str, ban_buf);

    ndi(NDI_UNIQUE, 0, op, "%s", buf);

    if (s != -1)
        s *= 8;     /* convert seconds to ticks */

    if (ban_type == BANTYPE_ACCOUNT)
        add_ban_entry(str, NULL, NULL, s, s);
    else if (ban_type == BANTYPE_CHAR)
        add_ban_entry(NULL, str, NULL, s, s);
    else
        add_ban_entry(NULL, NULL, str, s, s);

    return COMMANDS_RTN_VAL_OK;
}

/* Remove account, name or IP from ban lists */
static int BanRemove(object_t *op, ENUM_BAN_TYPE ban_type, char *str)
{
    int tmp;

    tmp = BanRemoveFromBanList(op, ban_type, str, 0);

    if (tmp == COMMANDS_RTN_VAL_OK)
    {
        save_ban_file();
        return tmp;
    }
    else if ((tmp == COMMANDS_RTN_VAL_SYNTAX) || (tmp == COMMANDS_RTN_VAL_ERROR))
        return tmp;
    else
    {
        ndi(NDI_UNIQUE, 0, op, "No %s found to match %s on ban lists!",
                      ban_type == BANTYPE_ACCOUNT ? "account" :
                      ban_type == BANTYPE_CHAR ? "character" : "IP", str);
        return COMMANDS_RTN_VAL_ERROR;
    }
}

static int BanRemoveFromBanList(object_t *op, ENUM_BAN_TYPE ban_type, char *str, int mute)
{
    objectlink_t *ol;
    const char *str_hash = NULL;

    if (ban_type == BANTYPE_PLAYER)
        return COMMANDS_RTN_VAL_SYNTAX;

    else if (ban_type == BANTYPE_ACCOUNT)
    {
        transform_account_name_string(str);
        str_hash = shstr_find(str); /* we need an shared string to check ban list */
    }

    else if (ban_type == BANTYPE_CHAR)
    {
        transform_player_name_string(str);
        str_hash = shstr_find(str);
    }

    /* Either search the account, IP or name lists */
    for(ol = (ban_type == BANTYPE_ACCOUNT ? ban_list_account :
              ban_type == BANTYPE_CHAR ? ban_list_player : ban_list_ip); ol; ol = ol->next)
    {
        /* Check for IP match or name match */
        if (ban_type == BANTYPE_ACCOUNT ? (ol->objlink.ban->account == str_hash) :
            ban_type == BANTYPE_CHAR ? (ol->objlink.ban->name == str_hash) :
            (!strcmp(ol->objlink.ban->ip, str)))
        {
            if (!(CONTR(op)->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)) &&
                 (ol->objlink.ban->ticks_init == -1))
            {
                ndi(NDI_UNIQUE, 0, op, "Only GMs and SAs can ban or unban if permanently banned.");
                return COMMANDS_RTN_VAL_ERROR;
            }

            remove_ban_entry(ol);

            if (!mute)
            {
                ndi(NDI_UNIQUE, 0, op, "You unbanned %s %s.",
                              ban_type == BANTYPE_ACCOUNT ? "account" : ban_type == BANTYPE_CHAR ? "character" : "IP",
                              str);
                LOG(llevSystem, "%s %s is unbanned by %s",
                    ban_type == BANTYPE_ACCOUNT ? "Account" : ban_type == BANTYPE_CHAR ? "Character" : "IP",
                    str, STRING_OBJ_NAME(op));
            }

            return COMMANDS_RTN_VAL_OK;
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* become a SA */
int command_sa(object_t *op, char *params)
{
    player_t *pl;

    if (op &&
        (pl = CONTR(op)))
    {
        if ((pl->gmaster_mode & GMASTER_MODE_SA))
        {
            remove_gmaster_mode(pl);
        }
        else
        {
            set_gmaster_mode(pl, GMASTER_MODE_SA);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* become a MM */
int command_mm(object_t *op, char *params)
{
    player_t *pl;

    if (op &&
        (pl = CONTR(op)))
    {
        if ((pl->gmaster_mode & GMASTER_MODE_MM) &&
            !(pl->gmaster_mode & GMASTER_MODE_SA))
        {
            remove_gmaster_mode(pl);
        }
        else
        {
            set_gmaster_mode(pl, GMASTER_MODE_MM);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* become a MW */
int command_mw(object_t *op, char *params)
{
    player_t *pl;

    if (op &&
        (pl = CONTR(op)))
    {
        if ((pl->gmaster_mode & GMASTER_MODE_MW) &&
            !(pl->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_MM)))
        {
            remove_gmaster_mode(pl);
        }
        else
        {
            set_gmaster_mode(pl, GMASTER_MODE_MW);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* become a GM */
int command_gm(object_t *op, char *params)
{
    player_t *pl;

    if (op &&
        (pl = CONTR(op)))
    {
        if ((pl->gmaster_mode & GMASTER_MODE_GM) &&
            !(pl->gmaster_mode & GMASTER_MODE_SA))
        {
            remove_gmaster_mode(pl);
        }
        else
        {
            set_gmaster_mode(pl, GMASTER_MODE_GM);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* become a VOL */
int command_vol(object_t *op, char *params)
{
    player_t *pl;

    if (op &&
        (pl = CONTR(op)))
    {
        if ((pl->gmaster_mode & GMASTER_MODE_VOL) &&
            !(pl->gmaster_mode & (GMASTER_MODE_SA | GMASTER_MODE_GM)))
        {
            remove_gmaster_mode(pl);
        }
        else
        {
            set_gmaster_mode(pl, GMASTER_MODE_VOL);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* Lists online gmasters unless they have requested privacy. */
int command_gmasterlist(object_t *op, char *params)
{
    objectlink_t *ol;

    if (params)
        return COMMANDS_RTN_VAL_SYNTAX;

    for(ol = gmaster_list_VOL; ol; ol = ol->next)
    {
        if(!CONTR(ol->objlink.ob)->privacy)
        {
            ndi(NDI_UNIQUE, 0, op, "%s",
                          CONTR(ol->objlink.ob)->quick_name);
        }
    }

    for(ol = gmaster_list_GM; ol; ol = ol->next)
    {
        if(!CONTR(ol->objlink.ob)->privacy)
        {
            ndi(NDI_UNIQUE, 0, op, "%s",
                          CONTR(ol->objlink.ob)->quick_name);
        }
    }

    for(ol = gmaster_list_MW; ol; ol = ol->next)
    {
        if(!CONTR(ol->objlink.ob)->privacy)
        {
            ndi(NDI_UNIQUE, 0, op, "%s",
                          CONTR(ol->objlink.ob)->quick_name);
        }
    }

    for(ol = gmaster_list_MM; ol; ol = ol->next)
    {
        if(!CONTR(ol->objlink.ob)->privacy)
        {
            ndi(NDI_UNIQUE, 0, op, "%s",
                          CONTR(ol->objlink.ob)->quick_name);
        }
    }

    for(ol = gmaster_list_SA; ol; ol = ol->next)
    {
        if(!CONTR(ol->objlink.ob)->privacy)
        {
            ndi(NDI_UNIQUE, 0, op, "%s",
                          CONTR(ol->objlink.ob)->quick_name);
        }
    }

    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* Lists, adds, or removes entries in gmaster_file. */
int command_gmasterfile(object_t *op, char *params)
{
    player_t     *pl;
    char        buf[MEDIUM_BUF],
               *cp;
    shstr_t      *subcommand = NULL;
    objectlink_t *ol;
    char        name[MEDIUM_BUF],
                host[MEDIUM_BUF],
                mode[MEDIUM_BUF];
    int         mode_id;

    if (!op ||
        op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    /* list all entries. */
    if (!params)
    {
        for (ol = gmaster_list; ol; ol = ol->next)
        {
            ndi(NDI_UNIQUE, 0, op, "%s", ol->objlink.gm->entry);
        }

        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    /* We need to make a working copy of params (because we may write
     * to it), and take the first word as the shstr_t subcommand. */
    sprintf(buf, "%s", params);

    if ((cp = strchr(buf, ' ')))
    {
        *(cp++) = '\0';

        while (*cp == ' ')
        {
            cp++;
        }

        SHSTR_FREE_AND_ADD_STRING(subcommand, buf);
    }
    /* For this command all subcommands have further parmeters, so no space in
     * params means the player typed nonsense. */
    else
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    /* Add an entry. */
    if (subcommand == subcommands.add)
    {
        SHSTR_FREE(subcommand);

        if (sscanf(cp, "%[^/]/%[^/]/%s", name, host, mode) != 3 ||
            (mode_id = check_gmaster_file_entry(name, host, mode)) == GMASTER_MODE_NO)
        {
            ndi(NDI_UNIQUE, 0, op, "Malformed or missing parameter.");

            return COMMANDS_RTN_VAL_SYNTAX;
        }

        if (!compare_gmaster_mode(mode_id, pl->gmaster_mode))
        {
            ndi(NDI_UNIQUE, 0, op, "You have insufficient permission to add this entry.");

            return COMMANDS_RTN_VAL_ERROR;
        }

        if (name[0] != '*')
        {
            uint8 i = 0;
            char  filename[HUGE_BUF];

            /* Account names must be all lowercase. */
            for (; name[i]; i++)
            {
                name[i] = tolower(name[i]);
            }

            sprintf(filename, "%s/%s/%s/%s/%s.acc",
                    settings.localdir, settings.accountdir, get_subdir(name),
                    name, name);

            if (access(filename, F_OK) != 0)
            {
                ndi(NDI_UNIQUE, 0, op, "There is no account of that name.");

                return COMMANDS_RTN_VAL_ERROR;
            }

            /* Well it looks nicer to capitalise the names once in the
             * gmaster_file. */
            name[0] = toupper(name[0]);
        }

        add_gmaster_file_entry(name, host, mode_id);
        write_gmaster_file();
    }
    /* List subset of entries. */
    else if (subcommand == subcommands.list)
    {
        int success = COMMANDS_RTN_VAL_SYNTAX;

        SHSTR_FREE(subcommand);

        // Note - legal for player to type: /gmasterfile list SA VOL
        // to get a list of SAs and VOLs
        if (strstr(cp, "SA"))
        {
            success = COMMANDS_RTN_VAL_OK_SILENT;

            for (ol = gmaster_list; ol; ol = ol->next)
            {
                struct _gmaster_struct *gm = ol->objlink.gm;

                if (gm->mode == GMASTER_MODE_SA)
                {
                    ndi(NDI_UNIQUE, 0, op, "%s", gm->entry);
                }
            }
        }

        if (strstr(cp, "MM"))
        {
            success = COMMANDS_RTN_VAL_OK_SILENT;

            for (ol = gmaster_list; ol; ol = ol->next)
            {
                struct _gmaster_struct *gm = ol->objlink.gm;

                if (gm->mode == GMASTER_MODE_MM)
                {
                    ndi(NDI_UNIQUE, 0, op, "%s", gm->entry);
                }
            }
        }

        if (strstr(cp, "MW"))
        {
            success = COMMANDS_RTN_VAL_OK_SILENT;

            for (ol = gmaster_list; ol; ol = ol->next)
            {
                struct _gmaster_struct *gm = ol->objlink.gm;

                if (gm->mode == GMASTER_MODE_MW)
                {
                    ndi(NDI_UNIQUE, 0, op, "%s", gm->entry);
                }
            }
        }

        if (strstr(cp, "GM"))
        {
            success = COMMANDS_RTN_VAL_OK_SILENT;

            for (ol = gmaster_list; ol; ol = ol->next)
            {
                struct _gmaster_struct *gm = ol->objlink.gm;

                if (gm->mode == GMASTER_MODE_GM)
                {
                    ndi(NDI_UNIQUE, 0, op, "%s", gm->entry);
                }
            }
        }

        if (strstr(cp, "VOL"))
        {
            success = COMMANDS_RTN_VAL_OK_SILENT;

            for (ol = gmaster_list; ol; ol = ol->next)
            {
                struct _gmaster_struct *gm = ol->objlink.gm;

                if (gm->mode == GMASTER_MODE_VOL)
                {
                    ndi(NDI_UNIQUE, 0, op, "%s", gm->entry);
                }
            }
        }

        return success;
    }
    /* Remove an entry. */
    else if (subcommand == subcommands.remove)
    {
        SHSTR_FREE(subcommand);

        if (sscanf(cp, "%[^/]/%[^/]/%s", name, host, mode) != 3 ||
            (mode_id = check_gmaster_file_entry(name, host, mode)) == GMASTER_MODE_NO)
        {
            ndi(NDI_UNIQUE, 0, op, "Malformed or missing parameter.");

            return COMMANDS_RTN_VAL_SYNTAX;
        }

        for (ol = gmaster_list; ol; ol = ol->next)
        {
            if (!strcasecmp(name, ol->objlink.gm->name) &&
                !strcmp(host, ol->objlink.gm->host) &&
                mode_id == ol->objlink.gm->mode)
            {
                if (!compare_gmaster_mode(ol->objlink.gm->mode,
                                          pl->gmaster_mode))
                {
                    ndi(NDI_UNIQUE, 0, op, "You have insufficient permission to remove this entry.");

                    return COMMANDS_RTN_VAL_ERROR;
                }

                remove_gmaster_file_entry(ol);
                write_gmaster_file();
                update_gmaster_file();

                break;
            }
        }

        if (!ol)
        {
            ndi(NDI_UNIQUE, 0, op, "Entry could not be found!");

           return COMMANDS_RTN_VAL_ERROR;
        }
    }
    /* Unknown subcommand. */
    else
    {
        SHSTR_FREE(subcommand);

        return COMMANDS_RTN_VAL_SYNTAX;
    }

    return COMMANDS_RTN_VAL_OK;
}

/* GROS */
/* Lists all plugins currently loaded with their IDs and full names.         */
int command_listplugins(object_t *op, char *params)
{
    displayPluginsList(op);

    return COMMANDS_RTN_VAL_OK;
}

/* GROS */
/* Loads the given plugin. The DM specifies the name of the library to load  */
/* (no pathname is needed). Do not ever attempt to load the same plugin more */
/* than once at a time, or bad things could happen.                          */
int command_loadplugin(object_t *op, char *params)
{
    char buf[MEDIUM_BUF];

    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    sprintf(buf, "%s/../plugins/%s",
            DATADIR, params);
    printf("Requested plugin file is %s\n",
           buf);
    initOnePlugin(buf);

    return COMMANDS_RTN_VAL_OK;
}

/* GROS */
/* Unloads the given plugin. The DM specified the ID of the library to       */
/* unload. Note that some things may behave strangely if the correct plugins */
/* are not loaded.                                                           */
int command_unloadplugin(object_t *op, char *params)
{
    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    removeOnePlugin(params);

    return COMMANDS_RTN_VAL_OK;
}

int command_ip(object_t *op, char *params)
{
    player_t *pl;

    if (!params)
        return COMMANDS_RTN_VAL_SYNTAX;

    if (!(pl = find_player(params)))
    {
        ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "No such player!");

        return COMMANDS_RTN_VAL_ERROR;
    }

    ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "IP of %s is %s",
                         params, pl->socket.ip_host);

    return COMMANDS_RTN_VAL_OK_SILENT;
}

int command_dm_dev(object_t *op, char *params)
{
    if (op->type != PLAYER)
        return 0;

    command_goto(op, "/dev/testmaps/testmap_main 2 2");

    return 0;
}

/* Toggle wizpass (walk through walls, do not move apply, etc). */
int command_wizpass(object_t *op, char *params)
{
    player_t *pl;

    if (op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    pl->gmaster_wizpass = !pl->gmaster_wizpass;
    pl->update_los = 1;
    ndi(NDI_UNIQUE, 0, op, "Toggled gmaster_wizpass to %u",
        pl->gmaster_wizpass);
    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* The matrix primarily determines whether player sees first system object on
 * square (instead of fmask). Toggle the matrix with the command on its own.
 *
 * It also can be used to specify which clayers are sent to the client. In this
 * mode you can, for example, turn off things under and over so you can observe
 * floors and fmasks without clutter. Specify a number after the command. This
 * is a bitmask of the clayers you want to see (1=floor, 2=fmask, 4=thing under,
 * 8=thing over).So the example would be 3). */
int command_matrix(object_t *op, char *params)
{
    player_t *pl;
    uint32    clayers;

    if (op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    clayers = (!pl->gmaster_matrix) ? 15 : 0;

    if (params)
    {
        sscanf(params, "%u", &clayers);

        if (clayers >= 16)
        {
            return COMMANDS_RTN_VAL_ERROR;
        }
    }

    pl->gmaster_matrix = clayers;
    ndi(NDI_UNIQUE, 0, op, "Set gmaster_matrix to %u", clayers);
    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* This toggles whether mobs can sense the players presence. */
int command_stealth(object_t *op, char *params)
{
    player_t *pl;

    if (op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

   pl->gmaster_stealth = !pl->gmaster_stealth;
   ndi(NDI_UNIQUE, 0, op, "Toggled gmaster_stealth to %u",
                 pl->gmaster_stealth);

    return COMMANDS_RTN_VAL_OK_SILENT;
}

int command_invisibility(object_t *op, char *params)
{
    player_t    *pl;

    if (op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    msp_rebuild_slices_without(MSP_KNOWN(op), op);
    pl->gmaster_invis = !pl->gmaster_invis;
    msp_rebuild_slices_with(MSP_KNOWN(op), op);
    OBJECT_UPDATE_VIS(op);
    ndi(NDI_UNIQUE, 0, op, "Toggled gmaster_invis to %u",
        pl->gmaster_invis);
    return COMMANDS_RTN_VAL_OK_SILENT;
}

/* '/dm_light x' switches the map master's personal light to
 * 1 <= x <= MAX_DARKNESS, or turns it off (x=0).
 * '/dm_light' toggles personal_light between off (0) and fullbeams
 * (MAX_DARKNESS). */
int command_dm_light(object_t *op, char *params)
{
    player_t *pl;
    sint32  personal_light;

    if (op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    personal_light = (!params)
                     ? ((pl->personal_light) ? 0 : MAX_DARKNESS)
                     : ABS(atoi(params));
    set_personal_light(pl, personal_light);
    ndi(NDI_UNIQUE, 0, op, "Switch personal light to %u.",
                  pl->personal_light);

    return COMMANDS_RTN_VAL_OK_SILENT;
}

int command_password(object_t *op, char *params)
{
    player_t        *pl;
    char             name[MEDIUM_BUF],
                     pwd_old[MEDIUM_BUF],
                     pwd_new[MEDIUM_BUF],
                     buf[MEDIUM_BUF];
    shstr_t         *name_sh = NULL;
    account_status   status;
    struct channels *channel;

    /* op must be a properly connected player. */
    if (!op ||
        op->type != PLAYER ||
        !(pl = CONTR(op)))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }

    /* params must be 3 strings: account name, old password, new password. */
    if (!params ||
        sscanf(params, "%s %s %s", name, pwd_old, pwd_new) != 3)
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    /* GMs can change a pwd without needing to know the old one. */
    if ((pl->gmaster_mode & GMASTER_MODE_GM) &&
         pwd_old[0] == '*' &&
         pwd_old[1] == '\0')
    {
        pwd_old[0] = '\0';
    }

    /* Make sure they're all valid. */
    if (!account_name_valid(name))
    {
        ndi(NDI_UNIQUE, 0, op, "That account name is not valid!");

        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (*pwd_old &&
             !password_valid(pwd_old))
    {
        ndi(NDI_UNIQUE, 0, op, "That old password is not valid!");

        return COMMANDS_RTN_VAL_ERROR;
    }
    else if (!password_valid(pwd_new))
    {
        ndi(NDI_UNIQUE, 0, op, "That new password is not valid!");

        return COMMANDS_RTN_VAL_ERROR;
    }

    /* GMs can change any account's pwd, others can only change their own. */
    SHSTR_FREE_AND_ADD_STRING(name_sh, name);

    if (!(pl->gmaster_mode & GMASTER_MODE_GM) &&
        pl->account_name != name_sh)
    {
        ndi(NDI_UNIQUE, 0, op, "You can only change the password of your own account!");
        SHSTR_FREE(name_sh);

        return COMMANDS_RTN_VAL_ERROR;
    }

    status = account_set_password(name_sh, pwd_old, pwd_new);

    switch (status)
    {
        case ACCOUNT_STATUS_CORRUPT:
            ndi(NDI_UNIQUE, 0, op, "The account file is corrupt!");
            return COMMANDS_RTN_VAL_ERROR;
        case ACCOUNT_STATUS_NOSAVE:
            ndi(NDI_UNIQUE, 0, op, "Unable to save account file!");
            return COMMANDS_RTN_VAL_ERROR;
        case ACCOUNT_STATUS_UNKNOWN:
            ndi(NDI_UNIQUE, 0, op, "That account does not exist!");
            return COMMANDS_RTN_VAL_ERROR;
        case ACCOUNT_STATUS_WRONGPWD:
            ndi(NDI_UNIQUE, 0, op, "The old password you supplied is incorrect!");
            return COMMANDS_RTN_VAL_ERROR;
    }

    pl = CONTR(op);
    SHSTR_FREE(name_sh);
    ndi(NDI_UNIQUE, 0, op, "OK!");

    /* Never log anyone's pwd, but do log who changed it to the GM channel. */
    if ((channel = findGlobalChannelFromName(NULL, CHANNEL_NAME_GM, 1)))
    {
        sprintf(buf, "Password change on account %s by IP >%s< Account >%s< Player >%s<%s!\n",
                name, pl->socket.ip_host, pl->account_name,
                STRING_OBJ_NAME(pl->ob),
                ((pl->gmaster_mode & GMASTER_MODE_GM)) ? " (GM)" : "");
        sendChannelMessage(NULL, channel, buf);
    }

    return COMMANDS_RTN_VAL_OK;
}

int command_bonus(object_t *op, char *params)
{
    int bonus = 0;

    // Accepts either 0 params or 1 param.
    if (params &&
        sscanf(params, "%d", &bonus) > 1)
    {
        return COMMANDS_RTN_VAL_SYNTAX;
    }

    global_exp_bonus = (float)bonus / 100.0f;

    return COMMANDS_RTN_VAL_OK;
}

// prototype - atm only change egomode for SA
// todo this should be extended to a "change all attribute scenario" later
// we are missing easy and fast object manipulating for SA
// -> look get_ob_diff in loader.c for that
// command is /change attribute value special
// special is an optional parameter, for /change egomode x it could be a playername, so SA can egobind for other players
int command_change_attribute(object_t *op, char *params)
{
    char attribute[MEDIUM_BUF] = "";
    char value[MEDIUM_BUF] = "";
    char special[MEDIUM_BUF] = "";
    object_t *obj;

    // Need to mark an item first.
    if (!(obj = find_marked_object(op)))
    {
        ndi(NDI_UNIQUE, 0,op, "First mark an item, then type: ~/change attribute value~");
        return COMMANDS_RTN_VAL_ERROR;
    }
    if (!params)
    {
        ndi(NDI_UNIQUE, 0, op, "use ~/change attribute value (special parameter if needed)~");
        return COMMANDS_RTN_VAL_ERROR;
    }
    int result;
    if ((result=sscanf(params, "%s %s %s", attribute, value, special))!=2 && result!=3)
    {
        ndi(NDI_UNIQUE, 0, op, "use ~/change attribute value (special parameter if needed)~");
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (strcmp(attribute, "egomode") == 0)
    {
        int val=atoi(value); // with atoi we can't differentiate if we have a non numeric character or a numeric 0
        if (val==0 && !isdigit(value[0]))
        {
            ndi(NDI_UNIQUE, 0, op, "error: attribute ~%s~ needs integer value", attribute, value);
        }
        else if (val<-1 || val>5)
        {
            ndi(NDI_UNIQUE, 0, op, "error: attribute ~%s~ invalid value ~%s~", attribute, value);
        }
        else
        {
            if (special[0]!=0)
            {
                // when we have special, this must be a valid player
                player_t *pl = find_player(special);
                if (!pl)
                {
                    ndi(NDI_UNIQUE, 0, op, "error: no such player!");
                    return COMMANDS_RTN_VAL_ERROR;
                }
                change_egomode(op, obj, val, pl);
            }
            else
            {
                change_egomode(op, obj, val, NULL);
            }
            // we don't care if change_egomode had really changed something
            // we simply inform client that we could have produced an item name change
            OBJECT_UPDATE_UPD(obj, UPD_NAME);
            return COMMANDS_RTN_VAL_OK;
        }
    }
    else
    {
      // todo add more attributes here
        ndi(NDI_UNIQUE, 0, op, "error: unknown/undefined attribute ~%s~", attribute);
    }

    return COMMANDS_RTN_VAL_ERROR;
}

/* Shows the waypoint menu to the player, with hardcoded image coordinates
 * on a client-side image. Eventually this should be replaced with a proper
 * overview generator and synced with the client at login.
 */
int command_waypoint(object_t *op, char *params)
{
    interface_t ifc;

    interface_create(&ifc, "wayp");
    interface_add_control(&ifc, "Stoneglow", (char)'b', "135,260");
    interface_add_control(&ifc, "Illuma", (char)'b', "80,150");
    interface_show(op, &ifc);

    return COMMANDS_RTN_VAL_OK;
}

// admin command to set/unset a player rank, can also fix missing rank force objects.
// if admin wants to target himself, he need to type his name
int command_set_rank(object_t *op, char *params)
{
    if (op == NULL || op->type != PLAYER)
        return COMMANDS_RTN_VAL_ERROR;

    if (!params || !*params)
    {
        ndi(NDI_UNIQUE, 0, op, "Usage: /setrank <playername> [rank text]");
        return COMMANDS_RTN_VAL_ERROR;
    }

    char playername[MEDIUM_BUF] = "";
    if (sscanf(params, "%s", playername) != 1)
    {
        ndi(NDI_UNIQUE, 0, op, "Error: Could not parse player name.");
        return COMMANDS_RTN_VAL_ERROR;
    }

    player_t *pl_target = find_player(playername);
    if (!pl_target)
    {
        ndi(NDI_UNIQUE, 0, op, "Player '%s' not found.", playername);
        return COMMANDS_RTN_VAL_ERROR;
    }
    object_t *target = pl_target->ob;

    char *rank_ptr = strstr(params, playername) + strlen(playername);
    while (*rank_ptr == ' ') rank_ptr++;

    object_t *rank_force_item = NULL;
    object_t *ob;

    for (ob = target->inv; ob; ob = ob->below)
    {
        if (ob->name && ob->name == shstr_cons.RANK_FORCE &&
            ob->arch == archetype_global._rank_force)
        {
            rank_force_item = ob;
            break;
        }
    }

    // if player miss this rank force item for some reasons, try to fix this problem
    if (!rank_force_item)
    {
        rank_force_item = arch_to_object(archetype_global._rank_force);
        if (rank_force_item)
        {
            SET_FLAG(rank_force_item, FLAG_APPLIED);
            insert_ob_in_ob(rank_force_item, target);
            ndi(NDI_UNIQUE, 0, op, "Repair: Added missing rank_force to %s.", target->name);
        }
        else
        {
            ndi(NDI_UNIQUE, 0, op, "Critical: Archetype rank_force not found in global list!");
            return COMMANDS_RTN_VAL_ERROR;
        }
    }

    if (*rank_ptr)
    {
        SHSTR_FREE_AND_ADD_STRING(rank_force_item->title, rank_ptr);
        ndi(NDI_UNIQUE, 0, op, "Rank for %s set to |%s|.", target->name, rank_ptr);
    }
    else
    {
        SHSTR_FREE(rank_force_item->title);
        ndi(NDI_UNIQUE, 0, op, "Rank for %s cleared.", target->name);
    }

    pl_target->socket.ext_title_flag = 1; /* demand update to client */
    return COMMANDS_RTN_VAL_OK;
}

// admin command to manage player spells. If player name is missing the player targeted is the admin themself.
// spell : shows a short usage line
// spell all : list of all existing spells
// spell list [player] : list of spells a player owns (missing player targets the admin)
// spell learn <spell> : learn spell (admin)
// spell unlearn <spell> : unlearn spell (admin)
// spell teach <player> <spell> : teach spell
// spell unteach <player> <spell> : unteach spell

// console parser is trimming all leading and ending spaces, also reducing spaces between args to max 1 space
// but to be save we use a while loop to jump over the spaces
int command_spell(object_t *op, char *params)
{
    if (!op || op->type != PLAYER) return COMMANDS_RTN_VAL_ERROR;

    if (!params || !*params)
    {
        ndi(NDI_UNIQUE, 0, op, "Usage: /spell <all, list, (un)learn, (un)teach>");
        return COMMANDS_RTN_VAL_ERROR;
    }

    char subcmd[MEDIUM_BUF] = "";
    sscanf(params, "%s", subcmd);

    // ALL: list all existing spells
    if (!strcasecmp(subcmd, "all"))
    {
        ndi(NDI_UNIQUE, 0, op, "Global Spell List ([Index] Name):");
        int i;
        for (i = 0; i < NROFREALSPELLS; i++)
        {
            if (spells[i].name && *spells[i].name)
            {
                ndi(NDI_UNIQUE, 0, op, "- [%3d] %s", i, spells[i].name);
            }
        }
        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    // we can add this here directly, because incoming params is for sure left trimmed
    char *ptr = params + strlen(subcmd);
    while (*ptr == ' ') ptr++;
    char playername[MEDIUM_BUF] = "";

    // LIST: list spells of player
    if (!strcasecmp(subcmd, "list"))
    {
        player_t *pl_target = NULL;

        if (*ptr != '\0' && sscanf(ptr, "%s", playername) == 1)
        {
            pl_target = find_player(playername);
        }
        else
        {
            pl_target = CONTR(op);
        }

        if (!pl_target)
        {
            ndi(NDI_UNIQUE, 0, op, "Player '%s' not found.", playername);
            return COMMANDS_RTN_VAL_ERROR;
        }

        ndi(NDI_UNIQUE, 0, op, "Spells known by %s:", pl_target->ob->name);
        int i;
        for (i = 0; i < pl_target->nrofknownspells; i++)
        {
            int sp_idx = pl_target->known_spells[i];
            ndi(NDI_UNIQUE, 0, op, "- [%d] %s", sp_idx, spells[sp_idx].name);
        }
        return COMMANDS_RTN_VAL_OK_SILENT;
    }

    object_t *target = NULL;
    int mode = 0; // 0 is unlearn/unteach, anything else is learn/teach
    // (UN)LEARN, (UN)TEACH
    if (!strcasecmp(subcmd, "learn"))
    {
        target = op;
        mode = 1;
    }
    else if(!strcasecmp(subcmd, "unlearn"))
    {
        target = op;
    }
    else if (!strcasecmp(subcmd, "teach"))
    {
        mode = 1;
    }
    else if (!strcasecmp(subcmd, "unteach"))
    {
        // nothing to do here
    }
    else
    {
        ndi(NDI_UNIQUE, 0, op, "Unknown sub-command. Use <all, list, (un)learn, (un)teach>.");
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (!target) // means teach or unteach, so we need to scan for a playername first
    {
        if (*ptr == '\0' || sscanf(ptr, "%s", playername) != 1)
        {
            ndi(NDI_UNIQUE, 0, op, "Usage: /spell %s <player> <spellname>", subcmd);
            return COMMANDS_RTN_VAL_ERROR;
        }

        player_t *pl_target = find_player(playername);
        if (!pl_target)
        {
            ndi(NDI_UNIQUE, 0, op, "Player '%s' not found.", playername);
            return COMMANDS_RTN_VAL_ERROR;
        }

        target = pl_target->ob;
        ptr = strstr(ptr, playername) + strlen(playername);
        while (*ptr == ' ') ptr++;
    }

    if (!*ptr)
    {
        ndi(NDI_UNIQUE, 0, op, "Usage: /spell %s %s <spellname>", subcmd, playername);
        return COMMANDS_RTN_VAL_ERROR;
    }

    int sp_idx = look_up_spell_name(ptr);
    if (sp_idx == -1)
    {
        // if admin wants to use the spell number directly
        if (isdigit(ptr[0]))
        {
            sp_idx = atoi(ptr);
            if (sp_idx < 0 || sp_idx >= NROFREALSPELLS) sp_idx = -1;
        }
    }

    if (sp_idx == -1)
    {
        ndi(NDI_UNIQUE, 0, op, "Spell '%s' not found.", ptr);
        return COMMANDS_RTN_VAL_ERROR;
    }

    if (mode)
    {
        if (check_spell_known(target, sp_idx))
        {
            ndi(NDI_UNIQUE, 0, op, "%s does already know that spell.", target->name);
            return COMMANDS_RTN_VAL_ERROR;
        }
        else
        {
            do_learn_spell(target, sp_idx);
            if (op != target)
                ndi(NDI_UNIQUE, 0, op, "Taught [%d] %s to %s.", sp_idx, spells[sp_idx].name, target->name);
        }
    }
    else
    {
        if (!check_spell_known(target, sp_idx))
        {
            ndi(NDI_UNIQUE, 0, op, "%s doesn't know that spell.", target->name);
            return COMMANDS_RTN_VAL_ERROR;
        }
        else
        {
            do_forget_spell(target, sp_idx);
            if (op != target)
                ndi(NDI_UNIQUE, 0, op, "Untaught [%d] %s from %s.", sp_idx, spells[sp_idx].name, target->name);
        }
    }
    return COMMANDS_RTN_VAL_OK;
}
