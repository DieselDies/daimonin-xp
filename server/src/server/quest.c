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
// QUEST SYSTEM DATA STRUCTURE OVERVIEW (2025/2026)
// =================================================================================

// --- 1. PLAYER OBJECT MAPPING --------------------------------------------------
// object_t *player:        living player object
// player_t *pl:            custom attribute set (custom_attrset) holding additionally player data for client and server
// pl->ob:                  pointer from pl to player
// player->custom_attrset:  pointer from player to pl
// CONTR(object_t *):       macro used to get the player_t* structure from the player object
//                          (CONTR is preferred convention over direct custom_attrset access)

// --- 2. QUEST TRIGGER (The Quest) -----------------------------------------------
// 'quest_trigger' object (TYPE_QUEST_TRIGGER 129) is the trigger and the parent container for a quest
// SUBTYPE_QUEST_TRIGGER_NORMAL   0
// SUBTYPE_QUEST_TRIGGER_KILL     1
// SUBTYPE_QUEST_TRIGGER_KILLITEM 2
// SUBTYPE_QUEST_TRIGGER_ITEM     3
// additionally it can also be a trigger in a chest or monster to trigger NORMAL and ITEM quests
// KILL and KILLITEM exclusively trigger when killing monsters

// Repeatability Logic:
// stats.food "repeat counter"
// each time a quest is finished stats.food is decreased by one
// if stats.food reaches -1 quest is no more repeatable
// last_eat : max number quest can be repeated, 0 = quest can be done once
// so in most cases, when quest should be done only once, stats.food and last.eat are initial 0

// ->last_heal: actuell step on quest(trigger) or step to trigger on map(trigger)
// ->state: total quest step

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
// ->race (race)
// ->name (if name is same then arch name, then this is interpreted like no name as criteria)
// ->title
// ->slaying (arch->name())
// ->level

// =================================================================================
// QUEST SYSTEM REENGINEERING  (2026)
// =================================================================================
// speed up loops in generally
// search quest items in player inventories only up to the required limit and search first directly in player inv before looking in player containers
// rework map quest triggers to show a clean difference between quest normal and quest items
// restrict quest normal to be only a state machine (progress via steps)
// count steps no more in ->magic, count it in ->last_heal, so trigger step and quest step both use ->last_heal
// this is also written by lua function AddQuest as start step.
// allow the map quest trigger to have quest items in
// LEGACY MODE (give all items, which are inside quest trigger)
// INV MODE (give only the items, which are inside the map trigger)
// improve logic to refill stacks (if player drop partially quest items, they can get it back by retriggering)
// quest items don't support steps anymore, so there is no stucking situation anymore possible
// adding hooks to trigger normal/item quests via script
// adding logics to cancel and finish and restart quests
// Clean the quest viewer interface builder quest message string on cancel and finish
// clean the quest_info twist, where arch_name goes in race, race in slaying, now race is race and arch_name goes in slaying
// clean the quest_info twist, where kill count goes in weight_limit and target level goes in level
// this also allows now more than 127 kills on kill quests
// Note: When rolling out this change, players with open kill quests, need to restart their quest.

// TODO: we need to watch the quests in pl->quest_done to not blow up player data
// this is reason I clean the msg string when putting in quest triggers there
// also we need a logic to clean out outdated yearly quests
// at some point we need to find another solution, to track finished quests, we can't put several hundred quests trigger in player inventory to flag them as done

/* counts matching quest items in player inventory */
// but only to the limit we need
// counting each time full inventories, also inside player containers is a lot of processing time
// in 99.9% players will keep the quest items directly in player inventory and mostly at early positions
// so at least when players reached the limit, the counting is speed up enormously
uint32 count_quest_items(const object_t *player, const object_t *quest_item)
{
    if (!player || !quest_item || !player->inv) return 0;

    const char *arch_name = quest_item->arch->name;
    const char *name = quest_item->name;
    const char *title = quest_item->title;
    const char *slaying = quest_item->slaying; // ID string
    int type = quest_item->type;

    uint32 count = 0;
    uint32 limit = quest_item->nrof ? quest_item->nrof : 1;  // ->nrof is uint32, so can not be negative.

    // iterate player inventory
    object_t *ob;
    for (ob = player->inv; ob; ob = ob->below)
    {
        if (ob->type == CONTAINER || QUERY_FLAG(ob, FLAG_SYS_OBJECT)) continue;

        // check if we match
        if (ob->type == type &&
            ob->arch->name == arch_name &&
            ob->name == name &&
            ob->title == title &&
            ob->slaying == slaying) // ID string
        {
            count += ob->nrof ? ob->nrof : 1;
            if (count >= limit) return limit;
        }
    }

    // iterate player inventory
    for (ob = player->inv; ob; ob = ob->below)
    {
        // look only in containers with content
        if (!ob->inv || ob->type != CONTAINER) continue;
        // normally containers in player inventories should not be invisible system objects
        // lets try skip this check
        // if (QUERY_FLAG(ob, FLAG_SYS_OBJECT)) continue;

        // iterate container in player inventory
        object_t *ob2;
        for (ob2 = ob->inv; ob2; ob2 = ob2->below)
        {
            if (QUERY_FLAG(ob2, FLAG_SYS_OBJECT)) continue;

            if (ob2->type == type &&
                ob2->arch->name == arch_name &&
                ob2->name == name &&
                ob2->title == title &&
                ob2->slaying == slaying)
            {
                count += ob2->nrof ? ob2->nrof : 1;
                if (count >= limit) return limit;
            }
        }
    }

    return count;
}

// remove quest items up to the limit we want
void remove_quest_items(object_t *player, const object_t *quest_item)
{
    if (!player || !quest_item || !player->inv) return;

    const char *arch_name = quest_item->arch->name;
    const char *name = quest_item->name;
    const char *title = quest_item->title;
    const char *slaying = quest_item->slaying; // ID string
    int type = quest_item->type;

    uint32 to_remove = quest_item->nrof ? quest_item->nrof : 1;
    object_t *ob, *next;

    for (ob = player->inv; ob; ob = next)
    {
        next = ob->below; // remember below pointer, before any decrease_ob_nr call
        if (ob->type == CONTAINER || QUERY_FLAG(ob, FLAG_SYS_OBJECT)) continue;

        // check if we match
        if (ob->type == type &&
            ob->arch->name == arch_name &&
            ob->name == name &&
            ob->title == title &&
            ob->slaying == slaying) // ID string
        {
            uint32 nrof = ob->nrof ? ob->nrof : 1;
            uint32 amount = (to_remove < nrof) ? to_remove : nrof;
            to_remove -= amount;
            decrease_ob_nr(ob, amount);
            if (to_remove <= 0) return;
        }
    }

    for (ob = player->inv; ob; ob = ob->below)
    {
        if (!ob->inv || ob->type != CONTAINER) continue;
        // normally containers in player inventories should not be invisible system objects
        // lets try skip this check
        // if (QUERY_FLAG(ob, FLAG_SYS_OBJECT)) continue;

        // iterate container in player inventory
        object_t *ob2;
        for (ob2 = ob->inv; ob2; ob2 = next)
        {
            next = ob2->below;
            if (QUERY_FLAG(ob2, FLAG_SYS_OBJECT)) continue;

            if (ob2->type == type &&
                ob2->arch->name == arch_name &&
                ob2->name == name &&
                ob2->title == title &&
                ob2->slaying == slaying)
            {
                uint32 nrof = ob2->nrof ? ob2->nrof : 1;
                uint32 amount = (to_remove < nrof) ? to_remove : nrof;
                to_remove -= amount;
                decrease_ob_nr(ob2, amount);
                if (to_remove <= 0) return;
            }
        }
    }
}

// search for one-drop quest in pl->quest_one_drop
// compare name, title, slaying(id string?) and race(arch->name)
// return matching object or NULL
static inline object_t *find_one_drop_quest_item(object_t *player, object_t *one_drop_quest_item)
{
    player_t *pl = CONTR(player);
    if (pl->quest_one_drop && pl->quest_one_drop->inv)
    {
        object_t *ob;
        for (ob = pl->quest_one_drop->inv; ob; ob = ob->below)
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

// searches only quests in pl->quests_type_normal->inv (normal and item quests)
// returns quest object or NULL
object_t *find_quests_type_normal(object_t *player, const char *quest_name)
{
    player_t *pl = CONTR(player);
    if (!pl || !pl->quests_type_normal || !pl->quests_type_normal->inv) return NULL;

    object_t *q;
    for (q = pl->quests_type_normal->inv; q; q = q->below)
    {
        if (q->name && strcmp(q->name, quest_name) == 0) return q;
    }
    return NULL;
}

// increase step of quest if next_step is matching the next logical step
// return 1 when quest is updated
int trigger_quest_step(object_t *player, object_t *quest, int next_step, const char *msg)
{
    if (!player || !quest) return 0;

    if (next_step == quest->last_heal + 1)
    {
        quest->last_heal = next_step;

        char buf[MEDIUM_BUF] = "";
        char *pos = buf;
        int val;

        val = sprintf(pos, "Quest Step %d/%d!", quest->last_heal, quest->state);
        if (val > 0) pos += val;

        if (quest->last_heal >= quest->state)
        {
            val = sprintf(pos, "\nQuest completed!");
            if (val > 0) pos += val;
        }

        if (pos - buf > MEDIUM_BUF)
            LOG(llevError, "ERROR: process_quest_trigger(): buffer overflow %s\n", STRING_OBJ_NAME(quest));

        if (msg && *msg)
            ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "%s", msg);

        update_quest(quest, SUBTYPE_QUEST_UPDATE_ARBITRARY, NULL, buf);

        return 1;
    }
    return 0;
}

// give players all quest items he miss
// skip TYPE_QUEST_UPDATE objects
// return 1 when quest is updated
int trigger_quest_item_all(object_t *player, object_t *quest, const char *msg)
{
    if (!player || !quest) return 0;

    char buf[MEDIUM_BUF] = "";
    char *pos = buf;
    int val;
    int updated = 0;
    object_t *ob;
    for (ob = quest->inv; ob; ob = ob->below)
    {
        if (ob->type == TYPE_QUEST_UPDATE) continue;

        uint32 current = count_quest_items(player, ob);
        uint32 target = ob->nrof ? ob->nrof : 1;

        if (current < target)
        {
            uint32 missing = target - current;
            object_t *new_item = get_object();
            copy_object(ob, new_item);
            new_item->nrof = missing;
            THING_IDENTIFY(new_item);
            insert_ob_in_ob(new_item, player);

            if (updated)
            {
                *pos = '\n';
                pos++;
            }

            val = sprintf(pos, "You found %d missing %s", missing, query_name(new_item, player, ARTICLE_NONE, 0));
            if (val > 0) pos += val;

            updated = 1;
        }
    }

    if (updated)
    {
        val = sprintf(pos, "\nQuest completed!");
        if (val > 0) pos += val;

        if (pos - buf > MEDIUM_BUF)
            LOG(llevError, "ERROR: process_quest_trigger(): buffer overflow %s\n", STRING_OBJ_NAME(quest));

        if (msg && *msg)
            ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "%s", msg);

        update_quest(quest, SUBTYPE_QUEST_UPDATE_ARBITRARY, NULL, buf);
    }

    return updated;
}

// give player all quest items linked in a list
// skip TYPE_QUEST_UPDATE objects
// return 1 when quest is updated
int trigger_quest_item_specific(object_t *player, object_t *quest, object_t *list_to_match, const char *msg)
{
    if (!player || !quest || !list_to_match) return 0;

    char buf[MEDIUM_BUF] = "";
    char *pos = buf;
    int val;
    int updated = 0;

    object_t *ob;
    for (ob = list_to_match; ob; ob = ob->below)
    {
        // validate first if this item in map trigger matches an item in player quest trigger
        object_t *quest_template = NULL;
        object_t *ob2;
        for (ob2 = quest->inv; ob2; ob2 = ob2->below)
        {
            if (ob2->type == TYPE_QUEST_UPDATE) continue;

            if (ob->type == ob2->type &&
                ob->arch->name == ob2->arch->name &&
                ob->name == ob2->name &&
                ob->title == ob2->title &&
                ob->slaying == ob2->slaying)
            {
                quest_template = ob2;
                break;
            }
        }

        if (!quest_template)
        {
            LOG(llevInfo, "WARNING: process_quest_trigger(): Map trigger item %s not defined in quest %s\n", STRING_OBJ_NAME(ob), STRING_OBJ_NAME(quest));
            continue; // skip this item
        }

        uint32 quest_goal = quest_template->nrof ? quest_template->nrof : 1;
        uint32 trigger_amount = ob->nrof ? ob->nrof : 1;
        uint32 current_count = count_quest_items(player, quest_template);

        if (current_count < quest_goal)
        {
            uint32 max = quest_goal - current_count;
            uint32 nrof = (trigger_amount > max) ? max : trigger_amount;
            object_t *player_item = get_object();
            copy_object(quest_template, player_item);
            player_item->nrof = nrof;
            THING_IDENTIFY(player_item);
            insert_ob_in_ob(player_item, player);

            if (updated)
            {
                *pos = '\n';
                pos++;
            }

            val = sprintf(pos, "You found %d missing %s", nrof, query_name(player_item, player, ARTICLE_NONE, 0));
            if (val > 0) pos += val;

            updated = 1;
        }
    }

    if (updated)
    {
        int complete = 1;
        // find out if we have all items, iterate the quest inventory
        for (ob = quest->inv; ob; ob = ob->below)
        {
            if (ob->type == TYPE_QUEST_UPDATE) continue;

            if (count_quest_items(player, ob) < (ob->nrof ? ob->nrof : 1))
            {
                complete = 0;
                break;
            }
        }

        if (complete)
        {
            val = sprintf(pos, "\nQuest completed!");
            if (val > 0) pos += val;
        }

        if (pos - buf > MEDIUM_BUF)
            LOG(llevError, "ERROR: process_quest_trigger(): buffer overflow %s\n", STRING_OBJ_NAME(quest));

        if (msg && *msg)
            ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "%s", msg);

        update_quest(quest, SUBTYPE_QUEST_UPDATE_ARBITRARY, NULL, buf);

    }
    return updated;
}

// player is player triggering the trigger, trigger is a map trigger in an opened chest or a killed npc
// function handles:
// 1. trigger one drop quest items
// 2. trigger one drop (no drop) inventory items(keys)
// 3. trigger step based SUBTYPE_QUEST_TRIGGER_NORMAL quests
// 4. trigger item based SUBTYPE_QUEST_TRIGGER_ITEM quests
void process_quest_trigger(object_t *player, object_t *trigger)
{
    // we have 3 calls we can trust, 1 from container_link() and 2 from KillMonster()
    // all 3 sending a pl->ob, so no need for a sanity check here
    // if (player == NULL || player->type != PLAYER) return;
    player_t *pl = CONTR(player);

    // if the trigger is flagged one drop, its a quest_one_drop mechanic or a key "one drop"/no drop mechanic
    if (QUERY_FLAG(trigger, FLAG_ONE_DROP))
    {
        if (trigger->inv == NULL) return; // nothing in we can give

        // check against skill group or player level
        if (trigger->item_skill > 0)
        {
            // level check against skill group
            if (trigger->item_level > pl->skillgroup_ptr[trigger->item_skill - 1]->level)
               return;
        }
        else
        {
            // level check against player level (including drain effects)
            if (trigger->item_level > player->level)
                return;
        }

        // last_grace = 0 is 100% chance, last_grace > 0 is success when we roll a 0 in range 0 - last_grace
        if (trigger->last_grace > 0 &&
            (RANDOM() % (1 + trigger->last_grace)) != 0)
            return;

        // process the objects in this trigger
        object_t *ob;
        for (ob = trigger->inv; ob; ob = ob->below)
        {
            if (QUERY_FLAG(ob, FLAG_ONE_DROP))
            {
                // QUEST ONE-DROP LOGIC
                // These items are logged with a copy in pl->quest_one_drop.
                // Once acquired, the player can not get them again from this trigger type.
                // Except an admin is deleting the logged item in pl->quest_one_drop

                if (find_one_drop_quest_item(player, ob))
                    continue;

                // add a copy (lock entry) in pl->quest_one_drop, so this item don't drop anymore
                // Log the drop in the player's permanent "acquired" list
                // todo this could be optimized, we have redundancy with add_one_drop_quest_item
                /* marks one drop quest items */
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

                // give item to player
                object_t *player_item = get_object();
                copy_object(ob, player_item);
                THING_IDENTIFY(player_item);
                (void)insert_ob_in_ob(player_item, player);
                (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_onedrop,
                    NULL, player, player_item, NULL, NULL, 0, 0);
            }
            else
            {
                // REPEATABLE / RECOVERY LOGIC (e.g. Keys)
                // If the item is not a permanent One-Drop, we check the current inventory.
                // If the player already has the required amount, we don't drop more.
                // Note: This prevents spamming, but allows 'refilling' if items are lost/dropped.
                // so better use this ONLY on no drop objects or players can get ENDLESS items from this trigger

                // REPEATABLE / RECOVERY LOGIC (e.g. Keys or specific Quest Items)
                uint32 current_count = count_quest_items(player, ob);
                uint32 target_count = ob->nrof ? ob->nrof : 1;

                if (current_count >= target_count)
                    continue;
                object_t *player_item = get_object();
                copy_object(ob, player_item);
                player_item->nrof = target_count - current_count; // adjust nrof
                THING_IDENTIFY(player_item);
                (void)insert_ob_in_ob(player_item, player);
                (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_onedrop,
                    NULL, player, player_item, NULL, NULL, 0, 0);
            }
        }
    }
    else // if (!QUERY_FLAG(quest_trigger, FLAG_ONE_DROP))
    {
        // search for the quest(trigger) in pl->quests_type_normal container,
        if (pl->quests_type_normal && pl->quests_type_normal->inv)
        {
            object_t *quest = find_quests_type_normal(player, trigger->name);
            if (!quest) return;

            // step/state based trigger for normal quest
            if (quest->subtype == SUBTYPE_QUEST_TRIGGER_NORMAL)
            {
                trigger_quest_step(player, quest, trigger->last_heal, trigger->msg);
                return;
            }
            // item based trigger for item quest
            else if (quest->subtype == SUBTYPE_QUEST_TRIGGER_ITEM)
            {
                if (trigger->inv) // INV MODE: The trigger has quest items in, we only give these items.
                {
                    trigger_quest_item_specific(player, quest, trigger->inv, trigger->msg);
                }
                else // LEGACY MODE: The trigger is empty, we use the template-inventory of the quest and give all.
                {
                    trigger_quest_item_all(player, quest, trigger->msg);
                }
            }
        }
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
    // call from quest.c and GameObject_AddQuest is valid player
    // both calls also sending quest_trigger->type TYPE_QUEST_TRIGGER
    // but better check the type here again to not insert a invalid object type in player data
    if (quest_trigger->type != TYPE_QUEST_TRIGGER)
    {
        LOG(llevBug, "BUG:: %s/add_quest_trigger(): quest_trigger (%s[%d]) is not a type quest_trigger!\n",
            __FILE__, STRING_OBJ_NAME(quest_trigger), TAG(quest_trigger));
        return;
    }

    player_t *pl = CONTR(player);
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

/*
 * Removes active quest items and kill-items from the player's inventory
 * based on the templates stored within the quest_trigger.
 * but only up to the amount quest item template defines
 * @param pl The player whose inventory should be cleaned.
 * @param quest_trigger The trigger containing the quest item templates.
 */
static void remove_player_quest_items(player_t *pl, object_t *quest_trigger)
{
    if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_ITEM)
    {
        object_t *ob, *next;
        // Iterate through the trigger's inventory to find quest item templates
        for (ob = quest_trigger->inv; ob != NULL; ob = next)
        {
            next = ob->below; // Safe-pointer: remove_quest_items might modify the chain
            if (ob->type != TYPE_QUEST_UPDATE)
                remove_quest_items(pl->ob, ob); // Iterate through the player's inventory to remove matching quest items
        }
    }
    else if (quest_trigger->subtype == SUBTYPE_QUEST_TRIGGER_KILLITEM)
    {
        object_t *target, *t_next;
        for (target = quest_trigger->inv; target != NULL; target = t_next)
        {
            t_next = target->below;
            if (target->type == TYPE_QUEST_INFO)
            {
                object_t *ob, *o_next;
                for (ob = target->inv; ob != NULL; ob = o_next)
                {
                    o_next = ob->below;
                    remove_quest_items(pl->ob, ob);
                }
            }
        }
    }
}

/*
 * Cancels an active quest for a player.
 * For first-time quests, the trigger is removed and marked for garbage collection.
 * For repeatable quests, the trigger is moved back to the archive (quests_done)
 * to preserve the repeat counter and completion history.
 * @param pl The player cancelling the quest.
 * @param quest_trigger The quest trigger object from the player's active quest list.
 * pl and quest_trigger MUST be valid and non-NULL.
 * Validation must be handled by callers, e.g. quest_list_command, GameObject_CancelQuest()
 */
void cancel_quest(player_t *pl, object_t *quest_trigger)
{
    // Remove all related quest-items and kill-items from player's inventory
    remove_player_quest_items(pl, quest_trigger);

    // Remove quest from active container (normal/kill folders) */
    remove_ob(quest_trigger);

    // Clean trigger's internal template inventory
    remove_ob_inv(quest_trigger);

    // Clean the quest viewer interface builder quest message string
    if (quest_trigger->msg)
    {
        SHSTR_FREE(quest_trigger->msg);
    }

    // Decide where to move the trigger based on its repeat status
    if (quest_trigger->stats.food < quest_trigger->last_eat)
    {
        // Repeatable quest: preserve the object by moving it to the archive
        validate_add_container_quests_done(pl);

        insert_ob_in_ob(quest_trigger, pl->quests_done);
        LOG(llevDebug, "Quest '%s' (Repeatable) for player '%s' cancelled: archived in quests_done.\n",
            STRING_OBJ_NAME(quest_trigger), STRING_OBJ_NAME(pl->ob));
    }
    else
    {
        // First-time quest: object is no longer needed and will be cleaned up by GC
        LOG(llevDebug, "Quest '%s' (First-time) for player '%s' cancelled: marked for removal.\n",
            STRING_OBJ_NAME(quest_trigger), STRING_OBJ_NAME(pl->ob));
    }
}

/* Finishes an active quest for a player.
 * Decreases the quest status (food - 1) and moves the trigger to the archive.
 * @param pl The player finishing the quest.
 * @param quest_trigger The quest trigger object from the player's active quest list.
 * pl and quest_trigger MUST be valid and non-NULL.
 * Validation must be handled by callers, e.g. GameObject_FinishQuest()
 * @return 1 on success (status changed), 0 if quest was already finished or invalid.
 */
int finish_quest(player_t *pl, object_t *quest_trigger)
{
    sint32 food = quest_trigger->stats.food;

    // Validation & Capping
    if (food > quest_trigger->last_eat)
    {
        LOG(llevDebug, "finish_quest() - Invalid status %d > max %d for quest '%s' (player '%s'). Capping.\n",
            food, quest_trigger->last_eat, STRING_OBJ_NAME(quest_trigger), STRING_OBJ_NAME(pl->ob));
        food = quest_trigger->last_eat;
    }

    // Already finished or corrupted negative values
    if (food <= -1)
    {
        LOG(llevDebug, "finish_quest() - Quest '%s' for player '%s' already finished or invalid (%d). Skipping.\n",
            STRING_OBJ_NAME(quest_trigger), STRING_OBJ_NAME(pl->ob), food);
        return 0;
    }

    // Status update
    quest_trigger->stats.food = food - 1;

    // Clean quest items on finish call
    remove_player_quest_items(pl, quest_trigger);

    // Clean trigger's internal template inventory
    remove_ob_inv(quest_trigger);

    // Clean the quest viewer interface builder quest message string
    if (quest_trigger->msg)
    {
        SHSTR_FREE(quest_trigger->msg);
    }

    // Move to archive if not already there
    if (quest_trigger->env != pl->quests_done)
    {
        remove_ob(quest_trigger);
        validate_add_container_quests_done(pl);
        insert_ob_in_ob(quest_trigger, pl->quests_done);
    }

    LOG(llevDebug, "Quest '%s' for player '%s' FINISHED: moved to archive.\n",
        STRING_OBJ_NAME(quest_trigger), STRING_OBJ_NAME(pl->ob));

    return 1;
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

/*
 * Updates the status of a quest and moves the trigger between containers.
 * @param quest_trigger The quest object being updated.
 * @param quest_status  The new repeat count (-1 for final completion).
 * @param quest_type    The quest subtype (normal, item, kill, etc.).
 */
// this is still used by the "old" wrappers (quest manager/builder)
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

    // stats.food represents the remaining repeats. Clamp(adjust) to range [-1, last_eat]
    quest_trigger->stats.food = CLAMP(quest_status, -1, quest_trigger->last_eat);

    // If food < last_eat, the quest has been finished at least once or is no longer repeatable
    if (quest_trigger->stats.food < quest_trigger->last_eat)
    {
        // Clean up active quest items from player inventory
        remove_player_quest_items(pl, quest_trigger);
        // Clear the trigger's internal template inventory
        remove_ob_inv(quest_trigger);

        // Clean the quest viewer interface builder quest message string
        if (quest_trigger->msg)
        {
            SHSTR_FREE(quest_trigger->msg);
        }

        // Move trigger to the 'completed' folder and trigger the plugin event
        insert_ob_in_ob(quest_trigger, pl->quests_done);
        (void)plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_quest,
            NULL, player, quest_trigger, NULL, NULL, 0, 0);
    }
    else
    {
        // food == last_eat: First-time activation, move to active quest folders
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

/**
 * quest_get_active_status: Central logic to determine QSTAT_SOLVED.
 * * - SUBTYPE_QUEST_TRIGGER_NORMAL: State-machine based.
 * Condition: (current_step >= total_steps).
 * * - SUBTYPE_QUEST_TRIGGER_ITEM: Inventory based.
 * Condition: Player must carry all items defined in trigger->inv.
 * * - SUBTYPE_QUEST_TRIGGER_KILLITEM: Hybrid.
 * Targets without an item are solved immediately. Targets with an item
 * require the player to have the specified amount in inventory.
 * * - SUBTYPE_QUEST_TRIGGER_KILL: Counter based.
 * Condition: target->weight_limit (current kills) >= target->last_sp (max kills).
 */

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

            if (quest_trigger->last_heal < quest_trigger->state) // current quest step < total quest step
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

                if (ob->weight_limit < ob->last_sp) // current kills < total kills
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
int update_quest(object_t *quest_trigger, uint8 quest_update_subtype, object_t *info, char *msg)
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
                tmp->level == info->level)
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
        quest_update->level = 0;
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

        quest_update->level = info->level;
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

    SHSTR_FREE_AND_ADD_STRING(quest_update->msg, msg);
    insert_ob_in_ob(quest_update, quest_trigger);

    /* Set FLAG_BLIND on quest_trigger to indicate it has an unread update. */
    SET_FLAG(quest_trigger, FLAG_BLIND);

    /* Notify player that a quest has been updated. */
    ndi(NDI_UNIQUE | NDI_NAVY | NDI_VIM, 0, player, "Quest updated!\n%s", msg);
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

            if ((!tmp_info->race || tmp_info->race == victim->race) &&
                (!tmp_info->name || tmp_info->name == tmp_info->arch->name || tmp_info->name == victim->name) &&
                (!tmp_info->title || tmp_info->title == victim->title) &&
                (!tmp_info->slaying || tmp_info->slaying == victim->arch->name) &&
                (!tmp_info->level || tmp_info->level <= victim->level))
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
                    update_quest(quest_trigger, SUBTYPE_QUEST_UPDATE_KILLITEM, tmp_info, buf);
                }
                else if (tmp_info->weight_limit < tmp_info->last_sp) // SUBTYPE_QUEST_TRIGGER_KILL
                {
                    char buf[MEDIUM_BUF];
                    sprintf(buf, "Quest %s\n%s: %d/%d",
                            STRING_OBJ_NAME(quest_trigger), query_name(victim, NULL, ARTICLE_NONE, 0),
                            ++tmp_info->weight_limit, tmp_info->last_sp);
                    update_quest(quest_trigger, SUBTYPE_QUEST_UPDATE_KILL, tmp_info, buf);
                }
            }
        }
    }
}

/* recursive check the (legal, non hidden with containers) inventory for nrof of an item */
uint32 get_nrof_quest_item(const object_t *where, const char *arch_name, const char *name, const char *title)
{
    object_t *ob;
    uint32 nrof = 0;

    if (where && where->inv)
    {
        for (ob = where->inv; ob; ob = ob->below)
        {
            if (QUERY_FLAG(ob, FLAG_SYS_OBJECT)) // skip system items
                continue;
            if (ob->arch->name == arch_name && ob->name == name && ob->title == title)
                nrof += ob->nrof ? ob->nrof : 1;
            if (ob->type == CONTAINER)
                nrof += get_nrof_quest_item(ob, arch_name, name, title);
        }
    }

    return nrof;
}

// find a quest by name
// returns quest(trigger) or NULL
object_t *quest_find_name(const object_t *player, const char *name)
{
    shstr_t *namehash = shstr_find(name); // look if we have a matching shared string for this name
    if (namehash == NULL)
        return NULL;

    player_t *pl = CONTR(player);
    object_t *ob;

    if (pl->quests_type_normal && pl->quests_type_normal->inv)
    {
        for (ob = pl->quests_type_normal->inv; ob; ob = ob->below)
        {
            if (ob->name == namehash)
                return ob;
        }
    }

    if (pl->quests_type_kill && pl->quests_type_kill->inv)
    {
        for (ob = pl->quests_type_kill->inv; ob; ob = ob->below)
        {
            if (ob->name == namehash)
                return ob;
        }
    }

    if (pl->quests_done && pl->quests_done->inv)
    {
        for (ob = pl->quests_done->inv; ob; ob = ob->below)
        {
            if (ob->name == namehash)
                return ob;
        }
    }

    return NULL;
}

/* count all open (pending) quests */
// called from GameObject_AddQuest
int quest_count_pending(const object_t *player)
{
    player_t *pl = CONTR(player);
    object_t *ob;
    int count = 0;

    if (pl->quests_type_normal && pl->quests_type_normal->inv)
    {
        for (ob = pl->quests_type_normal->inv; ob; ob = ob->below)
        {
            count++;
        }
    }

    if (pl->quests_type_kill && pl->quests_type_kill->inv)
    {
        for (ob = pl->quests_type_kill->inv; ob; ob = ob->below)
        {
            count++;
        }
    }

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
    object_t *ob;
    int count = 0;

    if (pl->quests_type_normal && pl->quests_type_normal->inv)
    {
        for (ob = pl->quests_type_normal->inv; ob; ob = ob->below)
        {
            if (tag == ++count)
                return ob;
        }
    }

    if (pl->quests_type_kill && pl->quests_type_kill->inv)
    {
        for (ob = pl->quests_type_kill->inv; ob; ob = ob->below)
        {
            if (tag == ++count)
                return ob;
        }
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
            ndi(NDI_UNIQUE | NDI_ORANGE, 0, player, "Quest '%s' removed from quest list!", STRING_OBJ_NAME(quest_trigger));
            cancel_quest(pl, quest_trigger);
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

                    /* TODO: If target.name is not explicitly set in the quest definition,
                     * this defaults to the object's template name ("quest_info").
                     * It should ideally fallback to target.race, target.title or target.arch
                     * to provide meaningful feedback to the player. */

                    if (tmp->last_sp > tmp->weight_limit) /* not done */
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~",
                                      STRING_SAFE(tmp->name), tmp->weight_limit, tmp->last_sp);
                    }
                    else
                    {
                        val = sprintf(pos, "\n%s: ~%d~/~%d~ (|complete|)",
                                      STRING_SAFE(tmp->name), tmp->weight_limit, tmp->last_sp);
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

                    /* TODO: This loop renders only the quest items required.
                     * For better UX, it should also mention WHICH target drops the item,
                     * especially when multiple targets are defined for the same kill item.
                     * Currently, it repeats the item line for each target, leading to
                     * redundant "Item X: 0/1" entries in the log. */

                    /* NOTE: New items added via AddQuestItem are prepended to the inventory chain.
                     * Since the kill-trigger and the viewer only process the FIRST inventory object,
                     * any subsequent call to AddQuestItem effectively invalidates previous items
                     * while unnecessarily bloating the object's memory. */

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
                const char *status_str = (quest_get_active_status(pl, quest_trigger) == QSTAT_SOLVED) ? "|Complete!|" : "Incomplete";

                if (quest_trigger->state > 0)
                {
                    val = sprintf(pos, "b=\"|Quest status:| %s\nStep %d/%d",
                                  status_str, quest_trigger->last_heal, quest_trigger->state);
                }
                else
                {
                    val = sprintf(pos, "b=\"|Quest status:| %s", status_str);
                }
                if (val > 0) pos += val;
            }

// add info's from inside quest objects

            val = sprintf(pos, "\n\">");
            if (val > 0) pos += val;

// so long we don't add any more infos here, it makes no sense to iterate this loop
#if 0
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
#endif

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


/*
 * counts sum of a quest-item in player inventory (incl. 1 sub container)
 */
uint32 player_count_quest_item(object_t *player, object_t *template)
{
    if (!player || !template || !player->inv) return 0;

    uint32 total = 0;
    object_t *ob;

    // iterate player inventory
    for (ob = player->inv; ob; ob = ob->below)
    {
        if (QUERY_FLAG(ob, FLAG_SYS_OBJECT)) continue;

        if (ob->type == CONTAINER)
        {
            if (ob->inv)
            {
                // iterative container in player inventory
                object_t *sub;
                for (sub = ob->inv; sub; sub = sub->below)
                {
                    if (QUERY_FLAG(sub, FLAG_SYS_OBJECT)) continue;

                    if (sub->type == template->type &&
                        sub->name == template->name &&
                        sub->title == template->title &&
                        sub->slaying == template->slaying)
                    {
                        total += (sub->nrof > 0) ? sub->nrof : 1;
                    }
                }
            }
        }
        else if (ob->type == template->type &&
            ob->name == template->name &&
            ob->title == template->title &&
            ob->slaying == template->slaying)
        {
            total += (ob->nrof > 0) ? ob->nrof : 1;
        }
    }
    return total;
}
