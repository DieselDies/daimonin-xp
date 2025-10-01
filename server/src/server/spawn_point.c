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

static void Autogen(object_t *monster, sint16 diff);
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
static void Autogen(object_t *monster, sint16 diff)
{
    /* monster->item_quality autogenerates the mob's level as the
     * appropriate colour for the map difficulty. */
    if (monster->item_quality)
    {
        sint16 level = MAX(1, MIN(monster->level, MAXMOBLEVEL)),
               min,
               max;

        switch (monster->item_quality)
        {
            case 1: /* green */
                min = level_color[diff].green;
                max = level_color[diff].blue - 1;
                break;

            case 2: /* blue*/
                min = level_color[diff].blue;
                max = level_color[diff].yellow - 1;
                break;

            case 3: /* yellow */
                min = level_color[diff].yellow;
                max = level_color[diff].orange - 1;
                break;

            case 4: /* orange */
                min = level_color[diff].orange;
                max = level_color[diff].red - 1;
                break;

            case 5: /* red */
                min = level_color[diff].red;
                max = level_color[diff].purple - 1;
                break;

            case 6: /* purple */
                min = level_color[diff].purple;
                max = min + 1;
                break;

            default:
                min = level;
                max = min;
        }

        /* The old value of monster->level is the minimum the new value can
         * be. */

        /* FIXME: Currently the level cap is 127. This is because for some
         * reason level is sint8 in object.h. Making it unsigned or more
         * bits would seem a more sensible move, but as level is used all
         * over the place for all sorts of things, I can't be bothered to
         * do all the testing such a change would need, hence the cap. */
        monster->level = RANDOM_ROLL(MAX(level, MIN(min, MAXMOBLEVEL)),
                                     MAX(level, MIN(max, MAXMOBLEVEL)));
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
            MAX(1, MIN(monster->level, MAXMOBLEVEL)), ART_CHANCE_UNSET, 0);
    }

    SETUP_MOB_DATA(monster);
}

// randomize attack/resists in relation to monster->item_condition
// sets monster attacks and resists dynamically, if not definied different from arch definitions (by mapmakers)
// but only if arches are not zeroed (no resist/attack definitions by makmakers) or for resists also not maxed (100) = immun
// if a mapmaker has set attacks/resists manuelly nothing will be changed here
// the dynamically adjustment is in relation to monster->item_condition
// the additionally added random rolled value is between - monster->item_condition and + monster->item_condition
// this means a monster->item_condition = 50 would "tune" the original arcresists by rnd -50 to +50
// capped on resists to -100 to +100
// attack is equivalent logic for the roll, but the total result is capped to 0 to 200
// monster->item_condition is a mapmaker adjustment to make definitions of resists and attacks a little more random

// this means when arches say this is x% and mapmakers want this x% with the a dynamic item_condition %, this is not possible
// if mapmakers want use the dynamic, they must know the original arch value and explizit can't use this value
void adjust_monster(object_t *monster)
{
    int i;

    if (monster->type != MONSTER)
        return;

    /* monster->item_condition modifies the mob's attack_ and resist_ attributes
     * that are non-zero in the arch and unchanged in the obj*. */
    if (monster->item_condition > 0)
    {
        for (i = 0; i < NROFATTACKS; i++)
        {
            int arcattack = monster->arch->clone.attack[i],
                objattack = monster->attack[i],
                arcresist = monster->arch->clone.resist[i],
                objresist = monster->resist[i];

            if (arcattack != 0 && objattack == arcattack)
            {
                objattack += RANDOM_ROLL(0 - monster->item_condition, monster->item_condition);
                monster->attack[i] = MAX(0, MIN(objattack, 200));
            }

            /* resistances of 100 mean immunity. Don't mess with that. */
            if (arcresist != 0 && arcresist != 100 && objresist == arcresist)
            {
                objresist += RANDOM_ROLL(0 - monster->item_condition, monster->item_condition);
                monster->resist[i] = MAX(-100, MIN(objresist, 100));
            }
        }
    }
}


/* central spawn point function.
 * Control, generate or remove the generated object.
 */

// -> enemy        pointer to spawned monster or NULL
// -> last_eat     map brightness monsters can spawn
// -> inv          spawn inventory (empty spawnpoints without spawnmobs will be discarded here)

// ->stats.sp        spawn chance or stats.last_grace ???
// -1 is special override
// 0 = 1:1 chance
// 1 = 1:2 chance

// ->stats.last_grace
// < 0 never spawn (-1)
// 0 no spawn
// I am not sure, what is the different between no and never spawn

void spawn_point(object_t *op)
{
    msp_t        *msp;
    uint8         oflags;
    sint8         i;
    sint16        b;
    int           rmt,
                  tag;
    object_t     *this,
                 *mob,
                 *next;
    objectlink_t *mask;

    if (!op->map)
    {
        return;
    }

    msp = MSP_KNOWN(op);

    if (op->enemy) // activ monster
    {
        if (OBJECT_VALID(op->enemy, op->enemy_count)) /* all ok, our spawn have fun */
        {
            // some mobs spawn only at special day time in relation to map brightness
            if (op->last_eat) /* check darkness if needed */
            {
                b = brightness[ABS(op->last_eat)] * ((op->last_eat < 0) ? -1 : 1);

                if (MSP_IS_APPROPRIATE_BRIGHTNESS(msp, b))
                {
                    return;
                }

                /* darkness has changed - now remove the spawned monster */
                remove_ob(op->enemy);
                move_check_off(op->enemy, NULL, MOVE_FLAG_VANISHED);
            }
            else
                return;
        }
        op->enemy = NULL; /* spawn point has nothing spawned */
    }

    /* a set sp value will override the spawn chance.
     * with that "trick" we force for map loading the
     * default spawns of the map because sp is 0 as default.
     */

    // sp == -1 forces spawn during map loading (default sp)

    /*LOG(llevNoLog,"SPAWN...(%d,%d)",op->x, op->y);*/
    if (op->stats.sp == -1)
    {
        int gg;
        /* now lets decide we will have a spawn event */
        if (op->last_grace <= -1) /* never */
        {
            /*LOG(llevNoLog," closed (-1)\n");*/
            return;
        }
        if (op->last_grace && (gg = (RANDOM() % (op->last_grace + 1)))) /* if >0 and random%x is NOT null ... */
        {
            // for op->last_grace = 1 its %2, so gg could be 0 or 1, this means 50% chance (only gg == 0 is success)
            // for op->last_grace = 2 its %3, so gg could be 0,1,2 this means 33% chance (only gg == 0 is success)


            /*LOG(llevNoLog," chance: %d (%d)\n",gg,op->last_grace);*/
            return;
        }

        op->stats.sp = (RANDOM() % SPAWN_RANDOM_RANGE);
    }
    /*LOG(llevNoLog," hit!: %d\n",op->stats.sp);*/

    if (!op->inv) /* spawn point without inventory! */
    {
        LOG(llevMapbug, "MAPBUG:: Spawn point[%s %d %d] without inventory!\n",
            STRING_MAP_PATH(op->map), op->x, op->y);
        /* kill this spawn point - its useless and need to fixed from the map maker/generator */
        remove_ob(op);
        move_check_off(op, NULL, MOVE_FLAG_VANISHED);
        return;
    }

    /* now we move through the spawn point inventory and
     * get the mob with a number under this value AND nearest.
     */
    rmt = 0;
    mob = NULL;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->type != SPAWN_POINT_MOB)
        {
            continue;
        }

        if ((int)this->enemy_count <= op->stats.sp &&
            (int)this->enemy_count >= rmt)
        {
            if (this->last_eat != 0) /* darkness */
            {
                b = brightness[ABS(this->last_eat)] * SGN(this->last_eat);

                if (MSP_IS_APPROPRIATE_BRIGHTNESS(msp, b) == 0)
        {
                    continue;
                }
            }

            rmt = (int)this->enemy_count;
            mob = this;
        }
    }

    /* we try only ONE time a respawn of a pre setting - so careful! */
    rmt = op->stats.sp;
    op->stats.sp = -1;
    if (!mob) /* well, this time we spawn nothing */
        return;

    /* This determines in which msp the spawned mob is inserted.
     *
     * 0.10.5/6 allowed the mapper to modify the insertion point via spawn
     * point attributes. However, this was never sensibly or even effectively
     * used and so has been withdrawn.
     *
     * This will insert the mob at the first available msp in the 7x7 grid
     * centered on the spawn point and withing LOS of the spawn point (so a
     * point in a house won't spawn in the street, but beware of windows). */
    oflags = OVERLAY_RANDOM | OVERLAY_SPECIAL | OVERLAY_WITHIN_LOS | OVERLAY_FIRST_AVAILABLE;

    if (!(mob = clone_object(mob, MONSTER, MODE_INVENTORY)) ||
        (i = overlay_find_free_by_flags(msp, mob, oflags)) == -1)
    {
        return; /* that happens when we have no free spot....*/
    }

    /* Browse mob->inv for random drops. If they do randomly drop, move their
     * ->inv to mob. Either way, then remove the rd object. */
    /* TODO: The old code logged a mapbug if DIRECTLY nested rds are found.
     * Right call, wrong place. This should be logged (and possibly fixed)
     * during map load. */

    // we have now lots of insert/remove action for this mob
    // prevent unnecessary fix_player procesing, we we trigger it manuelly once at the end
    SET_FLAG(mob, FLAG_NO_FIX_PLAYER);

    FOREACH_OBJECT_IN_OBJECT(this, mob, next)
    {
        if (this->type == TYPE_RANDOM_DROP)
        {
            object_t *rd = this;

            if (RANDOM_ROLL(0, rd->weight_limit) == 0)
            {
                FOREACH_OBJECT_IN_OBJECT(this, rd, next)
                {
                    // remove random drop from random drop container and insert it in mob
                    remove_ob(this);
                    insert_ob_in_ob(this, mob);
                }

                next = rd->below;
            }
            // remove random drop container
            remove_ob(rd); // another fixmonster
        }
    }

    // calc x, y of multiparts
    FOREACH_PART_OF_OBJECT(this, mob, next)
    {
        this->map = op->map;
        this->x = msp->x + this->arch->clone.x + OVERLAY_X(i);
        this->y = msp->y + this->arch->clone.y + OVERLAY_Y(i);
    }

    // plugin PRESPAWN event, frequently high used for dungeons
    plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_PRESPAWN, op, mob, NULL, NULL, 0, 0, 0);
    // last NULL is for a pointer to a shstr_t *msg, can we use this to silence plugin output?
    // atm dungeon prespawn events are spamming the logs

    // mob masks to give mob multiply abilities
    // mainly used by dungeons to build up dynamically mask in relation to dungeon tier level
    mask = mob->masks = op->masks;
    while (mask)
    {
        give_artifact_abilities(mob, mask->objlink.art);
        mask = mask->next;
    }

    // some dynamically pre adjustments (monster level, items and abilities, randomize attack/resists)
    Autogen(mob, op->map->difficulty);

    /* normal spawning may be interrupted by a script, allowing you to do
     * clever things to the mob. This is an apply event because trigger is
     * already used in the case of connected spawn points. */
    /* Note that beacons must be unique, so will not be registered in
     * script-interrupted spawns, and are in fact removed (because such spawns
     * can be infinite). */
    tag = mob->count;
    CLEAR_FLAG(mob, FLAG_NO_FIX_PLAYER);
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_APPLY, op, mob, NULL, NULL, 0, 0, 0))
    {

        if (OBJECT_VALID(mob, tag))
        {
            mob->last_eat = 0;
            make_mob_homeless(mob);
        }

        return;
    }

    /* setup special monster -> spawn point values */
    op->last_eat = 0;
    if (mob->last_eat) /* darkness controled spawns */
    {
        op->last_eat = mob->last_eat;
        mob->last_eat = 0;
    }

    op->last_sp = rmt; /* this is the last rand() for what we have spawned! */

    op->enemy = mob; /* chain the mob to our spawn point */
    op->enemy_count = mob->count;

    /* perhaps we have later more unique mob setting - then we can store it here too. */

    this = arch_to_object(op->other_arch); /* create spawn info */
    this->owner = op; /* chain spawn point to our mob */
    this->owner_count = op->count;
    SET_FLAG(this, FLAG_NO_FIX_OBJECT);
    insert_ob_in_ob(this, mob);      /* and put it in the mob */
    CLEAR_FLAG(this, FLAG_NO_FIX_OBJECT);
    SET_MULTI_FLAG(mob, FLAG_SPAWN_MOB); /* FINISH: now mark our mob as a spawn */
    // protection against unfair spawns, give player some reaction time
    mob->speed_left = -1;
    SET_FLAG(mob, FLAG_SPAWN_IMMUNE);
    FIX_MONSTER(mob, "spawn_point"); /* fix all the values and add in possible abilities or forces ... */

    /* *now* all is done - *now* put it on map */
    /* I am not 100% sure this change is best, but it seems that sometimes a
     * mob spawns on the same square as a spell is travelling over which
     * results in the immediate destruction on the mob (for example, it happens
     * often in planes/demon_plane/stoneglow/guild_wiz/stoneglow_wiz_novicet
     * where the 'mobs' (Training Targets) are weak and spawn frequently).
     * -- Smacky 20101024 */
#if 0
    if (!insert_ob_in_map(mob, mob->map, op, 0))
        LOG(llevBug, "BUG:: %s/spawn_point(): Could not insert mob (%s[%d]) in map!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));

    /* initialise any beacons in the newly spawned mob's inv */
    next = mob;
    while (next)
    {
        next = find_next_object(next, TYPE_BEACON, FNO_MODE_ALL, mob);
        if (next)
            object_initializers[TYPE_BEACON](next);
    }
#else
    /* If the above comment is correct, we hardly need to spam the log with
     * this message, and even if we do it is INFO not BUG and concerns mob, not
     * op.
     * -- Smacky 20101024 */
#if 0
    if (!insert_ob_in_map(mob, mob->map, op, 0))
    {
        LOG(llevInfo, "INFO:: %s/spawn_point(): Mob (%s[%d] map '%s') was destroyed during spawn!\n",
            __FILE__, STRING_OBJ_NAME(mob), TAG(mob), mob->map->path);
    }
    else
#else
    if (insert_ob_in_map(mob, op->map, op, 0))
#endif
    {
        /* initialise any beacons in the newly spawned mob's inv */
        next = mob;
        while (next)
        {
            next = find_next_object(next, TYPE_BEACON, FNO_MODE_ALL, mob);
            if (next)
                object_initializers[TYPE_BEACON](next);
        }
    }
#endif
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
