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

// =================================================================================
// QUEST SYSTEM DATA STRUCTURE OVERVIEW (OCTOBER 2025)
// =================================================================================

// --- 1. PLAYER OBJECT MAPPING --------------------------------------------------
// object_t *player:        living player object
// player_t *pl:            custom attribute set (custom_attrset) holding additionally player data for client and server
// pl->ob:                  pointer from pl to player
// player->custom_attrset:  pointer from player to pl
// CONTR(object_t *):       macro used to get the player_t* structure from the player object
//                          (CONTR is preferred convention over direct custom_attrset access)

// --- 2. QUEST TRIGGER (The Quest) -----------------------------------------------
// 'quest_trigger' object (always TYPE_QUEST_TRIGGER) is the trigger and the parent container for a quest

// SUBTYPE_QUEST_TRIGGER_NORMAL   0
// SUBTYPE_QUEST_TRIGGER_KILL     1
// SUBTYPE_QUEST_TRIGGER_KILLITEM 2
// SUBTYPE_QUEST_TRIGGER_ITEM     3

// Repeatability Logic:
// ->last_eat : max number quest can be repeated, 0 = quest can be done once
// ->stats.food : number of repeats left, -1 = not repeatable
// ->stats.food == -1 is also interpreted in lua plugin as qstats -1 == quest done
// todo this is a syntax missinterpretation, ignoring the repeat mechanics

// ->magic: current highest reached step reached by quest
// ->state: total quest step
// if (quest_trigger->magic < quest_trigger->state) // check for current quest step < total quest step
// (sint8)quest_item->last_heal -> step id this item belongs to
// item can also have a ->magic value compared with quest_trigger->magic
// todo this step logics need to be documented better
/*Logik	Interpretation
quest_trigger->magic == (sint8)quest_item->last_heal	means: player has done this step before (found the item before), stop trigger
quest_trigger->magic = (sint8)quest_item->last_heal	means: player has found the item, store this as current progress
quest_trigger->magic == quest_trigger->state	means: current progress (magic) has reached quest goal (state), quest "finished"
*/

// --- 3. QUEST ITEM HIERARCHY ----------------------------------------------------
// we have three versions of a quest item in player:

// 1. quest_item (template):       the invisible template object required by the trigger
// 2. player_quest_item (visible): a visible copy in the player's inventory, tracked for completion
// 3. one_drop_quest_item (lock):  a special copy stored in 'pl->quest_one_drop' to prevent repeat drops
// additionally we have normal quest item or one drop quest item in monsters/containers

// **Quest Item Match/Find Attributes:**
// (Used by find_quest_item to match player_quest_item against quest_item template)
// ->type
// ->name
// ->title
// ->slaying (ID string)

// **One-Drop Lock Attributes:**
// (Used to check for lock item in pl->quest_one_drop to prevent future drops)
// ->name
// ->title
// ->slaying
// ->race (item->arch->name)
// triggering a one drop, there is also check for skill group level or main level and a roll
// ->item_skill (0 means level is checked against player level, > means level is checked against skill_group -1)
// ->item_level
// ->last_grace = 0 is 100% drop/success chance. last_grace > 0 means success if roll 0 in range [0, last_grace].

// --- 4. DATA ORGANIZATION (Sub-Objects) -----------------------------------------

// Q... are the icons representing the objects when examine with sa
// QC: quest containers
// QC: onedrops  : SUBTYPE_QUEST_CONTAINER_ONEDROP 0 : pl->quest_one_drop
// QC: list done : SUBTYPE_QUEST_CONTAINER_DONE    1 : pl->quests_done
// QC: normal    : SUBTYPE_QUEST_CONTAINER_NORMAL  2 : pl->quests_type_normal
// QC: kill      : SUBTYPE_QUEST_CONTAINER_KILL    3 : pl->quests_type_kill
// Quest: quest(trigger) and container for QU and QI and quest_items (directly or indirectly with sub folder QI)
// QU: quest update object
// QI: quest info object and container for quest kill items

// QUEST_TRIGGER is stored in different containers in object_t *player, also linked to player_t *pl
// SUBTYPE_QUEST_TRIGGER_NORMAL   : QC:normal    : SUBTYPE_QUEST_CONTAINER_NORMAL  2 : pl->quests_type_normal
// SUBTYPE_QUEST_TRIGGER_KILL     : QC:kill      : SUBTYPE_QUEST_CONTAINER_KILL    3 : pl->quests_type_kill
// SUBTYPE_QUEST_TRIGGER_KILLITEM : QC:kill      : SUBTYPE_QUEST_CONTAINER_KILL    3 : pl->quests_type_kill
// SUBTYPE_QUEST_TRIGGER_ITEM     : QC:normal    : SUBTYPE_QUEST_CONTAINER_NORMAL  2 : pl->quests_type_normal
//                                : QC:onedrops  : SUBTYPE_QUEST_CONTAINER_ONEDROP 0 : pl->quest_one_drop
// one time finished quests (also if the are repeatable) are stored in
//                                  QC:list done : SUBTYPE_QUEST_CONTAINER_DONE    1 : pl->quests_done

// SUBTYPE_QUEST_TRIGGER_ITEM (QC:normal):
// - Quest items templates (no one drops) stored directly in 'quest_trigger->inv'
// - Players get copies of quest items in player->inv

// SUBTYPE_QUEST_TRIGGER_ITEM (QC:onedrops):
// - Quest Items (one drops) stored in 'pl->quest_one_drop' to lock them (players can't find this anymore)
// - Players get a real copy once in player->inv

// SUBTYPE_QUEST_TRIGGER_KILL and SUBTYPE_QUEST_TRIGGER_KILLITEM (QC:kill):
// - Quest Update (QU) and Quest Info (QI) are linked under 'quest_trigger->inv'
// - QI (TYPE_QUEST_INFO) is a sub-container holding the Quest Kill Items in 'QI->inv'

// TYPE_QUEST_UPDATE
//->subtype
// SUBTYPE_QUEST_UPDATE_ARBITRARY 0
// SUBTYPE_QUEST_UPDATE_KILLITEM  1
// SUBTYPE_QUEST_UPDATE_KILL      2
// attributes used for matching
//->race
//->name
//->title
//->slaying
//->weight_limit (player level?)

// TYPE_QUEST_INFO kill
// ->race (arch->name()
// ->name (if name is same then arch name, then this is probably the compare criteria)
// ->title
// ->slaying (race)
// ->weight_limit (level)


// searchs for quest item in player inventory
// searchs also recursiv iterativ in containers
// checks quest type, quest name, quest title, quest slaying (quest id string)
// return matching object or NULL
static object_t *find_quest_item(object_t *player, object_t *quest_item)
{
    object_t *ob, *next;
    object_t *container = NULL; // need NULL for ITERATIVE_BROWSE_NORMAL_INVENTORY macro

    FOREACH_OBJECT_IN_OBJECT(ob, player, next)
    {
        ITERATIVE_BROWSE_NORMAL_INVENTORY(container, ob, player, next);

        if (QUERY_FLAG(ob, FLAG_SYS_OBJECT))
            continue;

        if (ob->type == quest_item->type &&
            ob->name == quest_item->name &&
            ob->title == quest_item->title &&
            ob->slaying == quest_item->slaying)
        {
            return ob;
        }
    }

    return NULL;
}

/* check the player if we can drop a one-drop quest trigger item */
// search for one-drop quest in player->custom_attrset->quest_one_drop
// compares name, title, slaying(id string?) and race(arch->name)
// return matching object or NULL
static inline object_t *find_one_drop_quest_item(object_t *player, object_t *one_drop_quest_item)
{
    player_t *pl = CONTR(player);

    object_t *ob, *next;
    FOREACH_OBJECT_IN_OBJECT(ob, pl->quest_one_drop, next)
    {
        /* the race to arch compare is needed for faked items and to hold comp. to beta 3 and lower */
        if (ob->name == one_drop_quest_item->name &&
            ob->title == one_drop_quest_item->title &&
            ob->slaying == one_drop_quest_item->slaying &&
            ob->race == one_drop_quest_item->arch->name)
        {
            return ob;
        }
    }

    return NULL;
}

// search for quest(trigger) in player->custom_attrset->quests_type_normal matching item
// ob->magic is current step id of quest(trigger)
// item->last_heal or item->magic is step id on item
static inline object_t *find_quest_trigger_normal(object_t *player, object_t *item)
{
    player_t *pl = CONTR(player);

    object_t *ob, *next;
    FOREACH_OBJECT_IN_OBJECT(ob, pl->quests_type_normal, next)
    {
        if (ob->name == item->name && (ob->magic == item->magic || ob->magic == item->last_heal))
            return ob;
    }

    return NULL;
}

// insert a copy of a quest item into a player
// returns player item or NULL
static inline object_t *add_quest_item(object_t *player, object_t *quest_item)
{
    object_t *player_item;

    player_item = get_object();
    copy_object(quest_item, player_item);
    THING_IDENTIFY(player_item);
    player_item = insert_ob_in_ob(player_item, player);

    return player_item;
}

// add a copy of quest item to player inventory and when it's a one drop add it also in quest_one_drop
static inline object_t *add_one_drop_quest_item(object_t *player, object_t *quest_item)
{
    player_t *pl = CONTR(player);

    // if it's a one drop, make a copy and insert this copy in pl->quest_one_drop
    // such marked players can't find this one drop anymore
    if (QUERY_FLAG(quest_item, FLAG_ONE_DROP))
    {
        object_t *container;
        object_t *copy;

        validate_add_container_quest_one_drop(pl);
        container = pl->quest_one_drop;
        copy = get_object();
        copy_object_data(quest_item, copy); /* copy without put on active list */
        /* just to be on the secure side ... */
        copy->speed = 0.0f;
        CLEAR_FLAG(copy, FLAG_ANIMATE);
        THING_IDENTIFY(copy);
        SHSTR_FREE_AND_ADD_STRING(copy->race, quest_item->arch->name);  // copy->race <- ob->arch->name
        insert_ob_in_ob(copy, container);
        // THING_IDENTIFY(quest_item); // why is this inside scope? also no need to id the quest_item, we id later the player_item
    }

    CLEAR_FLAG(quest_item, FLAG_ONE_DROP);

    return add_quest_item(player, quest_item); // give item to player
}

// this can be the one drop quest item we want to enter in pl->quest_one_drop container
// or a quest item we want to insert in pl->quests_type_normal container
void insert_quest_item(object_t *quest_item, object_t *player)
{
    // we have 3 calls we can trust, 1 from container_link() and 2 from KillMonster()
    // all 3 sending a pl->ob, so no need for a sanity check here
    // if (player == NULL || player->type != PLAYER) return;

    player_t *pl = CONTR(player);

// logic for quest_one_drop
    if (QUERY_FLAG(quest_item, FLAG_ONE_DROP))
    {
        // check against skill group or player level
        if (quest_item->item_skill > 0 &&
            quest_item->item_level > pl->skillgroup_ptr[quest_item->item_skill - 1]->level)
            return;
        // else
        if (quest_item->item_level > player->level)
            return;

        // last_grace = 0 is 100% chance, last_grace > 0 is success when we roll a 0 in range 0 - last_grace
        if (quest_item->last_grace > 0 &&
            (RANDOM() % (1 + quest_item->last_grace)) != 0)
            return;

        /* marks one drop quest items */
        object_t *ob, *next;
        FOREACH_OBJECT_IN_OBJECT(ob, quest_item, next)
        {
            if (QUERY_FLAG(ob, FLAG_ONE_DROP))
            {
                if (find_one_drop_quest_item(player, ob))
                    continue;

                // add a copy (lock entry) in pl->quest_one_drop, so this item don't drop anymore

                // todo this could be optimized, we have redundancy with add_one_drop_quest_item
                object_t *copy = get_object();
                copy_object_data(ob, copy); /* copy without put on active list */
                /* just to be on the secure side ... */
                copy->speed = 0.0f;
                CLEAR_FLAG(copy, FLAG_ANIMATE);
                CLEAR_FLAG(copy, FLAG_SENTIENT);
                THING_IDENTIFY(copy);
                SHSTR_FREE_AND_ADD_STRING(copy->race, ob->arch->name); // copy->race <- ob->arch->name
                // THING_IDENTIFY(ob); // why id ob ? we discard ob and id player_item
                (void)insert_ob_in_ob(copy, pl->quest_one_drop);
            }
            else
            {
                if (find_quest_item(player, ob))
                    continue;
            }

            // give item to player
            object_t *player_item = get_object();
            copy_object(ob, player_item);
            THING_IDENTIFY(player_item);
            (void)insert_ob_in_ob(player_item, player);
            // should this trigger for both situations? also for the non one drops
            (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_onedrop,
                NULL, player, player_item, NULL, NULL, 0, 0);
        }
    }
// logic for quests_type_normal
    else
    {
        // search for the quest(trigger) in pl->quests_type_normal container,
        // this is also the inventory we need to work in
        object_t *quest_trigger;

        if ((quest_trigger = find_quest_trigger_normal(player, quest_item)) &&
            quest_trigger->magic != (sint8)quest_item->last_heal)
        // this can not handle more steps, it can only check against one step, todo check the idea behind this logic implementation
        {
            quest_trigger->magic = (sint8)quest_item->last_heal;

            if (quest_item->msg) // quest_item has his own message we need to trigger
                ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "%s", quest_item->msg);

            char buf[MEDIUM_BUF] = "";
            object_t *ob, *next;
            FOREACH_OBJECT_IN_OBJECT(ob, quest_trigger, next)
            {
                // skip this insert, if we have quest_item
                if (find_quest_item(player, ob) == NULL)
                {
                    object_t *player_quest_item = get_object();
                    copy_object(ob, player_quest_item);
                    THING_IDENTIFY(player_quest_item);
                    (void)insert_ob_in_ob(player_quest_item, player);
                    sprintf(buf, "You found the quest item %s~\n", query_name(player_quest_item, player, ARTICLE_NONE, 0));
                }
            }

            if (quest_trigger->magic == quest_trigger->state)
                sprintf(strchr(buf, '\0'), "Quest completed!");

            update_quest(quest_trigger, SUBTYPE_QUEST_UPDATE_ARBITRARY, NULL, NULL, buf);
        }
    }
}

// removes matching quest items in relation to player_quest_item->nrof
// it supports decrease of splitted quest items, but is inefficient, when calling multiply times find_quest_item
// and restart each time the search again
static inline void remove_quest_items(player_t *pl, object_t *quest_item)
{
    // we need to handle on both "sites" situations for nrof = 0 means nrof = 1
    int nrof_target = quest_item->nrof ? quest_item->nrof : 1;
    object_t *player_quest_item;

    while (nrof_target > 0 && (player_quest_item = find_quest_item(pl->ob, quest_item)))
    {
        int nrof_stack = player_quest_item->nrof ? player_quest_item->nrof : 1;
        // this is maximum we can send to decrease_ob_nr(player_quest_item, x)
        int nrof_remove = (nrof_target < nrof_stack) ? nrof_target : nrof_stack;
        decrease_ob_nr(player_quest_item, nrof_remove);
        nrof_target -= nrof_remove;
    }
}

/* if we found a player with missing or incomplete quest containers,
 * we install & set them here. We check also the integrety of the ptrs.
 * IMPORTANT! don't call this function BEFORE the player has been send to his
 * first fix_player() or we will double the containers. */
// ? fix_player is only validating the pointers, when finding quest containers

// there is only one initial call to add all 4 quest containers necessary
// later we need situationally validate the container, we really want to address (sa could have removed, or a bug)
// validate again and again all 4 containers is unnecessary processing time
// that's reason I splitted all 4 validations in separate functions, so we can direct jump in the one we need
// beside that the old jumping to validate all 4 is still accessable

void validate_add_container_quest_one_drop(player_t *pl)
{
    if (pl->quest_one_drop == NULL || pl->quest_one_drop->env != pl->ob || !OBJECT_VALID(pl->quest_one_drop, pl->quest_one_drop_count))
    {
        pl->quest_one_drop = arch_to_object(archetype_global._quest_container);
        pl->quest_one_drop_count = pl->quest_one_drop->count;
        pl->quest_one_drop->subtype = SUBTYPE_QUEST_CONTAINER_ONEDROP;
        SHSTR_FREE_AND_ADD_STRING(pl->quest_one_drop->name, "QC: onedrops");
        insert_ob_in_ob(pl->quest_one_drop, pl->ob);
    }
}

void validate_add_container_quests_done(player_t *pl)
{
    if (pl->quests_done == NULL || pl->quests_done->env != pl->ob || !OBJECT_VALID(pl->quests_done, pl->quests_done_count))
    {
        pl->quests_done = arch_to_object(archetype_global._quest_container);
        pl->quests_done_count = pl->quests_done->count;
        pl->quests_done->subtype = SUBTYPE_QUEST_CONTAINER_DONE;
        SHSTR_FREE_AND_ADD_STRING(pl->quests_done->name, "QC: list done");
        insert_ob_in_ob(pl->quests_done, pl->ob);
    }
}

void validate_add_container_quests_type_kill(player_t *pl)
{
    if (pl->quests_type_kill == NULL || pl->quests_type_kill->env != pl->ob || !OBJECT_VALID(pl->quests_type_kill, pl->quests_type_kill_count))
    {
        pl->quests_type_kill = arch_to_object(archetype_global._quest_container);
        pl->quests_type_kill_count = pl->quests_type_kill->count;
        pl->quests_type_kill->subtype = SUBTYPE_QUEST_CONTAINER_KILL;
        SHSTR_FREE_AND_ADD_STRING(pl->quests_type_kill->name, "QC: kill");
        insert_ob_in_ob(pl->quests_type_kill, pl->ob);
    }
}

void validate_add_container_quests_type_normal(player_t *pl)
{
    if (pl->quests_type_normal == NULL || pl->quests_type_normal->env != pl->ob || !OBJECT_VALID(pl->quests_type_normal, pl->quests_type_normal_count))
    {
        pl->quests_type_normal = arch_to_object(archetype_global._quest_container);
        pl->quests_type_normal_count = pl->quests_type_normal->count;
        pl->quests_type_normal->subtype = SUBTYPE_QUEST_CONTAINER_NORMAL;
        SHSTR_FREE_AND_ADD_STRING(pl->quests_type_normal->name, "QC: normal");
        insert_ob_in_ob(pl->quests_type_normal, pl->ob);
    }
}

// add quest containers if needed
// todo lua GameObject_AddOneDropQuest is still jumpin in here, chould call validate_add_container_quest_one_drop instead
// but needs implementation of sub validate functions in hook list
void add_quest_containers(object_t *player)
{
    // all calls coming from quest.c and one call coming from GameObject_AddOneDropQuest is for sure a player object
    // if (player->type != PLAYER) return;
    player_t *pl = CONTR(player);

    validate_add_container_quest_one_drop(pl);
    validate_add_container_quests_done(pl);
    validate_add_container_quests_type_kill(pl);
    validate_add_container_quests_type_normal(pl);
}

// insert quest(trigger) in correct quest folder
void add_quest_trigger(object_t *player, object_t *quest_trigger)
{
    // call from quest.c is player, call from lua GameObject_AddQuest is player
    player_t *pl = CONTR(player);
    // both calls also sending quest_trigger->type TYPE_QUEST_TRIGGER
    // but better check the type here again to not insert a invalid object type in player data
    if (quest_trigger->type != TYPE_QUEST_TRIGGER)
    {
        LOG(llevBug, "BUG:: %s/add_quest_trigger(): quest_trigger (%s[%d]) is not a type quest_trigger!\n",
            __FILE__, STRING_OBJ_NAME(quest_trigger), TAG(quest_trigger));
        return;
    }

    switch (quest_trigger->subtype)
    {
        case SUBTYPE_QUEST_TRIGGER_NORMAL:
        case SUBTYPE_QUEST_TRIGGER_ITEM:
            validate_add_container_quests_type_normal(pl);
            insert_ob_in_ob(quest_trigger, pl->quests_type_normal);
            break;

        case SUBTYPE_QUEST_TRIGGER_KILL:
        case SUBTYPE_QUEST_TRIGGER_KILLITEM:
            validate_add_container_quests_type_kill(pl);
            insert_ob_in_ob(quest_trigger, pl->quests_type_kill);
            break;

        default:
            LOG(llevBug, "BUG:: %s/add_quest_trigger(): Wrong quest subtype: %d!\n",
                __FILE__, quest_trigger->subtype);
    }
}

/* if we change the quest type and/or the quest_trigger status,
 * we must move the quest_trigger from one container to another. */
/* quest_trigger->last_eat is the max number of times this quest can be repeated (ie,
 * 0 means the quest can be done once).
 * quest_trigger->stats.food is the number of repeats left. When it reaches -1, the
 * quest is not repeatable. */

// this is more a set repeatable count, including a min/max cap in range (-1, max_repeatable)

// when repeatable count alias "quest_status" is -1
// remove all quest items in relation to this quest in player inventory
// remove the quest(trigger) including any sub quest_update, quest_info, quest_items
// and insert the quest(trigger) without inv in quests_done

// when it is < max_repeatable
// remove all quest items in relation to this quest in player inventory
// remove the quest(trigger) and insert it in quests_done, but keep the sub quest_update, quest_info, quest_item_templates
// so its ready for next "repeat round"

// when it is == max_repeatable it's mostly first time set_quest_status is called for this quest(trigger)
// then call add_quest_trigger(player, quest_trigger)
void set_quest_status(object_t *quest_trigger, int quest_status, int quest_type)
{
    object_t *player = is_player_inv(quest_trigger);

    if (player == NULL)
    {
        LOG(llevBug, "set_quest_status(): quest_trigger not in player/container (env is %s)!\n",
            STRING_OBJ_NAME(quest_trigger->env));
        return;
    }
    player_t *pl = CONTR(player);

    remove_ob(quest_trigger);
    quest_trigger->subtype = quest_type;
    quest_trigger->stats.food = CLAMP(quest_status, -1, quest_trigger->last_eat); // adjust inside range (-1, max_repeatable)

    if (quest_trigger->stats.food < quest_trigger->last_eat) // this is probably not a first set_quest_status call,
    // could be quest_trigger is repeatable or reached his final step (no more repeatable)
    // both situations clean the quest items and transfer the quest(trigger) to pl->quests_done
    // only difference is one line of code, where no more repeatables clean the whole inv, see below
    {
        // first remove the quest items
        if (quest_type == SUBTYPE_QUEST_TRIGGER_ITEM)
        {
            // search the quest items direct in their own inventory
            if (quest_trigger->type == TYPE_QUEST_TRIGGER) // not sure if we need to check this again, todo check the callers
            // normally a quest_trigger object should be TYPE_QUEST_TRIGGER
            {
                object_t *ob;
                for (ob = quest_trigger->inv; ob != NULL; ob = ob->below)
                {
                    // beside the items, we want to remove in quest_trigger->inv, there can only be TYPE_QUEST_UPDATE system object in,
                    // so check for this directly and delete all other
                    if (ob->type != TYPE_QUEST_UPDATE)
                        remove_quest_items(pl, ob);
                }
            }
        }
        else if (quest_type == SUBTYPE_QUEST_TRIGGER_KILLITEM)
        {
            object_t *target;

            for (target = quest_trigger->inv; target != NULL; target = target->below)
            {
                if (target->type == TYPE_QUEST_INFO)
                {
                    object_t *ob;
                    for (ob = target->inv; ob != NULL; ob = ob->below)
                    {
                        // in TYPE_QUEST_INFO are only items, no other objects,
                        // TYPE_QUEST_UPDATE is outside TYPE_QUEST_INFO in quest_trigger
                        // so we can remove all objects in here
                        remove_quest_items(pl, ob);
                    }
                }
            }
        }

        if (quest_trigger->stats.food == -1) // quest no longer repeatable
            remove_ob_inv(quest_trigger); /* clear quest data inventory before we neutralize */

        // insert quest(trigger) in quest done (also when its possible to repeat this)
        insert_ob_in_ob(quest_trigger, pl->quests_done);
        (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_quest,
            NULL, player, quest_trigger, NULL, NULL, 0, 0);
    }
    else // quest_trigger->stats.food == quest_trigger->last_eat // quest first set_status call
    {
        // insert quest(trigger) in his correct quest folder
        add_quest_trigger(player, quest_trigger);
    }
}

/* Checks the active status of quest_trigger for pl, returning the appropriate
 * QSTAT_* code. Note that active status is not the same as status.
 *
 * Status includes whether or not a player is eligible for the quest (QSTAT_NO
 * or QSTAT_DISALLOW) and therefore cannot be QSTAT_UNKNOWN. Status can only be
 * ascertained with a script (because the eligibility criteria rely on certain
 * checks and lists defined only within the script).
 *
 * Active status therefore cannot check eligiblity. Hence QSTAT_UNKNOW says
 * nothing of eligibility, it just means the player is not doing/has not done
 * this quest (and that includes because the quest -- or player -- does not
 * exist or duff values have been passed to this function).
 *
 * Additionally, where a quest has been done but is still repeatable, QSTAT_NO
 * is returned. Again, this does not imply actual eligibility, it just
 * differentiates the return from QSTAT_DONE. */

// all calls from quest.c and lua GameObject_GetQuest are pl
// GameObject_GetQuest quest_trigger can be NULL, todo catch this there
int quest_get_active_status(player_t *pl, object_t *quest_trigger)
{
    object_t *ob, *next;

    if (quest_trigger == NULL || quest_trigger->type != TYPE_QUEST_TRIGGER)
        return QSTAT_UNKNOWN;

    // is quest done/repeatable?
    validate_add_container_quests_done(pl);
    if (quest_trigger->env == pl->quests_done)
    {
        if (quest_trigger->stats.food == -1)
            return QSTAT_DONE; // quest is done and no more repeatable
        else
            return QSTAT_NO; // quest is done but repeatable
    }

    switch (quest_trigger->subtype)
    {
        /* Normal quests have 1 or more steps */
        case SUBTYPE_QUEST_TRIGGER_NORMAL:
            validate_add_container_quests_type_normal(pl);
            if (quest_trigger->env != pl->quests_type_normal)
                return QSTAT_UNKNOWN;

            if (quest_trigger->magic < quest_trigger->state) // current quest step < total quest step
                return QSTAT_ACTIVE;

            return QSTAT_SOLVED;

        /* Kill quests require the player to kill 1 or more defined targets*/
        case SUBTYPE_QUEST_TRIGGER_KILL:
            validate_add_container_quests_type_kill(pl);
            if (quest_trigger->env != pl->quests_type_kill)
                return QSTAT_UNKNOWN;

            FOREACH_OBJECT_IN_OBJECT(ob, quest_trigger, next)
            {
                if (ob->type == TYPE_QUEST_UPDATE)
                    continue;

                // coming here this must be the TYPE_QUEST_INFO object

                if (ob->level < ob->last_sp) // current kills < total kills
                    return QSTAT_ACTIVE;
            }
            return QSTAT_SOLVED;

        case SUBTYPE_QUEST_TRIGGER_KILLITEM:

            validate_add_container_quests_type_kill(pl);
            if (quest_trigger->env != pl->quests_type_kill)
                return QSTAT_UNKNOWN;

            FOREACH_OBJECT_IN_OBJECT(ob, quest_trigger, next)
            {
                if (ob->type == TYPE_QUEST_UPDATE)
                    continue;

                // coming here this must be the TYPE_QUEST_INFO object

                object_t *item = ob->inv;
                // count matching quest items nrof and check if its enough
                if (item != NULL &&
                    get_nrof_quest_item(pl->ob, item->arch->name, item->name, item->title) < item->nrof)
                {
                    return QSTAT_ACTIVE;
                }
            }
            return QSTAT_SOLVED;

        /* Item quests require the player to collect 1 or more items */
        case SUBTYPE_QUEST_TRIGGER_ITEM:
            validate_add_container_quests_type_normal(pl);
            if (quest_trigger->env != pl->quests_type_normal)
                return QSTAT_UNKNOWN;

            // our "info object" is here directly the quest_trigger
            // with one TYPE_QUEST_UPDATE and quest items in ->inv

            object_t *ob, *next;
            FOREACH_OBJECT_IN_OBJECT(ob, quest_trigger, next)
            {
                if (ob->type == TYPE_QUEST_UPDATE)
                    continue;

                // count matching quest items nrof and check if its enough
                if (get_nrof_quest_item(pl->ob, ob->arch->name, ob->name, ob->title) < ob->nrof)
                    return QSTAT_ACTIVE;
            }
            return QSTAT_SOLVED;
    }
    return QSTAT_UNKNOWN; // better would be to log this
}

// (quest_trigger) all calls from quest.c are not NULL, lua GameObject_UpdateQuest call is not NULL
int update_quest(object_t *quest_trigger, uint8 quest_update_subtype, object_t *info, char *text, char *vim)
{
    object_t *player = is_player_inv(quest_trigger);
    if (player == NULL)
    {
        LOG(llevBug, "BUG:: %s/update_quest(): quest_trigger is not in a player!\n", __FILE__);
        return 0;
    }

    player_t *pl = CONTR(player);

    if (quest_trigger->env->type != TYPE_QUEST_CONTAINER)
    {
        LOG(llevBug, "BUG:: %s/update_quest(): quest_trigger not in player's quest container!\n", __FILE__);
        return 0;
    }

    if (info != NULL && info->type != TYPE_QUEST_INFO)
    {
        LOG(llevBug, "BUG:: %s:update_quest(): Ignoring update, info must be type %u (is %u)!\n",
            __FILE__, TYPE_QUEST_INFO, info->type);

        return 0;
    }

    /* Non-arbitrary updates are simply running totals (x/y) of kills or
     * killitems (in future perhaps others). Arbitrary updates are anything
     * else (including those added by script). Arbitraries always produce a new
     * update. Non-arbitraries overwrite the previous update. */
    if (quest_update_subtype != SUBTYPE_QUEST_UPDATE_ARBITRARY)
    {
        object_t *tmp, *next;

        /* Remove the first (therefore only) exact match update. */
        FOREACH_OBJECT_IN_OBJECT(tmp, quest_trigger, next)
        {
            if (tmp->type == TYPE_QUEST_UPDATE &&
                tmp->subtype == quest_update_subtype &&
                tmp->race == info->race &&
                tmp->name == info->name &&
                tmp->title == info->title &&
                tmp->slaying == info->slaying &&
                tmp->weight_limit == info->weight_limit)
            {
                remove_ob(tmp);
                break;
            }
        }
    }

    /* Create an empty quest_update of the specified quest_update_subtype. */
    object_t *quest_update = arch_to_object(archetype_global._quest_update);
    quest_update->subtype = quest_update_subtype;

    /* Set the info attributes if info != NULL. Note that ->name should never
     * be NULL for any object. The server will cope (from 0.10.6 to 0.10.6-d it
     * would crash) but it's bad practice. */
    if (info == NULL)
    {
        SHSTR_FREE(quest_update->race);
        SHSTR_FREE(quest_update->title);
        SHSTR_FREE(quest_update->slaying);
        quest_update->weight_limit = 0;
    }
    else
    {
        if (info->race == NULL)
        {
            SHSTR_FREE(quest_update->race);
        }
        else
        {
            SHSTR_FREE_AND_ADD_REF(quest_update->race, info->race);
        }

        if (info->name == NULL)
        {
            LOG(llevBug, "BUG:: update_quest(): info with no name for update to quest_trigger %s!\n",
                STRING_OBJ_NAME(quest_trigger));
             // bug but we continue here ? <- todo
        }
        else
        {
            SHSTR_FREE_AND_ADD_REF(quest_update->name, info->name);
        }

        if (info->title == NULL)
        {
            SHSTR_FREE(quest_update->title);
        }
        else
        {
            SHSTR_FREE_AND_ADD_REF(quest_update->title, info->title);
        }

        if (info->slaying == NULL) // info_id_string ?
        {
            SHSTR_FREE(quest_update->slaying);
        }
        else
        {
            SHSTR_FREE_AND_ADD_REF(quest_update->slaying, info->slaying);
        }

        quest_update->weight_limit = info->weight_limit;
    }

    /* Give the update a timestamp, write text to it, and insert it in quest_trigger. */
    // ?
    // print_tad returns a char pointer to an extern error char buffer
    // this error buffer is also used to print time in player status text
    // and also used to dump dump_object
    // setting this extern char buffer for all quest_update as time stamp is more than just wrong
    // I deactivate this, till we have better quest timestamp concept

    // map_t *m = parent_map(player);
    // get_tad(m->tadnow, m->tadoffset);
    // quest_update->custom_attrset = print_tad(m->tadnow, TAD_SHOWTIME | TAD_SHOWDATE);

    SHSTR_FREE_AND_ADD_STRING(quest_update->msg, (text) ? text : vim);
    insert_ob_in_ob(quest_update, quest_trigger);

    /* Set FLAG_BLIND on quest_trigger to indicate it has an unread update. */
    SET_FLAG(quest_trigger, FLAG_BLIND);

    /* Notify player that a quest has been updated. */
    ndi(NDI_UNIQUE | NDI_NAVY | NDI_VIM, 0, player, "Quest updated!\n%s", vim);
    play_sound_player_only(pl, SOUND_LEVEL_UP, SOUND_NORMAL, 0, 0);

    return 1;
}

/* If we are here, a player has killed or invoked the kill of something.
 * Now, check the kill quest events (if there are some) and adjust the quest_trigger.
 * NOTE: Be sure you checked quests_type_kill before! */
// we have intern validate here
// but the pre_check if (pl->quests_type_kill && pl->quests_type_kill->inv) in aggro_exp_single/group
// can skip the costly check_kill_quest_event call. in most cases players kill monsters without kill quests
// jump in here for each kill would be a lot unnecessary processing
// for the rar cases, where players are on kill quest, we have 2 redundant checks
// could be also better to remove quest_containers, if they are not needed, but atm logic is to unclean to do this
// insert_ob_in_ob always insert new objects (also system) at start of list
// spreading quest containers between an inv full of player would be not nice
// also best would be to have split of inv and system_inv, but this would be an intense operation need also handling sa logics

// we are called from aggro_exp_single or aggro_exp_group with safe objects
void check_kill_quest_event(object_t *player, object_t *victim)
{
    player_t *pl = CONTR(player);
    validate_add_container_quests_type_kill(pl);

    // browse quest(trigger)s
    object_t *quest_trigger, *next;
    FOREACH_OBJECT_IN_OBJECT(quest_trigger, pl->quests_type_kill, next)
    {
        // search in quest_trigger inventory for quest_info object with kill info
        object_t *tmp_info, *next2;
        FOREACH_OBJECT_IN_OBJECT(tmp_info, quest_trigger, next2)
        {
            // ignore quest_update (ticket 113) or other types, we only want quest_info
            if (tmp_info->type != TYPE_QUEST_INFO) continue;

            if ((!tmp_info->race || tmp_info->race == victim->arch->name) &&
                (!tmp_info->name || tmp_info->name == tmp_info->arch->name || tmp_info->name == victim->name) &&
                (!tmp_info->title || tmp_info->title == victim->title) &&
                (!tmp_info->slaying || tmp_info->slaying == victim->race) &&
                (!tmp_info->weight_limit || tmp_info->weight_limit <= victim->level))
            {

                // last_grace = 0 is 100% chance, last_grace > 0 is success when we roll a 0 in range 0 - last_grace
                if (tmp_info->last_grace > 1 && (RANDOM() % tmp_info->last_grace))
                    continue; /* good kill, bad luck, no item */

                /* ok, we have a hit... now lets check what we have - kill or kill item */
                if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_KILLITEM)
                {
                    uint32 nrof;

                    /* Its real: give the item inside the quest_info the player */
                    if (!tmp_info->inv)
                    {
                        LOG(llevBug,"BUG: check_kill_quest_event:: tmp_info has no inventory item (quest %s)\n",
                                STRING_OBJ_NAME(quest_trigger));
                        continue;
                    }
                    else
                    {
                        object_t *newob;

                        /* don't give out more as needed items */
                        nrof = get_nrof_quest_item(player, tmp_info->inv->arch->name, tmp_info->inv->name, tmp_info->inv->title);
                        if (nrof++ >= (tmp_info->inv->nrof ? tmp_info->inv->nrof : 1))
                            continue;

                        /* create a clone and put it in player inventory */
                        newob = get_object();
                        copy_object(tmp_info->inv, newob);
                        newob->nrof = newob->arch->clone.nrof; /* IMPORTANT: the quest item nrof is used as nrof we need! */
                        (void)insert_ob_in_ob(newob, player);
                    }

                    if (nrof > tmp_info->inv->nrof)
                    {
                        nrof = tmp_info->inv->nrof;
                        if (nrof)
                            nrof = 1;
                    }

                    char buf[MEDIUM_BUF];
                    sprintf(buf, "Quest %s\n%s: %d/%d",
                        STRING_OBJ_NAME(quest_trigger),
                        query_name(tmp_info->inv, NULL, ARTICLE_NONE, 0), nrof,
                        (tmp_info->inv->nrof) ? tmp_info->inv->nrof : 1);
                    update_quest(quest_trigger, SUBTYPE_QUEST_UPDATE_KILLITEM, tmp_info, NULL, buf);
                }
                else if (tmp_info->level < tmp_info->last_sp) // SUBTYPE_QUEST_TRIGGER_KILL
                {
                    char buf[MEDIUM_BUF];
                    sprintf(buf, "Quest %s\n%s: %d/%d",
                            STRING_OBJ_NAME(quest_trigger), query_name(victim, NULL, ARTICLE_NONE, 0),
                            ++tmp_info->level, tmp_info->last_sp);
                    update_quest(quest_trigger, SUBTYPE_QUEST_UPDATE_KILL, tmp_info, NULL, buf);
                }
            }
        }
    }
}

/* recursive check the (legal, non hidden with containers) inventory for nrof of an item */
uint32 get_nrof_quest_item(const object_t *where, const char *arch_name, const char *name, const char *title)
{
    object_t *tmp, *next;
    uint32 nrof = 0;

    FOREACH_OBJECT_IN_OBJECT(tmp, where, next)
    {
        if (QUERY_FLAG(tmp, FLAG_SYS_OBJECT)) // skip system items
            continue;
        if (tmp->arch->name == arch_name && tmp->name == name && tmp->title == title)
            nrof += tmp->nrof ? tmp->nrof : 1;
        if (tmp->type == CONTAINER)
            nrof += get_nrof_quest_item(tmp, arch_name, name, title);
    }

    return nrof;
}

// find a quest by name
// returns quest(trigger) or NULL
object_t *quest_find_name(const object_t *player, const char *name)
{
    player_t *pl = CONTR(player);
    object_t *tmp, *next;
    shstr_t  *namehash = shstr_find(name); // look if we have a matching shared string for this name

    if (namehash == NULL)
        return NULL;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_normal, next)
        if (tmp->name == namehash)
            return tmp;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_kill, next)
        if (tmp->name == namehash)
            return tmp;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_done, next)
        if (tmp->name == namehash)
            return tmp;

    return NULL;
}

/* count all open (pending) quests */
// called from GameObject_AddQuest
int quest_count_pending(const object_t *player)
{
    player_t *pl = CONTR(player);

    int count = 0;
    object_t *tmp, *next;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_normal, next)
        count++;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_kill, next)
        count++;

    return count;
}

// *** functions to handle the client quest interface
// cmd : quest list, show quest, delete/skip quest
// builds interface string, calls gui_npc

/* send quest list for player op */
// this should be a player quest list, not a dev debug output
// it's irritating for players, they want the quest name and the status, perhaps a kill count to fast see their progress
// showing a (1) without players telling, its meaned for the quest requirement level is confusing
// also it looks ugly like -> Lost Booze (1)
// so at least don't print level 1 required, when 90%+ are defined as level 1
// also when its combined with the skill_group its additionally space and we want put all this in a link
// we better save space for long quest names
// we can show more detail like level required and skill required in show quest
// but players are not allowed to start quests outside their requirements
// makes no sense to show them later the requirements, when they were wondering before, why they couldn't start quest
// a good npc, quest dialog is handling this like "you need level x (main or in skillgroup y) to start this quest"
// also most of our quests are level 1 req and players reading "lvl 1 requested" for their late game quests will be probably amused

// it took me some time to find out what blind mechanic is
// this flag is set when a quest got an update and till players looked in this quest details closer
// so + means unread update

// if (tmp->last_eat > 0 && tmp->stats.food > -1)
//     sprintf(tmp_buf, ", %d", (tmp->last_eat - tmp->stats.food + 1));
// it's in relation to repeatable quests, but using a simple count logic
// this is practically not useably, repeatable quests need a timer or a cooldown
// like daily, weekly quest, but not like "you can do this quest 5 times"

// this here is really enough output for the limited space of a link
// questlink example
// lost booze
// + lost booze
// + lost booze (complete)
// lost booze (complete)
// also the (complete) is using 11 chars and when it's also unreaded updated, we have 13 chars.
// we could need this space for long quest names

static char *skill_group_name[] = {
    "", "agility ", "personality ", "mental ", "physical ", "magic ", "wisdom ", "", ""
};

void send_quest_list(player_t *pl)
{
    object_t *tmp, *next;
    int count = 0;
    char buf[HUGE_BUF];
    char *pos = buf; // position to write next text in buffer
    int val; // how many chars sprintf has written (-1 error, we ignore here)

    val = sprintf(pos, "<hf=\"st_003\"t=\"Quest list\"><at=\"Close\">");
    if (val > 0) pos += val;

    // count is used to count the quests and also as index to build show syntax "s%d" (s1, s2, s3, ...)
    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_normal, next)
    {
        count++;
        // char tmp_buf[8];

        if (tmp->item_skill > sizeof(skill_group_name) / sizeof(*skill_group_name))
        {
            LOG(llevBug, "BUG: quest item with invalid item_skill (%d): %s\n", tmp->item_skill, STRING_OBJ_NAME(tmp));
            tmp->item_skill = 0;
        }

        // todo why we check for tmp->last_eat > 0, we check this nowhere else in quest.c?
        // tmp->last_eat == 0 means, this quest can be done once, to define a quest, as "can be done never" makes no sense
        // to terminate finished quests, we have tmp->stats.food == -1

        /*if (tmp->last_eat > 0 && tmp->stats.food > -1)
            sprintf(tmp_buf, ", %d", (tmp->last_eat - tmp->stats.food + 1));
        else
            *tmp_buf = '\0';*/

        /*sprintf(strchr(buf, '\0'), "<lt=\"%s%s%s (%s%d)%s\"c=\"s%d\">",
                (QUERY_FLAG(tmp, FLAG_BLIND)) ? "+ " : "",
                STRING_SAFE(tmp->name), tmp_buf,
                skill_group_name[tmp->item_skill], tmp->item_level,
                (quest_get_active_status(pl, tmp) == QSTAT_SOLVED) ? " (complete)" : "",
                ++count);*/

        val = sprintf(pos, "<lt=\"%s%s%s\"c=\"s%d\">",
               (QUERY_FLAG(tmp, FLAG_BLIND)) ? "+ " : "",
                STRING_SAFE(tmp->name),
                (quest_get_active_status(pl, tmp) == QSTAT_SOLVED) ? " (complete)" : "",
                count);
        if (val > 0) pos += val;
    }

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_kill, next)
    {
        count++;
        // char tmp_buf[8];

        if (tmp->item_skill > sizeof(skill_group_name) / sizeof(*skill_group_name))
        {
            LOG(llevBug, "BUG: quest item with invalid item_skill (%d): %s\n", tmp->item_skill, STRING_OBJ_NAME(tmp));
            tmp->item_skill = 0;
        }

        /*if (tmp->last_eat > 0 && tmp->stats.food > -1)
            sprintf(tmp_buf, ", %d", (tmp->last_eat - tmp->stats.food + 1));
        else
            *tmp_buf = '\0';*/

        /*sprintf(strchr(buf, '\0'), "<lt=\"%s%s%s (%s%d)%s\"c=\"s%d\">",
                (QUERY_FLAG(tmp, FLAG_BLIND)) ? "+ " : "",
                STRING_SAFE(tmp->name), tmp_buf,
                skill_group_name[tmp->item_skill], tmp->item_level,
                (quest_get_active_status(pl, tmp) == QSTAT_SOLVED) ? " (complete)" : "",
                ++count);*/

        sprintf(strchr(buf, '\0'), "<lt=\"%s%s%s\"c=\"s%d\">",
            (QUERY_FLAG(tmp, FLAG_BLIND)) ? "+ " : "",
            STRING_SAFE(tmp->name),
            (quest_get_active_status(pl, tmp) == QSTAT_SOLVED) ? " (complete)" : "",
            count);
    }

    sprintf(strchr(buf, '\0'), "<mt=\"Quests: %d/%d\"b=\"%s\">",
            count, QUESTS_PENDING_MAX,
            (count) ? "Choose for details:" : "You have no open quests.");

    gui_npc(pl->ob, GUI_NPC_MODE_QUEST, buf);
}

/* helper function for quest_list_command - returns a quest object which is #x of the players quests */
// cmd is only used for debug output
static inline object_t *find_quest_nr(player_t *pl, int tag, char *cmd)
{
    object_t *tmp, *next;
    int count = 0;

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_normal, next)
    {
        if (tag == ++count)
            return tmp;
    }

    FOREACH_OBJECT_IN_OBJECT(tmp, pl->quests_type_kill, next)
    {
        if (tag == ++count)
            return tmp;
    }

    LOG(llevNoLog, "QLIST-CMD: unknown quest tag from player %s: %s\n", STRING_OBJ_NAME(pl->ob), cmd);
    return NULL;
}

// called from cs_cmd_talk command.c, pl and pl->ob validation is done there
// cmd is 1 command char + integer behind to identify the quest(trigger) by its position/count
// 'd' delete request
// 'x' confirmed skip
// 's' show quest
// no leading d,x,s goes in default questlist view
void quest_list_command(player_t *pl, char *cmd)
{
    object_t *player = pl->ob;
    object_t *quest_trigger, *tmp, *next;

// delete request
    if (*cmd == 'd') /* player ask for deleting a quest */
    {
        int nr = atoi(cmd + 1);

        if ((quest_trigger = find_quest_nr(pl, nr, cmd)))
        {
            char buf[HUGE_BUF];
            // client string for the skip quest confirmation option
            sprintf(buf, "%s<mt=\"Skip quest?\"b=\"If you skip a quest, it will be removed from your quest list.\n\n"\
                         "The quest will still be available, should you wish to try again, but you will need to return to the NPC who offers it.\n\n"\
                         "Do you want to skip this quest?\"><at=\"Confirm\"c=\"x%d\"><dt=\"Don't skip\"c=\"l\">",
                    (quest_trigger->msg) ? quest_trigger->msg : "", nr);
            gui_npc(player, GUI_NPC_MODE_QUEST, buf);
        }
    }
// skip quest
    else if (*cmd == 'x') /* player has confirmed to skip a quest */
    {
        int nr = atoi(cmd + 1);

        if ((quest_trigger = find_quest_nr(pl, nr, cmd)))
        {
            // note, we don't remove any quest_items/kill_quest_items from player inventory
            ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "Quest '%s' removed from quest list!", quest_trigger->name); // todo no NULL check
            remove_ob(quest_trigger);
            send_quest_list(pl);
        }
    }
// show quest
    else if(*cmd == 's') /* show a quest */
    {
        int nr = atoi(cmd + 1);

        if ((quest_trigger = find_quest_nr(pl, nr, cmd)))
        {
            char buf[HUGE_BUF];
            char *pos = buf; // position to write next text in buffer
            int val; // how many chars sprintf has written (-1 error, we ignore here)

// button at = "List quest" "1" , button dt = "Skip quest" "d%d", body title mt = quest name or "Quest details"
            val = sprintf(buf, "%s<at=\"List quests\"c=\"l\"><dt=\"Skip quest\"c=\"d%d\"><mt=\"%s\"",
                          (quest_trigger->msg) ? quest_trigger->msg : "",
                          nr,
                          (quest_trigger->name) ? quest_trigger->name : "Quest details");
             if (val > 0) pos += val;

            /* now create the status block lines */
// quest item
            if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_ITEM)
            {
                uint32 c;

                val = sprintf(pos, "b=\"|Quest status:| %s\n",
                              (quest_get_active_status(pl, quest_trigger) == QSTAT_SOLVED) ?
                              "|Complete!|" : "Incomplete");
                if (val > 0) pos += val;

                FOREACH_OBJECT_IN_OBJECT(tmp, quest_trigger, next)
                {
                    if (tmp->type == TYPE_QUEST_UPDATE)
                        continue;

                    if ((c = get_nrof_quest_item(player, tmp->arch->name, tmp->name, tmp->title)) < tmp->nrof)
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~",
                                      STRING_SAFE(tmp->name), c, tmp->nrof);
                    }
                    else
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~ (|complete|)",
                                      STRING_SAFE(tmp->name), c, tmp->nrof);
                    }
                    if (val > 0) pos += val;
                }
            }
// kill
            else if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_KILL)
            {
                val = sprintf(pos, "b=\"|Quest status:| %s\n",
                              (quest_get_active_status(pl, quest_trigger) == QSTAT_SOLVED) ?
                              "|Complete!|" : "Incomplete");
                if (val > 0) pos += val;

                FOREACH_OBJECT_IN_OBJECT(tmp, quest_trigger, next)
                {
                    if (tmp->type == TYPE_QUEST_UPDATE)
                        continue;

                    if (tmp->last_sp > tmp->level) /* not done */
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~",
                                      STRING_SAFE(tmp->name), tmp->level, tmp->last_sp);
                    }
                    else
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~ (|complete|)",
                                      STRING_SAFE(tmp->name), tmp->level, tmp->last_sp);
                    }
                    if (val > 0) pos += val;
                }
            }
// kill item
            else if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_KILLITEM)
            {
                uint32 c;

                val = sprintf(pos, "b=\"|Quest status:| %s\n",
                              (quest_get_active_status(pl, quest_trigger) == QSTAT_SOLVED) ?
                              "|Complete!|" : "Incomplete");
                if (val > 0) pos += val;

                FOREACH_OBJECT_IN_OBJECT(tmp, quest_trigger, next)
                {
                    if (tmp->type == TYPE_QUEST_UPDATE)
                        continue;

                    if (tmp->inv == NULL)
                        continue;

                    if ((c = get_nrof_quest_item(player, tmp->inv->arch->name, tmp->inv->name, tmp->inv->title)) < tmp->inv->nrof)
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~",
                                      STRING_SAFE(tmp->inv->name), c, tmp->inv->nrof);
                    }
                    else
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~ (|complete|)",
                                      STRING_SAFE(tmp->inv->name), c, tmp->inv->nrof);
                    }
                    if (val > 0) pos += val;
                }
            }
// normal
            else /* normal */
            {
                val = sprintf(pos, "b=\"|Quest status:| %s",
                              (quest_get_active_status(pl, quest_trigger) == QSTAT_SOLVED) ?
                              "|Complete!|" : "Incomplete");
                if (val > 0) pos += val;
            }

// add info's from inside quest objects

            val = sprintf(pos, "\n\">");
            if (val > 0) pos += val;

            object_t *ob;
            FOREACH_OBJECT_IN_OBJECT(ob, quest_trigger, next)
            {
                if (ob->type != TYPE_QUEST_UPDATE)
                    continue;

                /* For various reasons we don't want too big an interface
                 * string. Generally about 2000 characters is a nice limit. */
                if (pos - buf > 2000)
                {
                    val = sprintf(pos, "<ut=\"...\"b=\"Older updates not shown\">");
                    if (val > 0) pos += val;
                    break;
                }

                /* Pre-r7336 the timestamp was held in ->title (as a shstr).
                 * Now it is in custom_attrset (as a normal string) but we must
                 * allow for old-style updates too. */

                // so long ->custom_attrset is targeting extern error char* array for ALL same quest_objects,
                // where this buffer is also used by dumb_object and updated when server outputs time in player status text
                // I deactivate this -> see also update_quest

                // this goes also on "NULL" when players login for example
                // I replaced a possible "NULL" output with "Status"
                /*val = sprintf(pos, "<ut=\"%s\"b=\"%s\">",
                              (!ob->custom_attrset) ? (ob->title?ob->title:"Status") : (char *)ob->custom_attrset,
                              ob->msg);
                if (val > 0) pos += val;*/
            }

            // the > 2000 could theoretically still overflow if a quest description is 2k+ long
            if (pos - buf > HUGE_BUF)
                LOG(llevError, "ERROR: quest_list_command(): buffer overflow %s\n", STRING_OBJ_NAME(quest_trigger));

            gui_npc(player, GUI_NPC_MODE_QUEST, buf);
            CLEAR_FLAG(quest_trigger, FLAG_BLIND);
        }
        // else
        // find_quest_nr handles debug output, when quest_nr has no match
    }
// list quest
    else /* list quests */
    {
        send_quest_list(pl);
    }
}

// *** client printing order

// hf title bar icon
// t title bar text

// mt body title text
// b  body main text

// description (stored in quest msg)

// ut is showed under description area

// at left button (accept?)
// dt right button(decline?)

// *** sending interface string to client
// description can be added at first place in string

// *** building with sprintf we need common sprintf syntax like
// \" is "
// \n is line break
// %s %d

// *** syntax for interface string client should build gui interface with

// <...> block
// some definitions can be(must?) inside one block
// <mt=\"...\"b=\"...\">
// <at=\"...\"c=\"...\">
// <dt=\"...\"c=\"...\">

// there is more syntax logic in lua interface builder