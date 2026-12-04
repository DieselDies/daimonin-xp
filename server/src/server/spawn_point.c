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

static void Autogen(object_t *monster, sint16 difficulty);
static void RemoveStuff(object_t *where);
static objectlink_t *get_linked_spawn(object_t *spawn);

/* TODO: Would it be better to stick the autogen stuff in the
 * spawnpoint rather than each spawn mob?
 * PROS: * Probably more unclaimed attributes to play with in
 *         spawnpoints.
 *       * Easier/quicker for mappers (which is half the point) to set
 *         the autogen stuff once for spawnpoints with multiple
 *         potential spawns.
 *       * Can be simply nullified/changed from a script, though it is
 *         perfectly possible for a script to change the autogen values
 *         per mob, just an extra step.
 * CONS: * Less flexible to do it per spawnpoint than per mob. */

// Caller is responsible to call with a valid difficulty value.
static void Autogen(object_t *monster, sint16 difficulty)
{
    /* monster->item_quality autogenerates the mob's level as the
     * appropriate colour for the map difficulty. */

    if (monster->item_quality > 0) // Monster wants dynamic level
    {
        sint16 level;
        switch (monster->item_quality)
        {
            case 1: /* green */
                level = RANDOM_ROLL_IN_RANGE(level_color[difficulty].green, level_color[difficulty].blue - 1);
                break;

            case 2: /* blue*/
                level = RANDOM_ROLL_IN_RANGE(level_color[difficulty].blue, level_color[difficulty].yellow - 1);
                break;

            case 3: /* yellow */
                level = RANDOM_ROLL_IN_RANGE(level_color[difficulty].yellow, level_color[difficulty].orange - 1);
                break;

            case 4: /* orange */
                level = RANDOM_ROLL_IN_RANGE(level_color[difficulty].orange, level_color[difficulty].red - 1);
                break;

            case 5: /* red */
                level = RANDOM_ROLL_IN_RANGE(level_color[difficulty].red, level_color[difficulty].purple - 1);
                break;

            case 6: /* purple */
                level = level_color[difficulty].purple;
                break;

            default:
                /* Map bug (e.g. item_quality >= 7). Fallback to static base level. */
                LOG(llevInfo, "Autogen: Invalid item_quality %d on monster '%s'\n",
                    monster->item_quality, STRING_OBJ_NAME(monster));
                level = monster->level;
                break;
        }

        /* The monster's original level acts as the absolute floor */
        if (level < monster->level)
            level = monster->level;

        /* Hard boundary check: level must be between 1 and MAXMOBLEVEL (127)
         * Prevents signed 8-bit overflow when casting back to monster->level! */
        if (level < 1)
            level = 1;
        else if (level > MAXMOBLEVEL)
            level = MAXMOBLEVEL;

        monster->level = (sint8)level;
    }
    else // Monster doesn't want dynamic level (item_quality == 0)
    {
        /* Sanity check for static level (sint8 can never exceed MAXMOBLEVEL 127 anyway) */
        if (monster->level <= 0)
            monster->level = 0;
    }

    // The code in adjust_monster was directly included in this function
    // but some of it is useful for command_spawn(), so has been separated out
    adjust_monster(monster); // randomize attack/resists in relation to monster->item_condition

    if (monster->randomitems && monster->masks)
    {
        monster->randomitems = branch_treasurelist(monster->randomitems);
    }

    // Add abilities now so the mob may use them after spawn.
    if (monster->abilities)
    {
        create_treasure_list(monster->abilities, monster, 0,
            monster->level, ART_CHANCE_UNSET, 0);
    }

    SETUP_MOB_DATA(monster);
}

/* =========================================================================
 * MONSTER ATTRIBUTES DYNAMIC ADJUSTMENT
 * =========================================================================
 * Dynamically randomizes monster attacks and resistances based on the
 * monster's `item_condition` modifier.
 *
 * Design Decisions:
 * 1. condition == 0 is skipped entirely (bypasses processing for all standard mobs).
 * 2. If triggered (condition > 0), ALL active non-zero attacks and resistances
 *    are modified, ensuring consistent behavior for custom/special mobs (e.g. jesters).
 * 3. Hard immunities (100) and disabled attributes (0) are strictly preserved.
 * 4. Dynamic resists are capped from -100 to 100, where the dynamic attacks are capped from 0-200.
 */

void adjust_monster(object_t *monster)
{
    int i;

    if (monster->type != MONSTER)
        return;

    uint8 condition = monster->item_condition;

    /* Early Out: Bypasses dynamic rerolling for standard monsters (condition == 0). */
    if (condition == 0)
        return;

    for (i = 0; i < NROFATTACKS - 1; i++) // Skip last (internal) modifier
    {
        /* -----------------------------------------------------------------
         * 1. DYNAMIC ATTACK REROLL
         * ----------------------------------------------------------------- */
        int attack_val = monster->attack[i];

        /* CRITICAL: Skip 0! Monsters must not randomly manifest 32 different attack types. */
        if (attack_val > 0)
        {
            attack_val += RANDOM_ROLL_IN_RANGE(-condition, condition);
            if (attack_val > 200)
                monster->attack[i] = 200;
            else if (attack_val < 0)
                monster->attack[i] = 0;
            else
                monster->attack[i] = (uint8)attack_val;
        }

        /* -----------------------------------------------------------------
         * 2. DYNAMIC RESISTANCES REROLL
         * ----------------------------------------------------------------- */
        int resist_val = monster->resist[i];

        /* Skip 0 (no resistance baseline) and 100 (absolute immunity). */
        if (resist_val != 0 && resist_val != 100)
        {
            resist_val += RANDOM_ROLL_IN_RANGE(-condition, condition);
            if (resist_val > 100)
                monster->resist[i] = 100;
            else if (resist_val < -100)
                monster->resist[i] = -100;
            else
                monster->resist[i] = (sint8)resist_val;
        }
    }
}

 /* =========================================================================
 * CENTRAL SPAWN POINT LOGIC
 * =========================================================================
 * Controls the spawning, generation, lifecycle, and environment-driven removal
 * of map monsters. Manages day/night shifts.
 *
 * Variables mapping:
 * -> enemy       Pointer to the currently active spawned monster.
 * -> last_eat    Map brightness condition required for this spawn point spawned mob.
 * -> inv         Spawn inventory containing the blueprints (SPAWN_POINT_MOB).
 * -> stats.sp    State tracking: -1 = active live-game loops. >= 0 = initial map load (default or forced spawn logic)
 * -> last_sp     memory the last stats.sp when a mob spawned
 * this is used to set stats.sp by map.c SaveObjects when a map is swapped(cached saved)
 * -> last_grace  Chance modifier: -1 = spawn disabled, 0 = 1:1, >0 = 1:(x+1) chance
 * -> stats.grace Spawn delay/force spawn timer.
 * Timer adds a delay to all respawns, all non success spawns and forces the randomizer to spawn, if reached last_grace.
 */
// arch spawn point has last_heal = 1, but not used here.

// Changed : Only outerworld maps can influence spawning with brightness.
// Changed : No more other light sources influencing spawning like torches or lightning.
// Changed : Add spawn delay.
// Changed : If a maximum of rolls (last_grace) is reached, the spawn is forced if mob matches the other criteria.
// Info to legacy umfair spawns.
// Info: Kill of spawned mob and the spawn point ticks are not syncron.
// Means if a spawn point is checking for a death monster this could be milliseconds after or 1 sec after (depends on spawnpoint speed).
# define SPAWN_DELAY 1 /* Extra ticks to buffer asynchronous mob-to-spawnpoint events */
// We could increase this to 2 or 3, but better not more ...
// Note: Unclean enemy_count definitions in spawnmobs could lead to VERY slow spawnings.
// eg. someone adds only one mob with enemy_count 9999, would lead to a 1 of 10000 chance for the count roll.

// Note: Legacy design of a force spawn roll.
// Map can send a forced value 0-9999, that is used instead of the random roll.
// Beside map swapping is adding the last spawnpoint value to this force roll, when a monster is unloaded.
// So next reload of this swapped map, the same SPAWN monster blueprint is triggering, also its not the same monster.

void spawn_point(object_t *op)
{
    msp_t        *msp;
    uint8         oflags;
    sint8         i;
    sint16        b;
    int           tag;
    int           best_weight;
    object_t     *this, *mob, *next;
    objectlink_t *mask;

    if (!op->map)
    {
        return;
    }

    /* =========================================================================
     * 1. EARLY VALIDATION & MAPBUG CATCHER
     * ========================================================================= */
    mob = op->enemy;
    /* Fix invalid mob pointer */
    if (mob && !OBJECT_VALID(mob, op->enemy_count))
    {
        op->enemy = NULL;
        mob = NULL;
    }

    /* Handle broken spawn points missing inventory */
    if (!op->inv)
    {
        LOG(llevMapbug, "MAPBUG:: Spawn point [%s %d %d] without inventory!\n",
            STRING_MAP_PATH(op->map), op->x, op->y);

        // E.g. situation : spawn point has spawned mob and admin empties spawn point inventory.
        // We could also make this spawned mob homeless?
        if (mob)
        {
            remove_ob(mob);
            move_check_off(mob, NULL, MOVE_FLAG_VANISHED);
        }

        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    msp = MSP_KNOWN(op);
    int outsitemap = ((msp->flags & MSP_FLAG_DAYLIGHT) != 0);

    /* =========================================================================
     * 2. ACTIVE MONSTER LIFECYCLE & DAY/NIGHT MANAGEMENT
     * ========================================================================= */
    if (mob)
    {
        /* Fast Path: Underworld environments ignore day/night cycles entirely */
        if (!outsitemap)
            return;

        sint16 light_req = op->last_eat;
        /* Fast Path: No environmental light constraint defined for this point */
        if (!light_req)
            return;

        if (light_req > 0)
        {
            if (light_req > MAX_DARKNESS) light_req = MAX_DARKNESS;
            sint16 b = brightness[light_req];
            if (msp->map->tadnow->daylight_brightness >= b)
                return;
        }
        else // light_req < 0
        {
            if (light_req < -MAX_DARKNESS) light_req = -MAX_DARKNESS;
            sint16 b = brightness[-light_req];
            if (msp->map->tadnow->daylight_brightness <= b)
                return;
        }

        /* Environment shifted out of valid bounds. Evict the active monster. */
        remove_ob(mob);
        move_check_off(mob, NULL, MOVE_FLAG_VANISHED);

        op->enemy = NULL;
        mob = NULL;
    }

    /* =========================================================================
     * 3. TIMERS & CHANCE CHECKS
     * ========================================================================= */
    if (op->last_grace <= -1) /* Spawnpoint explicitly disabled */
    {
        return;
    }

    int is_mapload;
    if (op->stats.sp == -1) // live path (non maploading)
    {
        /* Delay Timer: Prevents instant-respawns caused by async object ticks
         * dampens processing costs for light-sensitive spawners or unclean defined multimob spawner. */
        op->stats.grace++;
        if (op->stats.grace < 0)
            return;

        // If last_grace is reached we skip the roll.
        // Means randomizer can only speed up the spawn, but can no more block spawning for minutes on bad rolls.
        if (op->stats.grace < op->last_grace)
        {
            /* Dynamic spawn chance rolls (Legacy) */
            if ((RANDOM() % (op->last_grace + 1)))
            {
                return;
            }
        }
        is_mapload = 0;
    }
    else
    {
        /* First-pass switch during initial map loading. */
         is_mapload = 1;
    }

     /* =========================================================================
     * 4. BLUEPRINT SELECTION (Fast Path vs. Multi-Mob Roulette)
     * ========================================================================= */
    /* Find the first valid spawnable item in the inventory */
    this = op->inv;
    while (this)
    {
        if (this->type == SPAWN_POINT_MOB)
        {
            mob = this;
            break;
        }

        this = this->below;
    }

    /* Inventory contains items, but no valid monster blueprint */
    if (!mob)
    {
        LOG(llevMapbug, "MAPBUG:: Spawn point [%s %d %d] contains no SPAWN_POINT_MOB in inventory!\n",
            STRING_MAP_PATH(op->map), op->x, op->y);
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    int forced_spawn = op->stats.sp; // mem this
    op->stats.sp = -1; // if we fail now, next try is with a delay

    /* Arm the delay timer for the next cycle execution */
    op->stats.grace = -1 - SPAWN_DELAY;

    int mob_spawn_threshold = (int)(mob->enemy_count); // enemy_count is tag_t alias uint32

    if (!mob->below)
    {
        /* FAST PATH: Single blueprint choice */
        // Legacy design: 0 means we take this mob for sure.
        if (mob_spawn_threshold > 0)
        {
            if (forced_spawn < 0) // -1 but we handle all negative as -1
            {
                if ((RANDOM() % SPAWN_RANDOM_RANGE) < mob_spawn_threshold)
                    return;
            }
            else if (forced_spawn < mob_spawn_threshold)
            {
                return;
            }
        }
    }
    else
    {
        /* SLOW PATH: Multi-Mob weighted via enemy_count */
        int roll = (forced_spawn < 0) ? (RANDOM() % SPAWN_RANDOM_RANGE) : forced_spawn;
        this = mob->below; // mem this

        if (mob_spawn_threshold == 0 || mob_spawn_threshold <= roll)
        {
            best_weight = mob_spawn_threshold;
        }
        else
        {
            best_weight = -1;
            mob = NULL;
        }

        while (this)
        {
            if (this->type == SPAWN_POINT_MOB)
            {
                mob_spawn_threshold = (int)(this->enemy_count);

                if (mob_spawn_threshold == 0)
                {
                    // We don't roll, we take this, if we have no other or we skip this.
                    if (best_weight < 0)
                    {
                        best_weight = mob_spawn_threshold;
                        mob = this;
                    }
                }
                /* Pick the blueprint closest to the rolled value without exceeding it */
                else if (mob_spawn_threshold <= roll && mob_spawn_threshold > best_weight)
                {
                    best_weight = mob_spawn_threshold;
                    mob = this;
                }
            }
            this = this->below;
        }
    }

    if (!mob)
    {
        return; /* No suitable monster found */
    }

    /* =========================================================================
     * 5. FINAL ENVIRONMENT LIGHT CHECK FOR SELECTED BLUEPRINT
     * ========================================================================= */
    if (mob->last_eat != 0 && outsitemap)
    {
        sint16 light_req = mob->last_eat;
        if (light_req > 0)
        {
            if (light_req > MAX_DARKNESS) light_req = MAX_DARKNESS;
            b = brightness[light_req];
            if (msp->map->tadnow->daylight_brightness < b)
                return; /* Too dark for a day monster */
        }
        else /* light_req < 0 */
        {
            if (light_req < -MAX_DARKNESS) light_req = -MAX_DARKNESS;
            b = brightness[-light_req];
            if (msp->map->tadnow->daylight_brightness > b)
                return; /* Too bright for a night monster */
        }
    }

    /* This determines in which msp the spawned mob is inserted.
     *
     * 0.10.5/6 allowed the mapper to modify the insertion point via spawn
     * point attributes. However, this was never sensibly or even effectively
     * used and so has been withdrawn.
     *
     * This will insert the mob at the first available msp in the 7x7 grid
     * centered on the spawn point and withing LOS of the spawn point (so a
     * point in a house won't spawn in the street, but beware of windows). */

    /* =========================================================================
     * 6. OBJECT CLONING & POSITIONING
     * ========================================================================= */
    oflags = OVERLAY_RANDOM | OVERLAY_SPECIAL | OVERLAY_WITHIN_LOS | OVERLAY_FIRST_AVAILABLE;

    if (!(mob = clone_object(mob, MONSTER, MODE_INVENTORY)) ||
        (i = overlay_find_free_by_flags(msp, mob, oflags)) == -1)
    {
        return; /* Standard failure: Map segment full or allocation error */
        // todo : could be interesting to track if and how often this happens
    }

    /* Browse mob->inv for random drops. If they do randomly drop, move their
     * ->inv to mob. Either way, then remove the rd object. */
    /* TODO: The old code logged a mapbug if DIRECTLY nested rds are found.
     * Right call, wrong place. This should be logged (and possibly fixed)
     * during map load. */

    /* Protect against excessive recalculation lag during bulk processing */
    SET_FLAG(mob, FLAG_NO_FIX_PLAYER);

    /* Process nested loot tables (Random Drops) within the entity */
    FOREACH_OBJECT_IN_OBJECT(this, mob, next)
    {
        if (this->type == TYPE_RANDOM_DROP)
        {
            object_t *rd = this;

            if (RANDOM_ROLL(0, rd->weight_limit) == 0)
            {
                FOREACH_OBJECT_IN_OBJECT(this, rd, next)
                {
                    // Remove random drop from random drop container and insert it in mob.
                    remove_ob(this);
                    insert_ob_in_ob(this, mob);
                }

                next = rd->below;
            }
            // Remove random drop container.
            remove_ob(rd);
        }
    }

    /* Synchronize hitboxes and spatial structures for multi-tile entities */
    FOREACH_PART_OF_OBJECT(this, mob, next)
    {
        // todo: Test what happens when a spawn point for multitiles is at max x,y?
        this->map = op->map;
        this->x = msp->x + this->arch->clone.x + OVERLAY_X(i);
        this->y = msp->y + this->arch->clone.y + OVERLAY_Y(i);
    }

    /* Trigger pre-spawn hooks (e.g., used by procedural dungeon generators) */
    plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PRESPAWN, op, mob, NULL, NULL, 0, 0, 0, NULL);

    /* Process masks to give mobs multiply abilities. */
    // Mainly used by dungeons to build up dynamically mask scaling in relation to dungeon tier levels.
    mask = mob->masks = op->masks;
    while (mask)
    {
        give_artifact_abilities(mob, mask->objlink.art);
        mask = mask->next;
    }

    // Some dynamically pre adjustments (monster level, items and abilities, randomize attack/resists)
    Autogen(mob, op->map->difficulty);

    /* normal spawning may be interrupted by a script, allowing you to do
     * clever things to the mob. This is an apply event because trigger is
     * already used in the case of connected spawn points. */
    /* Note that beacons must be unique, so will not be registered in
     * script-interrupted spawns, and are in fact removed (because such spawns
     * can be infinite). */
    tag = mob->count;
    CLEAR_FLAG(mob, FLAG_NO_FIX_PLAYER);

    /* Allow environmental scripts to intercept or override spawning behaviors */
    // todo rethink this implementation
    // we can't trust a 0 return, because script could simply has forgotten to set the return value to 1
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, mob, NULL, NULL, 0, 0, 0, NULL))
    {
        // plugin return 1 is handled like we spam a homeless mob?
        if (OBJECT_VALID(mob, tag))
        {
            mob->last_eat = 0;
            make_mob_homeless(mob);
        }

        return;
    }

    /* =========================================================================
     * 7. FINALIZATION, LINKING & SPAWN PROTECTION
     * ========================================================================= */
    op->last_eat = mob->last_eat; // copy value from mob to spawnpoint
    op->last_sp = mob_spawn_threshold; // copy our mob spawn threshold to the forced spawn memory.
    // if map is swaped this goes op->stats.sp.

    mob->last_eat = 0;

    // link mob to spawn point
    op->enemy = mob;
    op->enemy_count = mob->count;

    /* Create spawn info object */
    // todo : check if this is anywhere used or only ballast?
    this = arch_to_object(op->other_arch);
    this->owner = op; /* Link spawnpoint as owner */
    this->owner_count = op->count;

    SET_FLAG(this, FLAG_NO_FIX_OBJECT);
    insert_ob_in_ob(this, mob); /* Insert in mob */
    CLEAR_FLAG(this, FLAG_NO_FIX_OBJECT);

    SET_MULTI_FLAG(mob, FLAG_SPAWN_MOB); /* Mark mob(parts) as a spawn */

    /* Apply spawn immunity and state freezes strictly during non-mapload phases */
    if (!is_mapload)
    {
        mob->speed_left = -2;             /* Freeze initial tick action */
        SET_FLAG(mob, FLAG_SPAWN_IMMUNE); /* Protect from player target damage */
    }

    FIX_MONSTER(mob, "spawn_point");

    /* Commit fully configured structure to the active map segment */
    if (insert_ob_in_map(mob, op->map, op, 0))
    {
        /* Initialise any beacons packed inside the entity inventory */
        next = mob;
        while (next)
        {
            next = find_next_object(next, TYPE_BEACON, FNO_MODE_ALL, mob);
            if (next)
                object_initializers[TYPE_BEACON](next);
        }
    }
    else
    {
        LOG(llevInfo, "BUG:: %s/spawn_point(): Could not insert mob (%s[%d]) in map!\n",
            __FILE__, STRING_OBJ_NAME(mob), TAG(mob));
        // could be also triggered in relation to map egded spawn points with overlapping multitiles?

        /* I am not 100% sure this change is best, but it seems that sometimes a
         * mob spawns on the same square as a spell is travelling over which
         * results in the immediate destruction on the mob (for example, it happens
         * often in planes/demon_plane/stoneglow/guild_wiz/stoneglow_wiz_novicet
         * where the 'mobs' (Training Targets) are weak and spawn frequently).
         * -- Smacky 20101024 */
    }
}

/* make_mob_homeless() turns mob (which is basically already spawned) into
 * a 'homeless mob' (ie, not chained to a spawn point).
 *
 * Once a mob has been made homeless, his old spawn point is free to spawn
 * another. This will lead to a situation with multiple instances of the 'same'
 * mob -- not an issue normally, but there are two considerations:
 *   1 TODO: this is perhaps undesirable with eg, boss mobs, quest
 *     givers/targets, etc so we should have a boolean arch attribute. If 1,
 *     don't allow this decoupling (return 1 and the caller can take
 *     appropriate action);
 *   2 In theory rare situations, abusive player actions and scripts, etc could
 *     lead to there being many tens or even hundreds of homeless mobs running
 *     about eating up processing time. While this is unlikely to be a problem
 *     in practice, we take a precaution by adding an IS_USED_UP fuse to
 *     homeless mobs (which is kind of nice anyway). */
void make_mob_homeless(object_t *mob)
{
    RemoveStuff(mob);
    CLEAR_MULTI_FLAG(mob, FLAG_SPAWN_MOB);
    SET_MULTI_FLAG(mob, FLAG_HOMELESS_MOB);
    SET_FLAG(mob, FLAG_IS_USED_UP);

    /* If the mob already has a fuse, use that, else give it one. */
    if (mob->stats.food <= 0)
    {
        /* This is kind of an arbitrary value that seems reasonable. Note that
         * the actual length of time depends on the mob's speed and whether he
         * is idle or moving/fighting. Generally this is approx seconds with
         * moving/fighting mobs having about half the life expectancy of idle
         * ones. */
        mob->stats.food = 300;
    }
    FIX_MONSTER(mob, "make_mob_homeless");
}

/* RemoveStuff() is a recursive function to remove all 'dangerous' objects from
 * where. */
static void RemoveStuff(object_t *where)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, where, next)
    {
        if (this->type == TYPE_BEACON)
        {
            remove_ob(this);
        }
        else if (this->type == SPAWN_POINT_INFO)
        {
            object_t *owner = get_owner(this);

            if (owner)
            {
                owner->enemy = NULL;
                owner->enemy_count = 0;
            }

            remove_ob(this);
        }
        else if (this->inv)
        {
            RemoveStuff(this);
        }
    }
}

/*
 * Linked Spawns (Mobs) Code.
 * We implement "linked mobs" with the spawn points - so its "linked spawns"
 * Linked spawns is nothing more as a 2 or more linked spawn points who are
 * triggered by a signal at once.
 * An Example: 3 linked spawn points are around a campfire. On a hill is another
 * one linked to it - so its 4 linked spawns. If now the scout on the hill get
 * attacked & find a target, the signal goes to all linked mobs. So, the 3
 * mobs on the campfire joins in the fight.
 * Important: Linked spawns are a  pre AI mechanism and has nothing to do with "social mobs"
 * which are part of the AI. Linked mobs are used to trigger a situation like
 * "as you attack all mobs from left and 2 behind the trees graps their weapon and start
 * fighting" - after we create with the linked mobs system this situation we give it to
 * the AI as usual.
 *
 * Beside that we can use the linked spawns for more tricky technical setup, related to quests:
 * Instead of trigger a linked attack, we check with the linked list for special events.
 * Like: if all linked spawns point mobs are killed, call a script. Spawn a master mob or
 * do some other special event. This is a often used quest setup. We can chain in this way
 * (by using a script) different maps like if all mobs of linked group A are killed, we open
 * the castle doors and trigger linked group B or call the castle guards by triggering the AI.
 */

/* This is the basic implementation. MT-07.2005 */

static objectlink_t *get_linked_spawn(object_t *spawn)
{
    objectlink_t        *ol;

    for(ol = spawn->map->linked_spawn_list;ol;ol = ol->next)
    {
        /* slaying string is the linked spawn ID */
        if(ol->objlink.ob->slaying == spawn->slaying)
            return ol;

    }

    return NULL;
}

/* LIFO queue for the base links - spawns point of every list
 * are in a LIFO queue too
 * called when a map with linked spawn is loaded
 */
objectlink_t *add_linked_spawn(object_t *spawn)
{
    objectlink_t        *ol;

    ol = get_linked_spawn(spawn);
    if(!ol) /* new one? create base link */
    {
        ol = objectlink_get(OBJLNK_FLAG_OB);
        ol->next = spawn->map->linked_spawn_list;
        spawn->map->linked_spawn_list = ol; /* add base link it to the map */
    }
    ol->value++;
    spawn->attacked_by = ol->objlink.ob; /* add this spawn point the the base link */
    ol->objlink.ob = spawn;

#ifdef DEBUG_LINK_SPAWN
    LOG( llevDebug, "LINK_SPAWN::add: map: %s (%d,%d) - %d\n",
         STRING_SAFE(spawn->map->path), spawn->x, spawn->y, ol->value);
#endif
    return ol;
}

/* remove the link spawn base link list.
 * called when a map struct is removed.
 */
void remove_linked_spawn_list(map_t *map)
{
    objectlink_t *ol, *tmp;

    if(!(ol = map->linked_spawn_list))
        return;

#ifdef DEBUG_LINK_SPAWN
    LOG( llevDebug, "LINK_SPAWN::remove linked spawns for map %s\n", STRING_SAFE(map->path ));
#endif

    for(;ol;ol = tmp)
    {
        tmp = ol->next;
        return_poolchunk(ol, pool_objectlink);
    }

    map->linked_spawn_list = NULL;
}

/* send a signal through the linked mobs
*/
void send_link_spawn_signal(object_t *spawn, object_t *target, int signal)
{
    objectlink_t        *ol = get_linked_spawn(spawn);

    if(!ol) /* sanity check */
    {
        LOG( llevDebug, "BUG LINK_SPAWN::send_link_spawn_signal(): (map: %s (%d,%d))- LinkID: %s\n",
            spawn->map?STRING_SAFE(spawn->map->path):"NULL", spawn->x, spawn->y, STRING_SAFE(spawn->slaying));
        return;
    }

    /* Assign an enemy to all linked spawns */
    if(signal & LINK_SPAWN_ENEMY)
    {
        object_t *obj;

        for(obj=ol->objlink.ob; obj; obj = obj->attacked_by)
        {
            if(obj==spawn) /* we don't need to set here the caller */
                continue;

            /* obj = spawn point - obj->enemy = possible spawn */
            if(obj->enemy && obj->enemy->enemy != target)
            {
                struct mob_known_obj *enemy;

                /* we can now do here wonderful things like:
                 * - random assign from a linked spawn pool mobs who attack
                 * - check target is in group and decide then how much from the
                 *   linked pool we throw in the fight
                 * and much more...
                 */
                enemy = update_npc_knowledge(obj->enemy, target, NULL, FRIENDSHIP_ATTACK, 0);

                /* in this mode, we don't force the register */
                if (enemy && !obj->enemy->enemy)
                {
                    /* we need a "set_enemy" in the ai code beside "choose_enemy" */
                    obj->enemy->enemy = enemy->obj;
                    MOB_DATA(obj->enemy)->enemy = enemy;
                    obj->enemy->enemy_count = enemy->obj_count;
                    MOB_DATA(obj->enemy)->idle_time = 0;
                    set_mobile_speed(obj->enemy, 0);


#ifdef DEBUG_LINK_SPAWN
                    LOG( llevDebug, "LINK_SPAWN::target enemy: map %s (%d,%d)\n",
                         STRING_SAFE(obj->map->path), obj->x, obj->y);
#endif
                }
            }
        }
    }
}
