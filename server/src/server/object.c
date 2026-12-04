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

/* Currently there is a lot of disorganisation in the source which has grown
 * over years and decades. I'm working to fix this but it's not going to
 * happen overnight. So this is more a statement of intent than a statement of
 * fact ATM.
 *
 * object.* manage objects at a (generally) quite low and technical level
 * and/or simply as data structures (ie, not worrying much about particular
 * types, etc). Specific types are specifically manipulated within dedicated
 * source files, ie, castable.*, skill.*, door.*, and so on.
 *
 * Also we can categorise objects more broadly (often into groups of types or
 * according to a shared flag).
 *
 * Probably the most basic split here is between system objects and the rest.
 * System objects are flagged FLAG_SYS_OBJECT (and are layer 0) and are
 * specific types. These objects are literally and figuratively below the
 * player and not directly observable/manipulable by her. The server uses them
 * to manage the gameworld.
 *
 * The rest then are objects which represent some tangible part of the
 * gameworld, such as a tree, a sword, the player herself, or even a puff of
 * smoke. These objects are collectively known as things.
 *
 * Things may be further subcategorised as entities (a thing with
 * real/artificial intelligence, for now just players and monsters) and items
 * (a portable thing, meaning it can be picked up by an entity, such as a
 * sword but not a tree [and not an entity]).
 *
 * [more]
 *
 * -- Smacky 20200823 */

#include <global.h>
#ifndef WIN32 /* ---win32 exclude headers */
#include <stdio.h>
#include <sys/types.h>
#include <sys/uio.h>
#endif /* win32 */

static void ObjectMarkForRemoval(object_t *what);
static void RegrowBurdenTree(object_t *op, sint32 nrof, sint8 mode);
static void RemoveFromEnv(object_t *op);
static void RemoveFromMap(object_t *op, msp_t *msp);
static void Copy(object_t *from, object_t *to);
static int  KillPlayer(player_t *pl, object_t *killer, object_t *killer_owner, const char *headline, const char *detail);
static void KillMonster(object_t *victim, object_t *killer, object_t *killer_owner);
static void RecalculateEventFlags(object_t *op);

/* find_dir_2(delta-x,delta-y) will return a direction in which
 * an object which has subtracted the x and y coordinates of another
 * object, needs to travel toward it. */
int find_dir_2(int x, int y)
{
    int q;
    if (!y)
        q = -300 * x;
    else
        q = x * 100 / y;
    if (y > 0)
    {
        if (q < -242)
            return 3 ;
        if (q < -41)
            return 2 ;
        if (q < 41)
            return 1 ;
        if (q < 242)
            return 8 ;
        return 7 ;
    }
    if (q < -242)
        return 7 ;
    if (q < -41)
        return 6 ;
    if (q < 41)
        return 5 ;
    if (q < 242)
        return 4 ;
    return 3 ;
}

/* absdir(int): Returns a number between 1 and 8, which represent
 * the "absolute" direction of a number (it actually takes care of
 * "overflow" in previous calculations of a direction). */
int absdir(int d)
{
    if (d < 1)
        d +=((uint32)((d/-8)*8))+8;
    if (d > 8)
        d -= ((uint32)((d-1)/8))*8;
    return d;
}

/* dirdiff(dir1, dir2) returns how many 45-degrees differences there is
 * between two directions (which are expected to be absolute (see absdir()) */
int dirdiff(int dir1, int dir2)
{
    int d;
    d = abs(dir1 - dir2);
    if (d > 4)
        d = 8 - d;
    return d;
}

/*
 * Utility functions for inserting & removing objects
 * from activelists
 */
static inline void activelist_remove_inline(object_t *op)
{
    /* If not already on any active list, don't do anything */
    if(!QUERY_FLAG(op, FLAG_IN_ACTIVELIST))
        return;

#ifdef DEBUG_ACTIVELIST
    LOG(llevDebug, "DEBUG:: activelist_remove(): (%s[%d]) <- %s[%d], type:%d env:%s[%d] map:%s %d, %d -> (%s[%d])\n",
        STRING_OBJ_NAME(op->active_prev), TAG(op->active_prev),
        STRING_OBJ_NAME(op), TAG(op), op->type, STRING_OBJ_NAME(op->env),
        TAG(op->env), STRING_MAP_PATH(op->map), op->x, op->y,
        STRING_OBJ_NAME(op->active_next), TAG(op->active_next));
#endif

    /* If this happens to be the object we will process next,
     * update the next_active_object pointer */
    if(op == next_active_object)
        next_active_object = op->active_next;
    else if(op == inserted_active_objects)
        inserted_active_objects = op->active_next;

    if (op->active_prev)
        op->active_prev->active_next = op->active_next;

    if (op->active_next)
        op->active_next->active_prev = op->active_prev;

    CLEAR_FLAG(op, FLAG_IN_ACTIVELIST);
    op->active_next = NULL;
    op->active_prev = NULL;
}

/* Insert an object into the insertion activelist, it will be
 * moved to its corresponding map's activelist at the next
 * call to process_events() */
static inline void activelist_insert_inline(object_t *op)
{
    object_t *tmp;

    /* Do not insert if op is a descendant of a sys_object. */
    for (tmp = op->env; tmp; tmp = tmp->env)
        if (QUERY_FLAG(tmp, FLAG_SYS_OBJECT))
             return;

    /* If already on any active list, don't do anything */
    if(QUERY_FLAG(op, FLAG_IN_ACTIVELIST))
        return;

    /* Since we don't want to process objects twice, we make
     * sure to insert the object in a temporary list until the
     * next process_events() call. */
    op->active_next = inserted_active_objects;
    if (op->active_next != NULL)
        op->active_next->active_prev = op;
    inserted_active_objects = op;
    op->active_prev = NULL;

#ifdef DEBUG_ACTIVELIST
    LOG(llevDebug, "DEBUG:: activelist_insert(): (%s[%d]) <- %s[%d], type:%d env:%s[%d] map:%s %d, %d -> (%s[%d])\n",
        STRING_OBJ_NAME(op->active_prev), TAG(op->active_prev),
        STRING_OBJ_NAME(op), TAG(op), op->type, STRING_OBJ_NAME(op->env),
        TAG(op->env), STRING_MAP_PATH(op->map), op->x, op->y,
        STRING_OBJ_NAME(op->active_next), TAG(op->active_next));
#endif

    SET_FLAG(op, FLAG_IN_ACTIVELIST);
}

void activelist_insert(object_t *op)
{
    activelist_insert_inline(op);
}

void activelist_remove(object_t *op)
{
    activelist_remove_inline(op);
}

/* ObjectMarkForRemoval() puts what in the list of removal candidates
 * (indicated for humans by FLAG_REMOVED).
 *
 * When you decide an object ought to be removed, this function MUST be called
 * (in fact nearly alwys implicitly via remove_ob()). If you subsequently
 * change your mind, you should explicitly insert_ob_in_ob/map(), NOT just
 * toggle the removed flag. If what still has FLAG_REMOVED set at the end of
 * the tick it will be freed (so too late for reinsertion). */
static void ObjectMarkForRemoval(object_t *what)
{
    struct mempool_chunk *mem;

    /* Sanity. */
    if (!what ||
        OBJECT_FREE(what))
    {
        LOG(llevBug, "BUG:: ObjectMarkForRemoval(): Sanity!\n");
        return;
    }

    SET_FLAG(what, FLAG_REMOVED);
    mem = MEM_POOLDATA(what);

    /* Don't mark objects twice */
    if (!mem->next)
    {
        /* We abuse the mempool freelist here. Need to zero mem->next out
         * before calling return_poolchunk() on the object_t */
        mem->next = removed_objects;
        removed_objects = mem;
    }
}

/* Go through all objects in the removed list and free the forgotten ones */
void object_gc()
{
    struct mempool_chunk   *current, *next;
    object_t                 *ob;

#if defined DEBUG_GC
    if(removed_objects != &end_marker)
        LOG(llevDebug, "object_gc():\n");
#endif

    while ((next = removed_objects) != &end_marker)
    {
        removed_objects = &end_marker; /* destroy_object() may free some more objects (inventory items) */
#if defined DEBUG_GC
        LOG(llevDebug, " sweep\n");
#endif

        while (next != &end_marker)
        {
            current = next;
            next = current->next;
            current->next = NULL;

            ob = (object_t *) MEM_USERDATA(current);
            if (QUERY_FLAG(ob, FLAG_REMOVED))
            {
#if defined DEBUG_GC
                LOG(llevDebug, "  collect obj %s (%d)\n", STRING_OBJ_NAME(ob), ob->count);
#endif
                if (OBJECT_FREE(ob))
                    LOG(llevBug, "BUG: Freed object in remove list: %s\n", STRING_OBJ_NAME(ob));
                else
                {
                    return_poolchunk(ob, pool_object);
                }
            }
        }
    }
}

/* Function examines the 2 objects given to it, and returns true if they can be merged together. */
static inline int can_merge(object_t *ob1, object_t *ob2)
{
    if (ob1 == ob2)
        return 0;

    /* Non-stackable objects of course cannot merge. */
    if (!QUERY_FLAG(ob1, FLAG_CAN_STACK) ||
        !QUERY_FLAG(ob2, FLAG_CAN_STACK))
        return 0;

    /* Coins merge according to arch only. */
    if (ob1->type == MONEY &&
        ob2->type == MONEY &&
        ob1->arch == ob2->arch)
        return 1;

    /* Gecko: Moved out special handling of event object nrof */
    if (ob1->type != TYPE_EVENT_OBJECT && (ob1->nrof == 0 || ob2->nrof == 0))
        return 0;

    /* important: don't merge objects with glow_radius set - or we come
    * in heavy side effect situations. Because we really not know what
    * our calling function will do after this merge (and the calling function
    * then must first find out a merge has happen or not). The sense of stacks
    * are to store inactive items. Because glow_radius items can be active even
    * when not applied, merging is simply wrong here. MT.
    */
    if (ob1->glow_radius ||
        ob2->glow_radius)
        return 0;

    /* just a brain dead long check for things NEVER NEVER should be different
     * this is true under all circumstances for all objects.
     */
    if (ob1->type != ob2->type
     || ob1->arch != ob2->arch
     || ob1->subtype != ob2->subtype
     || ob1->material != ob2->material
     || ob1->material_real != ob2->material_real
     || ob1->magic != ob2->magic
     || ob1->item_quality != ob2->item_quality
     || ob1->item_condition != ob2->item_condition
     || ob1->item_race != ob2->item_race
     || ob1->speed != ob2->speed
     || ob1->value != ob2->value
     || ob1->weight != ob2->weight
     || ob1->stats.food != ob2->stats.food)
        return 0;

    // never merge containers, also no need to browse inv->pointer in this case
    if (ob1->type == CONTAINER)
        return 0;

    /* Gecko: added bad special check for event objects
     * Idea is: if inv is identical events only then go ahead and merge)
     * This goes hand in hand with the event keeping addition in get_split_ob()
     */

    // this is not the best concept to allow event objects on stackable/mergeable items
    // it needs a special time expensive handling
    // that's reason the ob1->type == CONTAINER check is before this chain of checks
    // if container merging is forbidden in generally, than it makes no sense to browse their inv and search for TYPE_EVENT_OBJECT
    if (ob1->inv ||
         ob2->inv)
    {
        object_t *tmp1 = ob1->inv,
               *next1,
               *tmp2 = ob2->inv,
               *next2;

        if (!tmp1 ||
            !tmp2)
        {
            return 0;
        }

        /* Check that all inv objects are event objects */
        // this is a fast pre scan of both inv pointers in 1 "dirty" loop, till one below pointer reaches NULL
        // it needs a final check behind the loop, if both loops have same length
        // it scans if ALL objects in are TYPE_EVENT_OBJECT
        // it could prevent to fall in the next more costly loop, where we need to call expensive can_merge()
        // BUT we would come to problems here, when bebenis buffing system would be allowed on stackable items
        // so better keep bebenis buffing far aways from stackables
        // if we want add more new buff logics to items, like temporary buffing or slots we will fail here
        // this code here is also mainly not reached, because most TYPE_EVENT_OBJECT are on non stackables

        for (; tmp1 && tmp2; tmp1 = tmp1->below, tmp2 = tmp2->below)
        {
            if (tmp1->type != TYPE_EVENT_OBJECT ||
                tmp2->type != TYPE_EVENT_OBJECT)
            {
                return 0;
            }
        }

        // both loops have same length (ends with NULL pointers)
        if (tmp1 ||
            tmp2)
        {
            return 0;
        }

        // here is the full costly check, where event_types will be checked with recursiv calls
        // each event in tmp1 MUST find a match in tmp2, if not we return 0 (can't merge)
        FOREACH_OBJECT_IN_OBJECT(tmp1, ob1, next1)
        {
            FOREACH_OBJECT_IN_OBJECT(tmp2, ob2, next2)
            {
                if (can_merge(tmp1, tmp2))
                {
                    break;
                }
            }

            if (!tmp2) /* Couldn't find something to merge event from ob1 with? */
            {
                return 0;
            }
        }
    }

    /* check the refcount pointer */
    if (ob1->name != ob2->name
     || ob1->title != ob2->title
     || ob1->race != ob2->race
     || ob1->slaying != ob2->slaying
     || ob1->msg != ob2->msg)
        return 0;

    /* compare the static arrays/structs */
    if ((memcmp(&ob1->stats, &ob2->stats, sizeof(living_t)) != 0)
     || (memcmp(&ob1->resist, &ob2->resist, sizeof(ob1->resist)) != 0)
     || (memcmp(&ob1->attack, &ob2->attack, sizeof(ob1->attack)) != 0))
        return 0;

    /* compare the flags */
    if (ob1->flags[0] != ob2->flags[0]
     || ob1->flags[1] != ob2->flags[1]

     // flags[2]
     || (ob1->type == ARROW
         // for arrows : mask out FLAG_NO_FIX_OBJECT and FLAG_APPLIED
         ? ((ob1->flags[2] | FLAG_APPLIED_LSHIFT | FLAG_NO_FIX_OBJECT_LSHIFT)
             != (ob2->flags[2] | FLAG_APPLIED_LSHIFT | FLAG_NO_FIX_OBJECT_LSHIFT))
         // for other: mask out FLAG_NO_FIX_OBJECT
         : ((ob1->flags[2] | FLAG_NO_FIX_OBJECT_LSHIFT)
             != (ob2->flags[2] | FLAG_NO_FIX_OBJECT_LSHIFT))
        )

     || ob1->flags[3] != ob2->flags[3]
     // mask out out REMOVED, BEEN_APPLIED, and INSERTED
     || (ob1->flags[4] | FLAG_REMOVED_LSHIFT) != (ob2->flags[4] | FLAG_REMOVED_LSHIFT)
    )
        return 0;

    if (ob1->randomitems != ob2->randomitems
     || ob1->abilities != ob2->abilities
     || ob1->other_arch != ob2->other_arch
     || ob1->path_attuned != ob2->path_attuned
     || ob1->path_repelled != ob2->path_repelled
     || ob1->path_denied != ob2->path_denied
     || ob1->terrain_type != ob2->terrain_type
     || ob1->terrain_flag != ob2->terrain_flag
     || ob1->weapon_speed != ob2->weapon_speed
     || ob1->magic != ob2->magic
     || ob1->item_level != ob2->item_level
     || ob1->item_skill != ob2->item_skill
     || ob1->level != ob2->level
     || ob1->max_buffs != ob2->max_buffs)
        return 0;

    // face rotates on animated objects in relation to state.
    // we can compare face only on not animated objects.
    // inv_face should be 0 when these animated objects animate also on floor
    // or not 0 when we have items with no animation on floor, like some potions.
    // animation_id or inv_animation_id should be independent from animation state

    if (ob1->inv_face != ob2->inv_face
     || ob1->animation_id != ob2->animation_id
     || ob1->inv_animation_id != ob2->inv_animation_id)
        return 0;

    // both must be animated or (not animated with identical face)
    if (QUERY_FLAG(ob1, FLAG_ANIMATE))
    {
        if (!QUERY_FLAG(ob2, FLAG_ANIMATE)) return 0;
    }
    else
    {
        if (QUERY_FLAG(ob2, FLAG_ANIMATE)
         || ob1->face != ob2->face)
            return 0;
    }

    // we can now egobind stackable items, we don't want merge different egos
    if (ob1->egoname != ob2->egoname
     || ob1->egomode != ob2->egomode)
        return 0;

    /* some stuff we should not need to test:
     * carrying: because container merge isa big nono - and we tested ->inv before. better no double use here.
     * weight_limit: same reason like carrying - add when we double use for stacking items
     * last_heal;
     * last_sp;
     * last_grace;
     * sint16 last_eat;
     * run_away;
     * stealth;
     * hide;
     * move_type;
     * layer;               this *can* be different for real same item - watch it
     * anim_speed;           this can be interesting...
     */

    return 1; /* can merge! */
}

/*
 * merge_ob(op,tmp):
 *
 * This function goes through all objects below and including tmp, and
 * merges the first matching object with op.
 * If tmp is NULL, it is calculated.
 * A mergeable object must have FLAG_CAN_STACK and nrof > 0. The two objects
 * to merge must then pass the can_merge() test (above). If successful,
 * tmp->nrof is added to op->nrof then set to 0 (meaning tmp is no longer
 * mergeable). tmp is also marked for removal.
 * Returns pointer to op if it succeeded in the merge, otherwise NULL
 */

object_t * merge_ob(object_t *op, object_t *tmp)
{
    /* Nothing to merge with or op is non-stackable or has nrof 0, */
    if (!op || !QUERY_FLAG(op, FLAG_CAN_STACK) || !op->nrof)
        return NULL;

    // this is mode to calculate tmp in relation to where op is in (map or env)
    if (tmp == NULL)
    {
        if (op->map)
        {
            msp_t *msp = MSP_KNOWN(op);

            tmp = msp->first;
        }
        else if (op->env)
        {
            tmp = op->env->inv; // from op to env to first item
        }
        else
        {
            LOG(llevBug, "BUG:: %s/merge_ob(): op (%s[%d]) has neither map nor environment!",
                __FILE__, STRING_OBJ_NAME(op), TAG(op));

            return NULL;
        }
    }

    /* Browse through tmps sibling, looking for a match with op. */
    for (; tmp; tmp = tmp->below)
    {
        /* Don't merge with yourself! */
        if (tmp == op) // redundant: can_merge checks this too
            continue;

        // merge with first match we find
        if (tmp->nrof && can_merge(op, tmp))
        {
#if DEBUG_MERGE_OB
            LOG(llevInfo,"INFO:: %s:merge_ob(): Merging %s[%d] = %d to %s[%d] = %d!\n",
                __FILE__,
                STRING_OBJ_NAME(tmp), TAG(tmp), tmp->nrof,
                STRING_OBJ_NAME(op), TAG(op), op->nrof);
#endif
            // current logic : instead of merging op in tmp, we merge tmp in op
            // we update nrof of op and remove tmp and outer function can insert op

            op->nrof = op->nrof + tmp->nrof;

            // avoid FIX on this remove
            SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
            remove_ob(tmp);
            CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);

            if (op->env && !QUERY_FLAG(op, FLAG_SYS_OBJECT))
                RegrowBurdenTree(op, op->nrof, 1); // update carry of env

            OBJECT_UPDATE_UPD(op, UPD_NROF);
            return op;
        }
    }
    return NULL;
}

// called from loader, map loader and from player init
// move item logics uses RegrowBurdenTree to update env carry
// here we return sum and outer call sets carry on env
sint32 sum_weight(object_t *op)
{
    sint32 sum = 0;
    object_t *inv,
             *next;
    FOREACH_OBJECT_IN_OBJECT(inv, op, next)
    {
        if (QUERY_FLAG(inv, FLAG_SYS_OBJECT))
            continue;

        sum += WEIGHT_OVERALL(inv);
    }

    // calculate reduced weight for magical container
    if (op->type == CONTAINER && op->weapon_speed != 1.0f)
        op->damage_round_tag = (uint32)(op->weapon_speed * sum);

    return sum; // return sum goes to op->carrying outside this function, the reduced sum is in op->damage_round_tag
}

/* Changes the carrying value of any envs of op by nrof * op->weight. The
 * direction of change is specified by mode (positive or negative). */

// mode >=0 means add this weight
// mode <0 means sub this weight
// todo rename this function to update_env_weight or something similiar
static void RegrowBurdenTree(object_t *op, sint32 nrof, sint8 mode)
{
    sint32 weight;
    object_t *where;

    if (!op->env) // no env
        return;

    weight = WEIGHT_OVERALL_NROF(op, nrof); // get the weight of this object first

    if (!(weight)) // no weight
        return;

    if (mode < 0) // adjust the direction of weight (add/sub)
        weight *= -1;

    // Loop through the envs of op, adjust their carrying and notify clients
    where = op->env;
    do
    {
        if (QUERY_FLAG(where, FLAG_SYS_OBJECT)) // A sys object breaks the chain.
            break;

        // update all non system env objects (container, player, monster, bebenis buffed items)
        where->carrying += weight; // add/sub the object weight from container carry

        if (where->type == CONTAINER && where->weapon_speed != 1.0) // weight reduced containers
        {
            if (where->env) // this is one extra check, but saves unnessary math in last loop iteration
            {
                // recalc the damage_round_tag and recalc the weight for next iteration
                sint32 old_reduced = where->damage_round_tag; // remember the old reduced weight
                where->damage_round_tag = (uint32)(where->weapon_speed * where->carrying); // calc the new reduced weight

                // calc the reduced weight change for next loop iteration (new - old)
                weight = (sint32)where->damage_round_tag - old_reduced;
            }
            else // no need to do all the math above, there is no env above us we need to inform about weight changes
            {
                // only calc the reduced weight for this env
                where->damage_round_tag = (uint32)(where->weapon_speed * where->carrying); // calc the new reduced weight
            }
        }

        OBJECT_UPDATE_UPD(where, UPD_WEIGHT);
    }
    while ((where = where->env));
}

/*
 * Eneq(@csd.uu.se): Since we can have items buried in a character we need
 * a better check.  We basically keeping traversing up until we can't
 * or find a player.
 */
/* this function was wrong used in the past. Its only senseful for fix_player() - for
 * example we remove a active force from a player which was inserted in a special
 * force container (for example a exp object). For inventory views, we DON'T need
 * to update the item then! the player only sees his main inventory and *one* container.
 * is this object in a closed container, the player will never notice any change.
 */
object_t * is_player_inv(object_t *op)
{
    for (; op != NULL && op->type != PLAYER; op = op->env);

        // we check here if op->env is pointing on itself. At several other places we don't do this validation
        // we can remove this, if op would be op->env, we can be sure we would loop endless at these other places
        // if (op->env == op)
        //    op->env = NULL;

    return op;
}

/* Used by: Server DM commands: dumpbelow, dump.
 *  Some error messages.
 * The result of the dump is stored in the static global errmsg array. */
void dump_object2(const object_t *op)
{
    char *cp;

    if (op->arch)
    {
        cp = get_ob_diff(op, &archetype_global._empty_archetype->clone);
        sprintf(strchr(errmsg, '\0'), "arch %s\ncount %d\n%send\n",
            STRING_OBJ_ARCH_NAME(op), op->count, (cp) ? cp : "");
    }
    else
    {
        sprintf(strchr(errmsg, '\0'), "Object %s\nend\n", STRING_OBJ_NAME(op));
    }
}

/*
 * Dumps an object.  Returns output in the static global errmsg array.
 */

void dump_object(const object_t *op)
{
    if (op == NULL)
    {
        strcpy(errmsg, "[NULL pointer]");
        return;
    }
    errmsg[0] = '\0';
    dump_object2(op);
}

/* GROS - Dumps an object. Return the result into a string                   */
/* Note that no checking is done for the validity of the target string, so   */
/* you need to be sure that you allocated enough space for it.               */
/* JRG 13-May-2009 Additional parameter tells this function size of buffer.  */
void dump_me(object_t *op, char *outstr, size_t bufsize)
{
    char   *cp;

    if (op == NULL)
    {
        strcpy(outstr, "[NULL pointer]");
        return;
    }
    outstr[0] = '\0';

    if (op->arch != NULL)
    {
        sprintf(strchr(outstr, '\0'), "arch %s\n", STRING_OBJ_ARCH_NAME(op));
        if ((cp = get_ob_diff(op, &archetype_global._empty_archetype->clone)) != NULL)
        {
            // JRG The 32 here is to allow for the arch/name/end text
            strcat(outstr, ((strlen(cp) + 32) > bufsize) ? "(overflow)" : cp);
        }
        strcat(outstr, "end");
    }
    else
    {
        sprintf(strchr(outstr, '\0'), "Object %s\nend", STRING_OBJ_NAME(op));
    }
}

void free_all_object_data()
{
    unsigned int allo = *pool_object->nrof_allocated,
                 free = *pool_object->nrof_free;

    LOG(llevDebug, "%u allocated objects, %u free objects\n", allo, free);
}

/*
 * Clears owner of an object
 */
void clear_owner(object_t *op)
{
    if (!op)
        return;

    op->owner = NULL;
    op->owner_count = 0; // TODO : If we NULL the owner, we could skip the owner_count reset.
}

/*
 * Returns owner of an object, if valid
 */
object_t * get_owner(object_t *op)
{
    if (!op || OBJECT_FREE(op))
        return NULL;

    if (!op->owner)
        return NULL;

    if (op->owner->count == op->owner_count)
        return op->owner;

    // This triggers, when an owner of an active storm/bolt/lightning goes invalid(died).
    // An ownerless storm can trigger 3-20+ times, till all its instances are removed.
    // LOG(llevDebug, "get_owner: owner reset for %s\n", STRING_OBJ_NAME(op));
    op->owner = NULL;
    op->owner_count = 0; // TODO : If we NULL the owner, we could skip the owner_count reset.
    return NULL;
}

/*
 * Sets owner, sets skill.
 */
void set_owner(object_t * const op, object_t * const owner)
{
    if (!op || !owner)
        return;

    op->owner = owner;
    op->owner_count = owner->count;

    if (owner->type == PLAYER && owner->chosen_skill)
    {
        op->chosen_skill = owner->chosen_skill;
        op->skillgroup = owner->chosen_skill->skillgroup;
    }
}

/*
 * Sets owner, sets skill using informations from clone object.
 */
void copy_owner(object_t *op, object_t *clone)
{
    if (!op || !clone)
        return;

    object_t *owner = get_owner(clone);
    if (!owner)
    {
        return;
    }

    op->owner = owner;
    op->owner_count = owner->count;

    if (clone->chosen_skill)
    {
        op->chosen_skill = clone->chosen_skill;
        op->skillgroup = clone->skillgroup;
    }
}

/*
 * initialize_object().
 * We don't should have here any valid ptr - having still valid
 * pointer when our object is inside the memorypool should be a bug.
 * initializes all variables and flags to default settings.
 * If used on any object structures, be sure all pointers of the
 * base object are cleared until they are wiped with this function
 */
void initialize_object(object_t *op)
{
    memset(op, 0, sizeof(object_t));

    /* Set some values that should not be 0 by default */
    op->anim_enemy_dir = -1;      /* control the facings 25 animations */
    op->anim_moving_dir = -1;     /* the same for movement */
    op->anim_enemy_dir_last = -1;
    op->anim_moving_dir_last = -1;
    op->anim_last_facing = 4;
    op->anim_last_facing_last = -1;
    op->face = blank_face;

    /* give the object a new (unique) count tag */
    op->count = ++ob_count;
}

/* clone_object() clones original (multiparts are correctly handled). If type
 * is non-zero, (each part of) the clone will be set to this ->type. If 0,
 * original->type is inherited as usual. THIS IS NOT A SHORTCUT TO MORPH AN
 * OBJECT TO ANOTHER TYPE. This is generally unsafe, or at least not trivial,
 * because many other attributes have particular meanings per type.
 * Nevertheless, historically some code does operate this way (eg, monster
 * spawning). If mode is zero it also clones any inventory. The return is the
 * clone. */
object_t *clone_object(object_t *original, uint8 type, uint8 mode)
{
    object_t *clone = NULL,
           *prev = NULL,
           *this,
           *next;

    /* Sanity check: No original = nothing to do. */
    if (!original)
    {
        return NULL;
    }

    /* If original is multipart, point to its head. */
    if (original->head)
    {
        original = original->head;
    }

    /* Clone original to clone, being sure to correctly clone all parts of a
     * multipart. */
    for (this = original; this; this = next)
    {
        object_t *that;

        /* Here we test if the being-cloned object is a multipart or, failing
         * that, if it's archetype is a multipart. In this way we 'clone'
         * multiparts from invs where only the arch head is stored (eg, spawn
         * point mobs in spawn points) as complete objects). */
        if (!(next = this->more) &&
            !(next = this->arch->clone.more))
        {
            next = NULL;
        }

        that = get_object();
        copy_object(this, that);

        if (type)
        {
            that->type = type;
        }

        /* The clone is a new object that is and has never been inserted
         * anywhere. */
        that->env = NULL;
        that->map = NULL;
        CLEAR_FLAG(that, FLAG_INSERTED);
        SET_FLAG(that, FLAG_REMOVED);

//        if (original->env)
//        {
//            that->env = original->env;
//        }
//        else if (original->map)
//        {
//            map_t  *m = original->map;
//            sint16  x = original->x + this->arch->clone.x,
//                    y = original->y + this->arch->clone.y;
//
//            /* out_of_map() will check and adjust map,x,y so that spawn points on
//             * or near the edge of a map will spawn a mob with the correct values
//             * on a tiled map (ie, the point is at map_0000 5 0 and the mob spawns
//             * on the northeast square -- this is map_0001 6 23, not map_0000 6 -1).
//             * -- Smacky 20131205 */
//            that->map = OUT_OF_MAP(m, x, y);
//            that->x = x;
//            that->y = y;
//        }

        if (!this->head)
        {
            clone = that;
            that->head = NULL;
        }
        else
        {
            that->head = clone;
        }

        that->more = NULL;

        if (prev)
        {
            prev->more = that;
        }

        prev = that;
    }

    if (mode == MODE_INVENTORY)
    {
        SET_FLAG(clone, FLAG_NO_FIX_PLAYER);
        FOREACH_OBJECT_IN_OBJECT(this, original, next)
        {
            object_t *that = clone_object(this, 0, MODE_INVENTORY);

            (void)insert_ob_in_ob(that, clone);
        }
        CLEAR_FLAG(clone, FLAG_NO_FIX_PLAYER);
    }

    /* TODO: It's not quite this simple.
     *
     * -- Smacky 20201011 */
    /* Cloned players become monsters. */
    if (clone->type == PLAYER)
    {
        clone->type = MONSTER;
    }

    return clone;
}

/* copy_object first frees everything allocated to to and then copies the
 * contents of from into it, allocating what needs to be allocated. */
object_t *copy_object(object_t *from, object_t *to)
{
    /* remove because perhaps speed will change when we copy */
    if (QUERY_FLAG(to, FLAG_IN_ACTIVELIST))
    {
        activelist_remove_inline(to);
    }

    Copy(from, to);

    /* Only alter speed_left when we sure we have not done it before */
    if (to->speed < 0 &&
        to->speed_left == to->arch->clone.speed_left)
    {
        to->speed_left += (float) ((RANDOM() % 90) / 100.0);
    }

    CLEAR_FLAG(to, FLAG_IN_ACTIVELIST); // perhaps our source is on active list - ignore!
    update_ob_speed(to);
    return to;
}

/* Same as above, but not touching the active list. */
object_t *copy_object_data(object_t *from, object_t *to)
{
    Copy(from, to);
    return to;
}

static void Copy(object_t *from, object_t *to)
{
    int is_removed  = QUERY_FLAG(to, FLAG_REMOVED);

    /* unlink old treasurelist if needed */
    if (to->randomitems)
    {
        unlink_treasurelists(to->randomitems, 0);
    }

    if (to->abilities)
    {
        unlink_treasurelists(to->abilities, 0);
    }

    SHSTR_FREE(to->egoname);
    SHSTR_FREE(to->name);
    SHSTR_FREE(to->title);
    SHSTR_FREE(to->race);
    SHSTR_FREE(to->slaying);
    SHSTR_FREE(to->msg);
    (void)memcpy((void *)((char *)to + offsetof(object_t, egoname)),
        (void *)((char *)from + offsetof(object_t, egoname)),
        sizeof(object_t) - offsetof(object_t, egoname));
    SHSTR_IF_EXISTS_ADD_REF(to->egoname);
    SHSTR_IF_EXISTS_ADD_REF(to->name);
    SHSTR_IF_EXISTS_ADD_REF(to->title);
    SHSTR_IF_EXISTS_ADD_REF(to->race);
    SHSTR_IF_EXISTS_ADD_REF(to->slaying);
    SHSTR_IF_EXISTS_ADD_REF(to->msg);

    if (is_removed)
    {
        SET_FLAG(to, FLAG_REMOVED);
    }

    /* perhaps we have a custom treasurelist. Then we need to
     * increase the refcount here. */
    if (to->randomitems &&
        (to->randomitems->flags & OBJLNK_FLAG_REF))
    {
        to->randomitems->ref_count++;
    }

    if (to->abilities &&
        (to->abilities->flags & OBJLNK_FLAG_REF))
    {
        to->abilities->ref_count++;
    }

    /* We set the custom_attrset pointer to NULL to avoid
     * really bad problems. TODO. this needs to be handled better
     * but it works until its only the player struct. */
    to->custom_attrset = NULL;
}

/*
 * get_object() grabs an object from the list of unused objects, makes
 * sure it is initialised, and returns it.
 * If there are no free objects, expand_objects() is called to get more.
 */

object_t * get_object()
{
    object_t *new_obj = (object_t *) get_poolchunk(pool_object);
    ObjectMarkForRemoval(new_obj);
    return new_obj;
}

/*
 * Updates the speed of an object.  If the speed changes from 0 to another
 * value, or vice versa, then add/remove the object from the active list.
 * This function needs to be called whenever the speed of an object changes.
 */

void update_ob_speed(object_t *op)
{
    /* No reason putting the archetypes objects on the speed list,
     * since they never really need to be updated.
     */


    if (OBJECT_FREE(op) && op->speed)
    {
        dump_object(op);
        LOG(llevBug, "BUG: Object %s is freed but has speed.\n:%s\n", op->name, errmsg);
        op->speed = 0;
    }

    /* these are special case objects - they have speed set, but should not put
     * on the active list.
     */
    if (arch_init || op->type == SPAWN_POINT_MOB)
        return;

    if (ABS(op->speed) > MIN_ACTIVE_SPEED)
        activelist_insert_inline(op);
    else
        activelist_remove_inline(op);
}

/** Frees all data belonging to an object, but doesn't
 * care about the object itself. This can be used for
 * non-GC objects like archetype clone objects */
void free_object_data(object_t *ob, int free_static_data)
{
    /* This should be very rare... */
    if (QUERY_FLAG(ob, FLAG_IS_LINKED))
        remove_button_link(ob);

    activelist_remove_inline(ob);

    /*
     * CRITICAL SAFETY GUARD:
     * If a container is being destroyed/freed while still open, force-unlink all players.
     *
     * Normally, high-level code or RemoveFromEnv() should have unlinked the container prior
     * to destruction. This fallback prevents severe memory crashes (dangling pointers/use-after-free
     * in pl->container) if a container is abruptly deleted by game mechanics or scripts.
     */
    if (ob->type == CONTAINER && ob->attacked_by)
    {
        LOG(llevInfo, "INFO: free_object_data() triggered emergency unlinking for container <%s>!\n",
            STRING_OBJ_NAME(ob));

        container_unlink_all(ob);
    }

    /* unlink old treasurelist if needed */
    if (ob->randomitems)
    {
        unlink_treasurelists(ob->randomitems, free_static_data ? OBJLNK_FLAG_STATIC : 0);
        ob->randomitems = NULL;
    }

    if (ob->abilities)
    {
        unlink_treasurelists(ob->abilities, free_static_data ? OBJLNK_FLAG_STATIC : 0);
        ob->abilities = NULL;
    }

    /* Remove object from the active list */
//    ob->speed = 0;
//    update_ob_speed(ob);
    /*LOG(llevDebug,"FO: a:%s %x >%s< (#%d)\n", ob->arch?(ob->arch->name?ob->arch->name:""):"", ob->name, ob->name?ob->name:"",ob->name?shstr_query_refcount(ob->name):0);*/

    /* Free attached attrsets */
    if (ob->custom_attrset)
    {
        /*      LOG(llevDebug,"destroy_object() custom attrset found in object %s (type %d)\n",
                      STRING_OBJ_NAME(ob), ob->type);*/

#ifdef DAI_DEVELOPMENT_CODE /* Avoid this check on performance-critical servers */
        if(ob->head)
        {
            LOG(llevDebug, "DEBUG:: %s/free_object_data(): Custom attrset found in object %s[%d] subpart (type %d)\n",
                __FILE__, STRING_OBJ_NAME(ob), TAG(ob), ob->type);
        }
#endif

        switch (ob->type)
        {
            case PLAYER:
            case DEAD_OBJECT:
              /* Players are changed into DEAD_OBJECTs when they logout */
              return_poolchunk(ob->custom_attrset, pool_player);
              ob->custom_attrset = NULL;
              break;

            case MONSTER:
              return_poolchunk(ob->custom_attrset, pool_mob_data);
              ob->custom_attrset = NULL;
              break;

            case TYPE_QUEST_UPDATE: // since r7336 a string, so avoid default
            ob->custom_attrset = NULL;
            break;

            case TYPE_BEACON:
              {
                  object_t *registered = hashtable_find(beacon_table, ob->custom_attrset);

#ifdef DEBUG_BEACONS
                  /* the original object name is stored in custom_attrset */
                  LOG(llevInfo, "Removing beacon (%s): ", (char *)ob->custom_attrset);

                  if (registered != ob)
                  {
                      LOG(llevInfo, "another beacon has replaced it. Not deregistering!\n");
                  }
                  else
                  {
                      LOG(llevInfo, "deregistering!\n");
                      hashtable_erase(beacon_table, ob->custom_attrset);
                  }
#else
                  if (registered == ob)
                  {
                      hashtable_erase(beacon_table, ob->custom_attrset);
                  }
#endif

                  SHSTR_FREE(ob->custom_attrset);
              }
              break;

            default:
              LOG(llevBug, "BUG: destroy_object() custom attrset found in unsupported object %s (type %d)\n",
                  STRING_OBJ_NAME(ob), ob->type);
              ob->custom_attrset = NULL;
        }
    }

    SHSTR_FREE(ob->egoname);
    SHSTR_FREE(ob->name);
    SHSTR_FREE(ob->title);
    SHSTR_FREE(ob->race);
    SHSTR_FREE(ob->slaying);
    SHSTR_FREE(ob->msg);
}

/* destroy and delete recursive the inventory of an destroyed object. */
static void destroy_ob_inv(object_t *op)
{
    object_t *tmp,
           *next;

#if defined DEBUG_GC
    if(op->inv)
        LOG(llevDebug, "  destroy_ob_inv(%s (%d))\n", STRING_OBJ_NAME(op), op->count);
#endif

    FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
    {
        /* For some reason sometimes a dmg info in an aggro history will be
         * freed with return_poolchunk() in object_gc() above but not entirely
         * removed by the time we get here (ie, during map swap). We therefore
         * sometimes try to ObjectMarkForRemoval() a freed object, which is a
         * bug. Although IDK why this happens, so it needs investigating, this
         * *only* happens in this one case so I assume it is a timing glitch.
         * In any case, it seems pointless to let it happen so here we skip
         * such freed objects and log a DEBUG.
         * -- Smacky 20101115 */
        if (OBJECT_FREE(tmp))
        {
#if defined DEBUG_GC
            LOG(llevDebug, "DEBUG:: %s/destroy_ob_inv(): Skipping freed object found in inv of %s[%d] during gc!\n",
                __FILE__, STRING_OBJ_NAME(op), TAG(op));
#endif

            continue;
        }

#if defined DEBUG_GC
        LOG(llevDebug, "    removing %s (%d)\n", STRING_OBJ_NAME(tmp), tmp->count);
#endif

        if (tmp->inv)
            destroy_ob_inv(tmp);

        ObjectMarkForRemoval(tmp); /* Enqueue for gc */
    }
}

/** frees everything allocated by an object, removes
 * it from the list of used objects, and puts it on the list of
 * free objects.
 *
 * This function is called automatically to free unused objects
 * (it is called from return_poolchunk() during garbage collection in object_gc() ).
 * The object must have been removed by remove_ob() first for this function to succeed.
 * @note Due to the tricky free/active/remove-list handling of objects, don't ever call this manually.
 */
void destroy_object(object_t *ob)
{
    if (OBJECT_FREE(ob))
    {
        dump_object(ob);
        LOG(llevBug, "BUG: Trying to destroy freed object.\n%s\n", errmsg);
        return;
    }

    if (!QUERY_FLAG(ob, FLAG_REMOVED))
    {
        dump_object(ob);
        LOG(llevBug, "BUG: Destroy object called with non removed object\n:%s\n", errmsg);
    }

#if defined DEBUG_GC
    LOG(llevDebug, "  destroy_object(%s)\n", STRING_OBJ_NAME(ob));
#endif

    /* Make sure to get rid of the inventory, too. */
    destroy_ob_inv(ob);

    free_object_data(ob, 0);

    ob->map = NULL;

    ob->count = 0; /* mark object as "do not use" and invalidate all references to it */
}

#if 0
/*
 * count_free() returns the number of objects on the list of free objects.
 */

int count_free() {
  int i=0;
  object_t *tmp=free_objects;
  while(tmp!=NULL)
    tmp=tmp->next, i++;
  return i;
}

/*
 * count_used() returns the number of objects on the list of used objects.
 */

int count_used() {
  int i=0;
  object_t *tmp=objects;
  while(tmp!=NULL)
    tmp=tmp->next, i++;
  return i;
}
#endif

/* remove_ob(op):
 *   This function removes the object op from the linked list of objects
 *   which it is currently tied to.  When this function is done, the
 *   object will have no environment.  If the object previously had an
 *   environment, the x and y coordinates will be updated to
 *   the previous environment.
 *   if we want remove alot of players inventory items, set
 *   FLAG_NO_FIX_PLAYER to the player first and call fix_player()
 *   explicit then.
 */
void remove_ob(object_t *op)
{
    if (QUERY_FLAG(op, FLAG_REMOVED))
    {
        LOG(llevBug, "BUG:: remove_ob(): Trying to remove removed object %s[%d] at %s (%d,%d)!\n",
            STRING_OBJ_NAME(op), TAG(op), STRING_OBJ_MAP_PATH(op),
            op->x, op->y);
        return;
    }

    if (op->more)
    {
        remove_ob(op->more); // check off is handled outside here
    }

    ObjectMarkForRemoval(op);

    if (op->env)
    {
        RemoveFromEnv(op);
        op->map = NULL;
    }
    else if (op->map)
    {
        msp_t    *msp = MSP_KNOWN(op);
        object_t *this;
        object_t *next;
        uint32    mask = 0;

        RemoveFromMap(op, msp);

        /* Is removed object msp-significant? If so, rebuild msp->flags. */
        MSP_UPDATE(mask, op);

        if (mask)
        {
            mask = 0;

            FOREACH_OBJECT_IN_MSP(this, msp, next)
            {
                MSP_UPDATE(mask, this);
            }

            msp->flags = msp->floor_flags | mask;
            msp->move_flags = msp->floor_terrain; // FIXME
        }
    }
    else
    {
        LOG(llevBug, "BUG:: remove_ob(): object %s[%d] has neither map nor env!\n",
            STRING_OBJ_NAME(op), TAG(op));
        return;
    }

    OBJECT_UPDATE_REM(op);

    /* Always ensure these are NULL after a removal but first esrv_del_item()
     * needs either ->map or ->env or the client won't update. */
    op->above = op->below = op->env = NULL;
}

static void RecalculateEventFlags(object_t *op)
{
    object_t *this, *next;

    op->event_flags = 0;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->type == TYPE_EVENT_OBJECT)
        {
            op->event_flags |= PLUGIN_EVENT_FLAG(this->subtype);
        }
    }
}

static void RemoveFromEnv(object_t *op)
{
    object_t *env = op->env;

    /*
     * SAFETY GUARD & LOGGING:
     * When an open container is removed from its environment (e.g. dropped, moved, or deleted),
     * we must ensure all active player links are cleaned up.
     *
     * Higher-level actions (like explicit drop commands) should have already closed the container.
     * This serves as a fail-safe fallback to prevent dangling player-container references.
     *
     * TODO: Monitor this log in production. If it triggers frequently, inspect which high-level
     * code path missed calling the unlinker explicitly.
     */
    if (op->type == CONTAINER && op->attacked_by)
    {
        LOG(llevInfo, "INFO: RemoveFromEnv() triggered fallback unlinking for container <%s>!\n",
            STRING_OBJ_NAME(op));

        container_unlink_all(op);
    }

    /* Recalc the chain of weights. Remember that the above is client info
     * only -- the object has not actually gone yet. */
    if (!QUERY_FLAG(op, FLAG_SYS_OBJECT))
    {
        RegrowBurdenTree(op, op->nrof, -1);
    }

    /* Sort out the revised object chain. */
    if (op->above)
    {
        op->above->below = op->below;
    }
    else
    {
        op->env->inv = op->below;
    }

    if (op->below)
    {
        op->below->above = op->above;
    }

#ifdef POSITION_DEBUG
    op->ox = op->x;
    op->oy = op->y;
#endif

    if (op->type == TYPE_EVENT_OBJECT)
    {
        RecalculateEventFlags(env);
    }

    if (!QUERY_FLAG(op, FLAG_NO_FIX_OBJECT))
    {
        FIX_OBJECT(op, env, "RemoveFromEnv");
    }

    /* SAFETY-CATCH:
     * If code/scripts delete the object without cleanly unapplying it first, we null the player's equipment pointer.
     */
    if (env->type == PLAYER && !QUERY_FLAG(op, FLAG_SYS_OBJECT))
    {
        int num = find_equipment_pointer_number_by_type(op);
        if (num >= 0)
        {
            player_t *pl = CONTR(env);
            if (pl->equipment[num] == op)
            {
                LOG(llevDebug, "RemoveFromEnv: Object %s removed for player %s while still in equipment slot %d!\n", STRING_OBJ_NAME(op), STRING_OBJ_NAME(env), num);
                pl->equipment[num] = NULL;
            }
            else if (num == PLAYER_EQUIP_RRING && pl->equipment[PLAYER_EQUIP_LRING] == op)
            {
                LOG(llevDebug, "RemoveFromEnv: Ring %s removed for player %s while still in LRING slot!\n", STRING_OBJ_NAME(op), STRING_OBJ_NAME(env));
                pl->equipment[PLAYER_EQUIP_LRING] = NULL;
            }
        }
    }
}

static void RemoveFromMap(object_t *op, msp_t *msp)
{
    /* Sort out object chain. Don't NULL op->map (still needed). */
    if (op->above)
    {
        op->above->below = op->below;
    }
    else
    {
        msp->first = op->below;
    }

    if (op->below)
    {
        op->below->above = op->above;
    }
    else
    {
        msp->last = op->above;
    }

    /* When a map is swapped out and the objects on it get removed too. */
    if (op->map->in_memory == MAP_MEMORY_SAVING)
    {
        return;
    }

    if (op->type == PLAYER)
    {
        player_t *pl = CONTR(op);

        /* now we remove us from the local map player chain */
        if (pl->map_below)
        {
            CONTR(pl->map_below)->map_above = pl->map_above;
        }
        else
        {
            op->map->player_first = pl->map_above;
        }

        if (pl->map_above)
        {
            CONTR(pl->map_above)->map_below = pl->map_below;
        }

        pl->map_below = pl->map_above = NULL;
        /* No update on removal -- done on reinsertion. */
        //pl->update_los = 1;

        /* a open container NOT in our player inventory = unlink (close) when we move */
        if (pl->container &&
            pl->container->env != op)
        {
            container_unlink_player(pl);
        }
    }

    if (op->layer > MSP_SLAYER_UNSLICED)
    {
        msp_rebuild_slices_without(msp, op);
    }

    /* we don't handle floor tile light/darkness setting here -
     * we assume we don't remove a floor tile ever before dropping
     * the map. */
    if (op->glow_radius)
    {
        adjust_light_source(msp, -(op->glow_radius));
    }
}

/* Recursively remove the inventory of op. */
// only used to clear quest data inventory
// using this for non system in player env would be brutal
// because for each object we remove we would trigger RegrowBurdenTree and a FIXPLAYER
void remove_ob_inv(object_t *op)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->inv)
        {
            remove_ob_inv(this);
        }

        remove_ob(this);
    }
}

/* Standardized kill message generator */
void send_kill_message(object_t *victim, object_t *killer, object_t *killer_owner, const char *headline, const char *detail)
{
    if (!killer_owner || killer_owner->type != PLAYER)
        return;

    player_t *pl = CONTR(killer_owner);
    if (!pl)
        return;

    char msg_self[256];
    char msg_group[256];

    const char *victim_name = victim->name ? victim->name : "something";
    const char *killer_name = killer->name ? killer->name : "something";
    const char *owner_name  = killer_owner->name ? killer_owner->name : "someone";

    /* Case 1: You (or your pet) killed the victim directly */
    if (killer_owner == killer)
    {
        /* Direct Kill by player: "Goblin died (slain by you)!" */
        snprintf(msg_self, sizeof(msg_self), "~%s~ %s (%s you)!",
                 victim_name, headline, detail);

        ndi(NDI_WHITE, 0, killer_owner, "%s", msg_self);
    }
    else
    {
        /* Case 2: Your pet/summon killed the victim */
        /* Message to owner: "Goblin died (slain by your Fire Elemental)!" */
        snprintf(msg_self, sizeof(msg_self), "~%s~ %s (%s your %s)!",
                 victim_name, headline, detail, killer_name);

        ndi(NDI_WHITE, 0, killer_owner, "%s", msg_self);

        /* Message to group: "Goblin died (slain by PlayerX's Fire Elemental)!" */
        snprintf(msg_group, sizeof(msg_group), "~%s~ %s (%s %s's %s)!",
                 victim_name, headline, detail, owner_name, killer_name);

        /* Send to group members if applicable... */

        killer_owner->skillgroup = killer->skillgroup;
    }
}

/* Structure for the kill text variants */
typedef struct
{
    uint8_t atnr;
    const char *messages[3]; /* Max. 3 variants per type */
    uint8_t msg_count;
}kill_msg_def_t;

/* Contains EXCLUSIVELY attack types that deal true HP damage. */
static const kill_msg_def_t kill_messages[] =
{
    { ATNR_IMPACT,      { "smashed by", "crushed by", "bludgeoned by" }, 3 },
    { ATNR_SLASH,       { "slashed by", "sliced by", "cut down by" }, 3 },
    { ATNR_CLEAVE,      { "hacked down by", "chopped by", "cleaved by" }, 3 },
    { ATNR_PIERCE,      { "pierced by", "impaled by", "run through by" }, 3 },
    { ATNR_FIRE,        { "incinerated by", "burned by", "consumed by fire of" }, 3 },
    { ATNR_COLD,        { "frozen by", "deep-frozen by", "shattered by frost of" }, 3 },
    { ATNR_ELECTRICITY, { "electrocuted by", "shocked by", "zapped by" }, 3 },
    { ATNR_POISON,      { "poisoned by", "succumbed to toxin of", "envenomed by" }, 3 },
    { ATNR_ACID,        { "dissolved by", "corroded by", "melted by" }, 3 },
    { ATNR_WEAPONMAGIC, { "vanquished by magic of", "struck down by enchanted force of", NULL }, 2 },
    { ATNR_GODPOWER,    { "struck down by divine power of", "smitten by wrath of", NULL }, 2 },
    { ATNR_LIGHT,       { "smitten by", "purified by light of", "seared by light of" }, 3 },
    { ATNR_LIFESTEAL,   { "withered by", "drained of life by", NULL }, 2 },
    { ATNR_CHANNELLING, { "mentally overwhelmed by", "mind-blasted by", NULL }, 2 },
    { ATNR_DEATH,       { "reaped by", "claimed by death-magic of", NULL }, 2 },
    { ATNR_SHADOW,      { "consumed by darkness of", "engulfed by shadow of", NULL }, 2 },
    { ATNR_CHAOS,       { "annihilated by chaos of", "erased by chaos of", NULL }, 2 },
    { ATNR_AETHER,      { "banished by", "disintegrated by aether of", NULL }, 2 },
    { ATNR_NETHER,      { "dragged to nether by", "claimed by nether of", NULL }, 2 },

    /* Sentinel / Fallback */
    { ATNR_INTERNAL,    { "killed by", "slain by", "defeated by" }, 3 }
};

// Only called internally by kill_object; caller guarantees victim and killer are not NULL.
static const char *get_kill_detail(object_t *victim, object_t *killer)
{
    int best_index = -1;
    float max_effective_damage = 0.0f;
    int i;

    /* Loop ONLY over actual damage types via the definition table */
    for (i = 0; kill_messages[i].atnr != ATNR_INTERNAL; i++)
    {
        uint8 atnr = kill_messages[i].atnr;
        uint8 atk_val = killer->attack[atnr];

        if (atk_val > 0)
        {
            sint8 res_val = victim->resist[atnr];
            if (res_val < 100)
            {
                float eff_damage = (float)atk_val;
                if (res_val != 0)
                {
                    eff_damage *= (1.0f - ((float)res_val / 100.0f));
                }

                if (eff_damage > max_effective_damage)
                {
                    max_effective_damage = eff_damage;
                    best_index = i;
                }
            }
        }
    }

    /* Fallback to Sentinel (ATNR_INTERNAL) if no effective damage was found */
    if (best_index < 0 || max_effective_damage <= 0.0f)
    {
        best_index = i; /* i points directly to ATNR_INTERNAL */
    }

    uint8 count = kill_messages[best_index].msg_count;
    if (count == 0)
    {
        return "killed by";
    }

    /* Select a random variant from the available choices */
    uint8 msg_idx = (uint8)RANDOM_ROLL(0, count - 1);

    /* Extra safety guard for string retrieval */
    if (kill_messages[best_index].messages[msg_idx] != NULL)
    {
        return kill_messages[best_index].messages[msg_idx];
    }

    return kill_messages[best_index].messages[0];
}

/* kill_object() causes victim to be 'killed' by killer. killer may be NULL in
 * which case victim just dies (eg, of natural causes -- but see below).
 *
 * Killing an object is a gameplay-affecting process -- most common is when a
 * player/monster reduces a monster/player to 0 hp in combat, the defeated
 * (monster) is replaced with a corpse and loot or (player) is respawned at his
 * savebed. But also other objects can be killed for example, by a script.
 * Note that there is no inbuilt criteria for when something dies; call this
 * function and -- short of a lifesaving item or script (see below) -- victim
 * is killed.
 *
 * Although technically any object can be killed, it is quite an involved
 * process so don't call kill_object() where a technical remove_ob() is all
 * that's needed.
 *
 * The headline and detail strings add colour to your kills. Each is a
 * verb-phrase. The headline comes after the victim's name as in the default
 * (which is 'died') 'victim died'. Then follows the parenthetical detail as in
 * the default (which is 'killed by' or 'killed') '(killed by killer)'. When
 * killer is non-NULL, the detail phrase should end in a preposition -- by,
 * with, beneath, etc. When killer is NULL you may want to make detail a more
 * descriptive sentence such as 'fell off a cliff' or 'torn asunder by magical
 * vortices'. Either string is only used where victim or killer (or the owner
 * of either) is a player.
 *
 * There are two exceptions to victim being killed. The first is if victim has
 * FLAG_LIFESAVE (for players gained through appropriate items). If so, we
 * remove the flag or item and that's the end of the process.
 *
 * The second is where victim has a DEATH script (remember, players should
 * never have scripts). If so, where the script returns true we assume it has
 * handled the killing or not entirely itself and that's the end of the
 * process. But where it does not return true then if victim still exists
 * afterwards we continue (so he WILL be killed and reported).
 *
 * In any case, when victim has been killed the return is NULL and when he was
 * not it is victim. Note that a return of NULL needn't mean the object is
 * really no more (in the case of players for example it never does. */

// reworked juli 2026 - kamor/gemini
// headline and detail is no more pre build in damage_ob via 32 attack loop and 1:9 randomizer
// headline is by default "died" and detail by default "killed by"
// logic wait's first, if there is a need for ndi's
// means no more unnecessary string building for monster kills monster on battlefields
// means no more unnecessary string building, if players are not in group
// means no more unnecessary string building and partially miss announce dead when player is life saved
// the logic don't trigger anymore query_name or QUERY_SHORT_NAME
// the logic supports name and title on all three situations (player, monster, object), that's all

// changed life saving logic, so life save is only valid for players, when they have a valid life save item
// restrict the shop clean logic for players only (no need each monster kill we calc the msp for this)
// if someone codes monsters can run in shops and grap unpaid items (*joking*), we can undo this

// don't call plugin for non event monsters and only call for monster with death event
// validate victim in all return scenarios from the plugin dead trigger
// don't validate victim when plugin was not called

object_t *kill_object(object_t *victim, object_t *killer, const char *headline, const char *detail)
{
    if (!victim) return NULL; // sanity: safety check against null pointers

    if (!victim->name) return victim; // sanity: if someone sends a victim without a name, keep it

    uint32    tag;
    object_t *victim_owner,
             *killer_owner;

    char      buf[MEDIUM_BUF],
              gbuf[MEDIUM_BUF];

    buf[0] = '\0';
    gbuf[0] = '\0';

    player_t *pl_victim = (victim->type == PLAYER) ? CONTR(victim) : NULL;

    /* --- 1. LIFESAVING CHECK (ITEMS / PLAYER) --- */
    if (QUERY_FLAG(victim, FLAG_LIFESAVE))
    {
        if (pl_victim)
        {
            object_t *best = NULL;
            int best_index = -1;
            int i;

            for (i = 0; i < PLAYER_EQUIP_MAX; i++)
            {
                if (pl_victim->equipment[i] != NULL)
                {
                    object_t *equip = pl_victim->equipment[i];
                    // I skip apply check here, we are on a player slot, normally we should be applied
                    if (QUERY_FLAG(equip, FLAG_LIFESAVE))
                    {
                        // compare by value, choose cheapest, atm a feather is under 1g, divinity and monks are over 10g
                        if (best == NULL || equip->value < best->value)
                        {
                            best = equip;
                            best_index = i;
                        }
                    }
                }
            }

            /* SUCCESS: Matching item found! Save the player. */
            if (best != NULL)
            {
                // its interesting for other nearby players to hear a player lost a life saving item
                /* Get the msp of victim (or that of his topmost env). */
                object_t *env;
                for (env = victim; env->env; env = env->env);

                msp_t *msp = MSP_KNOWN(env);

                play_sound_map(msp, SOUND_OB_EVAPORATE, SOUND_NORMAL);
                ndi(NDI_UNIQUE, 0, victim, "%s vibrates violently, then turns to dust.",
                    QUERY_SHORT_NAME(best, victim)); // we could also use "..., then disintegrates."

                victim->stats.hp = -1; // Set to -1 so FIX_PLAYER / fix_player restores full HP

                CLEAR_FLAG(best, FLAG_APPLIED);
                pl_victim->equipment[best_index] = NULL;
                remove_ob(best);

                FIX_PLAYER(victim, "life saved in kill_object()");
                return victim; /* Player survived! Return non-NULL */
            }

            /* FAIL-SAFE: Flag was set on player, but no equipped item provided it! */
            LOG(llevBug, "kill_object(): Player %s had FLAG_LIFESAVE, but no equipped item! Clearing flag.\n", victim->name);
            CLEAR_FLAG(victim, FLAG_LIFESAVE);
        }
        else
        {
            /* Monsters / NPCs with FLAG_LIFESAVE */
            /* todo Non-player lifesave handling here if needed */
            CLEAR_FLAG(victim, FLAG_LIFESAVE);
        }
        /* FALLTHROUGH: If we reached this point, lifesaving failed/was invalid. */
    }

    /* --- 2. SHOP CLEANUP --- */
    if (pl_victim) /* Only players can carry unpaid items */
    {
        object_t *env;
        for (env = victim; env->env; env = env->env);
        msp_t *msp = MSP_KNOWN(env);

        object_t *shop;
        MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

        if (shop)
        {
            shop_return_unpaid(victim);
        }
    }

    tag = victim->count;
    killer_owner = (killer) ? get_owner(killer) : NULL;

    /* --- 3. SCRIPT / PLUGIN DEATH TRIGGER FOR NON-PLAYERS --- */
    if (victim->type != PLAYER && (victim->event_flags & PLUGIN_EVENT_FLAG(PLUGIN_EVENT_OBJECT_DEATH)))
    {
        int handled = plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_DEATH, victim, killer, killer_owner, NULL, 0, 0, 0, NULL);

        /* Catch any invalid objects, also for broken plugins that deleted the object (regardless of return code) */
        if (!OBJECT_VALID(victim, tag))
        {
            return NULL;
        }

        /* If plugin handled the event and victim is still valid, stop normal death */
        if (handled)
        {
            return victim;
        }
    }

    if (!headline)
    {
        headline = "died";
    }

    /* --- 4. OWNER NOTIFICATION--- */
    victim_owner = get_owner(victim);
    if (victim_owner && victim_owner->type == PLAYER)
    {
        if (!victim->title)
            ndi(NDI_UNIQUE, 0, victim_owner, "~%s~ %s!", victim->name, headline);
        else
            ndi(NDI_UNIQUE, 0, victim_owner, "~%s %s~ %s!", victim->name, victim->title, headline);
    }

    /* --- 5. DEATH MESSAGES & BROADCASTS --- */
    if (!killer) // No killer
    {
        if (pl_victim)
        {
            /* KillPlayer returns 1 if the player's death was PREVENTED/ABORTED */
            if (KillPlayer(pl_victim, killer, killer_owner, headline, detail ? detail : "for unknown reasons") == 1)
            {
                return victim;
            }

            if (pl_victim->group_leader)
            {
                if (!victim->title)
                    sprintf(gbuf, "~%s~ %s!", victim->name, headline);
                else
                    sprintf(gbuf, "~%s %s~ %s!", victim->name, victim->title, headline);

                object_t *member;
                for (member = pl_victim->group_leader; member; member = CONTR(member)->group_next)
                {
                    if (member != victim)
                    {
                        ndi(NDI_YELLOW, 0, member, "%s", gbuf);
                    }
                }
            }
        }
    }
    else// We have a killer!
    {
        if (!detail)
        {
            detail = get_kill_detail(victim, killer);
        }

        // Note: If KillPlayer() interrupts the death (return 1), the generated
        // detail string is wasted. Restructuring this would require splitting
        // death.lua into two events (interrupt and notification). Given how
        // rare death cancels are, keeping it simple outweighs the micro-inefficiency.

        if (pl_victim)
        {
            /* KillPlayer returns 1 if the player's death was PREVENTED/ABORTED */
            if (KillPlayer(pl_victim, killer, killer_owner, headline, detail) == 1)
            {
                return victim;
            }
        }

        object_t *killer_origin = (killer_owner)?killer_owner:killer;
        player_t *pl_killer_origin = (killer_origin->type == PLAYER)?CONTR(killer_origin):NULL;

        // if no players other then victim are involved, there is no need to build messages
        if (pl_victim && pl_victim->group_leader || pl_killer_origin)
        {
            // todo check if this logic is still used, or if we grap skills via active player skill mechanics
            if (killer_owner && killer_owner->type == PLAYER)
                killer_owner->skillgroup = killer->skillgroup;

            if (!victim->title)
                sprintf(buf, "~%s~ %s (%s ", victim->name, headline, detail);
            else
                sprintf(buf, "~%s %s~ %s (%s ", victim->name, victim->title, headline, detail);

            // victim group
            if (pl_victim && pl_victim->group_leader)
            {
                if (!killer_owner)
                {
                    if (!killer->title)
                        sprintf(gbuf, "%s~%s~)!", buf, STRING_OBJ_NAME(killer));
                    else
                        sprintf(gbuf, "%s~%s %s~)!", buf, STRING_OBJ_NAME(killer), killer->title);
                }
                else
                {
                    if (!killer_owner->title)
                    {
                        if (!killer->title)
                            sprintf(gbuf, "%s~%s's %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner),
                                    STRING_OBJ_NAME(killer));
                        else
                            sprintf(gbuf, "%s~%s's %s %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner),
                                    STRING_OBJ_NAME(killer), killer->title);
                    }
                    else
                    {
                        if (!killer->title)
                            sprintf(gbuf, "%s~%s %s's %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner), killer_owner->title,
                                    STRING_OBJ_NAME(killer));
                        else
                            sprintf(gbuf, "%s~%s %s's %s %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner), killer_owner->title,
                                    STRING_OBJ_NAME(killer), killer->title);
                    }
                }

                object_t *member;
                for (member = pl_victim->group_leader; member; member = CONTR(member)->group_next)
                {
                    if (member != victim)
                    {
                        ndi(NDI_YELLOW, 0, member, "%s", gbuf);
                    }
                }
            }

            // Temporary Fix: to keep client 0.11.1 kills tracking working (statometer/list).
            // build a simple static "~x~ died (killed by ~you/your y~)!" message.
            if (killer->type == PLAYER)
            {
                if (!victim->title)
                    ndi(NDI_WHITE, 0, killer, "~%s~ died (killed by ~you~)!", victim->name);
                else
                    ndi(NDI_WHITE, 0, killer, "~%s %s~ died (killed by ~you~)!", victim->name, victim->title);
            }
            else if (killer_owner && killer_owner->type == PLAYER)
            {
                if (!killer->title)
                {
                    if (!victim->title)
                        ndi(NDI_WHITE, 0, killer_owner, "~%s~ died (killed by ~your %s~)!", victim->name, STRING_OBJ_NAME(killer));
                    else
                        ndi(NDI_WHITE, 0, killer_owner, "~%s %s~ died (killed by ~your %s~)!", victim->name, victim->title, STRING_OBJ_NAME(killer));
                }
                else
                {
                    if (!victim->title)
                        ndi(NDI_WHITE, 0, killer_owner, "~%s~ died (killed by ~your %s %s~)!", victim->name, STRING_OBJ_NAME(killer), killer->title);
                    else
                        ndi(NDI_WHITE, 0, killer_owner, "~%s %s~ died (killed by ~your %s %s~)!", victim->name, victim->title, STRING_OBJ_NAME(killer), killer->title);
                }
            }

            // deactivated, till we roll out new clients
            /*
            // handle ndi to killer
            if (killer->type == PLAYER)
            {
                ndi(NDI_WHITE, 0, killer, "%s~you~)!", buf);
            }
            else if (killer_owner && killer_owner->type == PLAYER)
            {
                if (!killer->title)
                    ndi(NDI_WHITE, 0, killer_owner, "%s~your %s~)!", buf, STRING_OBJ_NAME(killer));
                else
                    ndi(NDI_WHITE, 0, killer_owner, "%s~your %s %s~)!", buf, STRING_OBJ_NAME(killer), killer->title);
            }*/

            // killer group
            if (pl_killer_origin && pl_killer_origin->group_leader)
            {
                if (killer->type == PLAYER)
                {
                    if (!killer->title)
                        sprintf(gbuf, "%s~%s~)!", buf, STRING_OBJ_NAME(killer));
                    else
                        sprintf(gbuf, "%s~%s %s~)!", buf, STRING_OBJ_NAME(killer), killer->title);
                }
                else if (killer_owner && killer_owner->type == PLAYER)
                {
                    if (!killer_owner->title)
                    {
                        if (!killer->title)
                            sprintf(gbuf, "%s~%s's %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner),
                                    STRING_OBJ_NAME(killer));
                        else
                            sprintf(gbuf, "%s~%s's %s %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner),
                                    STRING_OBJ_NAME(killer), killer->title);
                    }
                    else
                    {
                        if (!killer->title)
                            sprintf(gbuf, "%s~%s %s's %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner), killer_owner->title,
                                    STRING_OBJ_NAME(killer));
                        else
                            sprintf(gbuf, "%s~%s %s's %s %s~)!", buf,
                                    STRING_OBJ_NAME(killer_owner), killer_owner->title,
                                    STRING_OBJ_NAME(killer), killer->title);
                    }
                }

                object_t *member;
                for (member = pl_killer_origin->group_leader; member; member = CONTR(member)->group_next)
                {
                    if (member != killer_owner)
                    {
                        ndi(NDI_YELLOW, 0, member, "%s", gbuf);
                    }
                }
            }
        }
    }

    if (!killer_owner)
    {
        LOG(llevDebug, "DEBUG;; k (%s) -> v (%s)\n",
            STRING_OBJ_NAME(killer), STRING_OBJ_NAME(victim));
    }
    else
    {
        LOG(llevDebug, "DEBUG;; k/ko (%s/%s) -> v (%s)\n",
            STRING_OBJ_NAME(killer), STRING_OBJ_NAME(killer_owner), STRING_OBJ_NAME(victim));
    }

    if (victim->type == MONSTER)
    {
        KillMonster(victim, killer, killer_owner); // handle monster kill (loot, exp)
    }
    else if (victim->type != PLAYER)
    {
        /* Any other object that is killed is just removed from the game. */
        remove_ob(victim);
        move_check_off(victim, NULL, MOVE_FLAG_VANISHED);
    }

    return NULL;
}

/*
 * Consolidates all post-death inventory resets into a single linear pass.
 * Cleanses: Combat forces (except DeathSick), map-logic remnants, active spells,
 * legacy diseases/symptoms, and active food regeneration forces.
 *
 * Call this centrally from kill_player().
 */
void clear_player_forces_and_jumptags(object_t *pl)
{
    if (!pl || !pl->inv)
        return;

    object_t *tmp = pl->inv;
    object_t *next = NULL;

    while (tmp)
    {
        next = tmp->below;
        int should_remove = 0;

        /* 1. Clear explicit map-control tags */
        if (QUERY_FLAG(tmp, FLAG_REMOVE_ON_JUMP))
        {
            should_remove = 1;
        }
        /* 2. Process standard Forces (Type 114) */
        else if (tmp->type == FORCE)
        {
            if (tmp->subtype == SUBTYPE_FORCE_DEATHSICK)
            {
                tmp = next;
                continue;
            }

            if (tmp->subtype == SUBTYPE_FORCE_NORMAL)
            {
                if (QUERY_FLAG(tmp, FLAG_IN_ACTIVELIST))
                {
                    should_remove = 1;
                }
                else if (tmp->speed_left < 0 && !QUERY_FLAG(tmp, FLAG_IS_USED_UP))
                {
                    SET_FLAG(tmp, FLAG_IS_USED_UP);
                    LOG(llevInfo, "INFO: fixed endless force: name >%s< forced FLAG_IS_USED_UP.\n", STRING_OBJ_NAME(tmp));
                }
            }
            else
            {
                should_remove = 1;
            }
        }
        /* 3. Process legacy Diseases & Symptoms on death */
        else if (tmp->type == DISEASE || tmp->type == SYMPTOM)
        {
            should_remove = 1;
        }
        /* 4. Process Food Forces */
        else if (tmp->type == TYPE_FOOD_FORCE)
        {
            should_remove = 1;
        }

        /* Execute safe deferred removal if triggered */
        if (should_remove)
        {
            CLEAR_FLAG(tmp, FLAG_APPLIED);

            if (QUERY_FLAG(tmp, FLAG_IN_ACTIVELIST))
            {
                activelist_remove(tmp);
            }

            remove_ob(tmp);
        }

        tmp = next;
    }
}

static int KillPlayer(player_t *pl, object_t *killer, object_t *killer_owner, const char *headline, const char *detail)
{
    object_t *victim = pl->ob,
             *thing;
    msp_t    *msp = MSP_KNOWN(victim);
    uint8     i;
    int       waspvp = 0;

    object_t *killer_origin = (killer_owner) ? killer_owner : killer;

    /* STEP 1: Checking PvP status and check if the player has one last trick
     * (a script) up their sleeve. PvP is done prior because (a) scripts need
     * to know if a death was in PvP and (b) it facilitates cool PvP effects
     * like adding dead players to the audience.
     * TODO: It may be better to just move the PvP stats to the player death
     * scripts.
     */
    /* If victim is on a PvP msp and he was killed by a player (or spell, pet,
     * etc owned by a player) and killer_origin is also on a PvP msp, increment
     * both victim's and killer_origin's PvP stats. But if no PvP player was
     * responsible for the kill, just increment victim's temporary deaths. */

    if ((msp->flags & MSP_FLAG_PVP))
    {
        if (killer_origin && killer_origin->type == PLAYER)
        {
            /* Note: PvP legality is normally already validated upstream in damage_ob.
             * We retain this check as a robust safeguard and log any unexpected anomalies.
             */
            if (MSP_KNOWN(killer_origin)->flags & MSP_FLAG_PVP)
            {
                increment_pvp_counter(victim, (PVP_STATFLAG_DEATH_TOTAL | PVP_STATFLAG_DEATH_ROUND));
                increment_pvp_counter(killer_origin, (PVP_STATFLAG_KILLS_TOTAL | PVP_STATFLAG_KILLS_ROUND));
                waspvp = 1;
            }
            else
            {
                 LOG(llevInfo, "PVP_EDGECASE: Player killer %s not on PvP map, but triggered victim %s death.\n",
                    STRING_OBJ_NAME(killer_origin), STRING_OBJ_NAME(victim));
            }
        }
    }

    if (plugin_trigger_player_event(shstr_cons.plugin_name, shstr_cons.plugin_script_player_death,
        headline, victim, killer, (killer_owner != killer) ? killer_owner : NULL, detail, waspvp, pl->last_death_tick))
    {
        return 1;
    }

    SET_FLAG(victim, FLAG_NO_FIX_PLAYER);

    pl->last_death_tick = ROUND_TAG;

    /* STEP 2: Player death is penalised with stat and exp loss when victim is
     * main level 3 or higher. */
    /* TODO: Needs tidyup. */
    if (victim->level >= MAX(3, ABS(settings.stat_loss) / 5))
    {
        /* Stat loss may not apply depending on server settings. */
        if (settings.stat_loss)
        {
           uint8 num_stats_lose = 1,
                 stats[STAT_NROF] = { 0, 0, 0, 0, 0, 0, 0 };

            /* Stats are lost on death through death sickness according to
             * settings.stat_loss -- see config.h/STAT_LOSS.
             *
             * The theory behind multiple stat loss is that lower level chars don't
             * lose as many stats because they suffer more if they do, while higher
             * level characters can afford things such as potions of restoration,
             * or better, stat potions. So we slug them that little bit harder. */
            /* FIXME: IIRC cure death sickness restores ALL stats and the cost is
             * based on player level, not the number or value of lost stats. Which
             * negates some of the financial reasoning just given.
             * --Smacky  20100603 */
            if (settings.stat_loss > 0)
            {
                num_stats_lose += victim->level / settings.stat_loss;
            }

            for (i = 0; i < num_stats_lose; i++)
            {
                stats[RANDOM() % STAT_NROF]++;
            }

            if (!(thing = present_arch_in_ob(archetype_global._deathsick, victim)))
            {
                thing = arch_to_object(archetype_global._deathsick);
                insert_ob_in_ob(thing, victim);
            }

            for (i = 0; i < STAT_NROF; i++)
            {
                uint8 victim_val = get_stat_value(&(victim->stats), i),
                      thing_val = ABS(get_stat_value(&(thing->stats), i));

                if (thing_val + stats[i] >= victim_val)
                {
                    stats[i] = MAX(0, victim_val - thing_val - 1);
                }

                if (stats[i])
                {
                    set_stat_value(&(thing->stats), i, -stats[i]);
                    ndi(NDI_UNIQUE, 0, victim, "%s (You lose ~%d~ %s).",
                        lose_msg[i], stats[i], stat_name[i]);
                    SET_FLAG(thing, FLAG_APPLIED);
                }
            }
        }

        // handle exp loose
        exp_death_penalty(pl);
        }

    /* Clear out any food forces so if the player died while eating a bad
     * apple he won't keep redying in his apt. */
    CLEAR_FLAG(victim, FLAG_EATING);
    pl->food_status = 0;

    // We now make all the cleaning in one loop, without ndi notifications and unnecessary timer acrobatic.
    clear_player_forces_and_jumptags(victim);
    // Note to the no more showing sparkly on death.
    // Cast_heal (POISON) was responsible for this sparkly.

    /* Reset core stats to base state (fix_player() will top them off to max) */
    victim->stats.hp = -1;
    victim->stats.sp = -1;
    victim->stats.grace = -1;

    /* STEP 4: Respawn victim. */
    (void)enter_map_by_name(victim, pl->savebed_map, pl->orig_savebed_map, pl->bed_x, pl->bed_y, pl->bed_status);
    play_sound_player_only(pl, SOUND_PLAYER_DIES, SOUND_NORMAL, 0, 0);

    CLEAR_FLAG(victim, FLAG_NO_FIX_PLAYER);
    FIX_PLAYER(victim, "kill_object()");
    return 0;
}

static void KillMonster(object_t *victim, object_t *killer, object_t *killer_owner)
{
    object_t     *this,
                 *next;
    player_t     *pl = (killer_owner &&
                        killer_owner->type == PLAYER) ? CONTR(killer_owner) : NULL;
    object_t     *corpse, // is there a corpse?
                 *bounty; // if so, whose bounty?
    sint8         loot;   // is there any loot?

    if (!victim)
    {
        LOG(llevBug, "KillMonster(): Attempted to kill NULL monster.");
        return;
    }

    /* aggroless kill (eg, script mob:Kill()) -- force empty corpse */
    if (!killer)
    {
        corpse = (QUERY_FLAG(victim, FLAG_CORPSE) ||
                  QUERY_FLAG(victim, FLAG_CORPSE_FORCED)) ? victim : NULL;
        bounty = NULL;
        loot = (!QUERY_FLAG(victim, FLAG_NO_DROP)) ? 1 : 0;
    }
    else
    {
        if (killer_owner && killer_owner != killer)
        {
            killer_owner->skillgroup = killer->skillgroup;
        }

        corpse = (QUERY_FLAG(victim, FLAG_CORPSE) ||
                  QUERY_FLAG(victim, FLAG_CORPSE_FORCED)) ? victim : NULL;
        bounty = aggro_calculate_exp(victim, killer_owner);

        if (bounty) // bounty is the monster/player/group player won the agro
        {
            if (bounty->type == PLAYER)
            {
                pl = CONTR(bounty);
            }
            else
            {
                bounty = NULL;
            }
        }

        loot = (bounty && !QUERY_FLAG(victim, FLAG_NO_DROP)) ? 1 : 0;

        /* Players on quests get quest items delivered straight to their inv. */
        FOREACH_OBJECT_IN_OBJECT(this, victim, next)
        {
            if (this->type == TYPE_QUEST_TRIGGER)
            {
                remove_ob(this);

                if (pl)
                {
                    if (pl->group_id <= 0)  // single player
                    {
                        process_quest_trigger(pl->ob, this);
                    }
                    else // group
                    {
                        object_t *member;

                        for (member = pl->group_leader; member; member = CONTR(member)->group_next)
                        {
                            // inactive or out of range (see aggro.c aggro_exp_group)
                            if (!(CONTR(member)->group_mask & GROUP_BIT_NOQUEST))
                            {
                                process_quest_trigger(member, this);
                            }
                        }
                    }
                }
            }
        }
    }

    // todo: dont show unidentified corpse if before was a hard coded inv cleaner
    // we also dont need a glowing effect then

    /* Unless victim is on a map he won't drop under any circumstances. */
    if (victim->map)
    {
        /* Create any corpse and place it on the map (empty). */
        if (corpse)
        {
            char buf[MEDIUM_BUF];

            /* TODO: Change the corpse attribute from boolean to an arch name so
             * that the corpse arch can be variable (ie, different capacities for a
             * gnat and a demon) and not hardwired in to the code.
             * -- Smacky 20090302 */
            corpse = arch_to_object(archetype_global._corpse_default);
            CLEAR_FLAG(corpse, FLAG_IDENTIFIED);

            if (bounty)
            {
                SHSTR_FREE_AND_ADD_REF(corpse->slaying, bounty->name);

                if (pl)
                {
                    if (pl->group_id <= 0)
                    {
                        corpse->subtype = SUBTYPE_CONTAINER_CORPSE_player;
                    }
                    else
                    {
                        corpse->subtype = SUBTYPE_CONTAINER_CORPSE_group;
                    }
                }
            }
            else
            {
                SHSTR_FREE(corpse->slaying);
                corpse->stats.food = 6;
            }

            /* Give this corpse the correct face -- this is the 0th entry of the
             * mob's animation (corpses are not animated). */
            /* TODO: The check for dummy.111 is temporary -- it's to suppress
             * ingame errors (showing the dummy.111 face) while the arches are
             * being changed. */
            strcpy(buf, new_faces[animations[victim->animation_id].faces[0]].name);

            if (strcmp(buf, "dummy.111"))
            {
                corpse->face = &new_faces[animations[victim->animation_id].faces[0]];
            }

            /* ALL corpses are half the weight of the living mob! */
            corpse->weight = (sint32)(victim->weight * 0.50);
            corpse->x = victim->x;
            corpse->y = victim->y;
            insert_ob_in_map(corpse, victim->map, NULL, 0);
        }

        /* If there's any loot, drop it now (either into the corpse if their is
         * one or straight onto the floor). */
        if (loot)
        {
            create_treasure_list(victim->randomitems, victim, 0,
                MAX(1, MIN(victim->level, MAXMOBLEVEL)),
                ART_CHANCE_UNSET, 0);

            FOREACH_OBJECT_IN_OBJECT(this, victim, next)
            {
                if (!QUERY_FLAG(this, FLAG_NO_DROP) &&
                    (!QUERY_FLAG(this, FLAG_SYS_OBJECT) ||
                     this->type == RUNE))
                {
                    remove_ob(this);
                    CLEAR_FLAG(this, FLAG_APPLIED);

                    if (!this->item_level &&
                        !this->level &&
                        this->type != RING &&
                        this->type != AMULET)
                    {
                        THING_IDENTIFY(this);
                    }

                    /* if we have a corpse put the item in it */
                    if (corpse)
                    {
                        insert_ob_in_ob(this, corpse);
                    }
                    /* don't drop traps from a container to the floor.
                     * removing the container where a trap is applied will
                     * neutralize the trap too. */
                    else if (this->type != RUNE)
                    {
                        this->x = victim->x;
                        this->y = victim->y;
                        insert_ob_in_map(this, victim->map, NULL, 0);
                    }
                }
            }

            if (pl && pl->group_leader && corpse)
            {
                object_t *corpse_copy;
                player_t *party;
                for (party = CONTR(pl->group_leader); party; party = party->group_next ? CONTR(party->group_next) : NULL)
                {
                    // don't clone corpse for pl (he owns the original corpse)
                    // and for inactive or out of range (see aggro.c aggro_exp_group)
                    // we can check for GROUP_BIT_NOQUEST here, this is set, when inactive or out of range
                    if (party != pl && !(party->group_mask & GROUP_BIT_NOQUEST))
                    {
                        corpse_copy = clone_object(corpse, corpse->type, 0);
                        corpse_copy->x = corpse->x;
                        corpse_copy->y = corpse->y;
                        SHSTR_FREE_AND_ADD_REF(corpse_copy->slaying, party->ob->name);
                        insert_ob_in_map(corpse_copy, corpse->map, NULL, 0);
                    }
                }
            }
        }
    }

    victim->speed = 0.0;
    update_ob_speed(victim); /* remove from active list (if on) */
    remove_ob(victim);
    move_check_off(victim, NULL, MOVE_FLAG_VANISHED);
}

/*
 * insert_ob_in_map (op, map, originator, flag):
 * This function inserts the object in the two-way linked list
 * which represents what is on a map.
 * The second argument specifies the map, and the x and y variables
 * in the object about to be inserted specifies the position.
 *
 * originator: Player, monster or other object that caused 'op' to be inserted
 * into 'map'.  May be NULL.
 *
 * flag is a bitmask about special things to do (or not do) when this
 * function is called.  see the object.h file for the INS_ values.
 * Passing 0 for flag gives proper default values, so flag really only needs
 * to be set if special handling is needed.
 *
 * Return value:
 *   NULL if 'op' was destroyed
 *   just 'op' otherwise
 *   When a trap (like a trapdoor) has moved us here, op will returned true.
 *   The caller function must handle it and controlling ->map, ->x and ->y of op
 *
 * I reworked the FLY/MOVE_ON system - it should now very solid and faster. MT-2004.
 * Notice that the FLY/WALK_OFF stuff is removed from remove_ob() and must be called
 * explicit when we want make a "move/step" for a object which can trigger it.
 */

// I changed the logic to sort items in relation to their layer.
// By default items are inserted at first position of their layer, this means they have the highest priority in their layer.
// With flag INS_BELOW items are inserted at the last position of their layer.
// Normally default mode is best choice, but perhaps we find situations, where we want insert our items not "above" in their layers

//#define INSERT_OB_IN_MAP_DEBUG
object_t *insert_ob_in_map(object_t *const op, map_t *m, object_t *const originator, const int flag)
{
    sint16 x, y;
    msp_t *msp;
    map_t *old_map = op->map;

    /* some tests to check all is ok... some cpu ticks which tracks we have problems or not */
    if (OBJECT_FREE(op))
    {
        dump_object(op);
        LOG(llevBug, "BUG: insert_ob_in_map(): Trying to insert freed object %s in map %s!\n:%s\n",
            STRING_OBJ_NAME(op), m->name, errmsg);
        return NULL;
    }

    if (!m)
    {
        dump_object(op);
        LOG(llevBug, "BUG: insert_ob_in_map(): Trying to insert object %s in null-map!\n%s\n",
            STRING_OBJ_NAME(op), errmsg);
        return NULL;
    }

    if (!QUERY_FLAG(op, FLAG_REMOVED))
    {
        dump_object(op);
        LOG(llevBug, "BUG: insert_ob_in_map(): Trying to insert non removed object %s in map %s.\n%s\n",
            STRING_OBJ_NAME(op), m->name, errmsg);
        return NULL;
    }

    /* tail, but no INS_TAIL_MARKER: we had messed something outside! */
    if (op->head &&
        !(flag & INS_TAIL_MARKER))
    {
        LOG(llevBug, "BUG: insert_ob_in_map(): inserting op->more WITHOUT INS_TAIL_MARKER! OB:%s (ARCH: %s) (MAP: %s (%d,%d))\n",
            STRING_OBJ_NAME(op), op->arch->name, m->path, op->x, op->y);
        return NULL;
    }

    if (op->more)
    {
        if (!insert_ob_in_map(op->more, op->more->map, originator, flag | INS_TAIL_MARKER))
        {
            if (!op->head)
                LOG(llevBug, "BUG: insert_ob_in_map(): inserting op->more killed op %s in map %s\n",
                    STRING_OBJ_NAME(op), m->name);
            return NULL;
        }
    }

    // I moved this check some lines below.
    /*if (QUERY_FLAG(op, FLAG_CAN_STACK) &&
        !op->nrof)
        return NULL;*/

#ifdef POSITION_DEBUG
    op->ox = op->x;
    op->oy = op->y;
#endif

    x = op->x;
    y = op->y;
    op->map = m;
    msp = MSP_GET2(m, x, y);

    if (!msp)
    {
        LOG(llevBug, "BUG: insert_ob_in_map(): Trying to insert object %s outside the map %s (%d,%d).\n\n",
            STRING_OBJ_NAME(op), op->map->path, op->x, op->y);
        return NULL;
    }

    /* x and y will only change when we change the map too - so check the map */
    if (op->map != m)
    {
        op->map = m;
        op->x = x;
        op->y = y;
    }

    if (QUERY_FLAG(op, FLAG_CAN_STACK))
    {
        /* A stackable object with nrof 0 is junk.
         * We do this because otherwise objects marked for removal by merge_ob() can be un-removed here. */
        if (op->nrof == 0)
        {
            LOG(llevInfo, "INFO: insert_ob_in_map(): Discard stackable nrof 0 object %s in map %s\n",
                STRING_OBJ_NAME(op), m->name); // log this as a llevBug?
            return NULL;
        }

        if (!(flag & INS_NO_MERGE))
            (void)merge_ob(op, NULL);
    }

    CLEAR_FLAG(op, FLAG_REMOVED);
    SET_FLAG(op, FLAG_INSERTED);
    CLEAR_FLAG(op, FLAG_APPLIED);       /* nothing on the floor can be applied */
    CLEAR_FLAG(op, FLAG_INV_LOCKED);    /* or locked */

    /* map layer system */
    /* we don't test for sys object because we ALWAYS set the layer of a sys object
     * to 0 when we load a sys_object (0 is default, but server loader will warn when
     * we set a layer != 0). We will do the check in the arch load and
     * in the map editor, so we don't need to mess with it anywhere at runtime.*/

    object_t *temp;
#ifdef INSERT_OB_IN_MAP_DEBUG
    LOG(llevInfo, "CALL INSERT %s\n",STRING_OBJ_NAME(op));
    if (msp->first) LOG(llevInfo, "msp->first = %s layer %d | ", STRING_OBJ_NAME(msp->first), msp->first->layer);
    if (msp->last) LOG(llevInfo, "msp->last = object %s layer %d\n", STRING_OBJ_NAME(msp->last), msp->last->layer);
    counter=0;
    for (temp = msp->first; temp; temp = temp->below)
    {
        LOG(llevInfo, "->%d. %s layer %d\n", ++counter, STRING_OBJ_NAME(temp), temp->layer);
        if(temp->below) LOG(llevInfo, "-->below : %s layer %d\n", STRING_OBJ_NAME(temp->below), temp->below->layer);
        if(temp->above) LOG(llevInfo, "-->above : %s layer %d\n", STRING_OBJ_NAME(temp->above), temp->above->layer);
        if(temp->below == temp) exit(EXIT_FAILURE);
     }
#endif

    // running around, we have very oft empty msp lists, where we only insert the player/monster
    if (!msp->first) // so lets check this first
    {
        msp->first = op;
        msp->last = op;
    }
    else
    {
        if (!msp->last) // catch possible bug, when we have invalid msp->last pointer here, only to be save
        {
            LOG(llevInfo, "WARNING: insert_ob_in_map(): Trying to insert object %s in map %s with msp->last==NULL.\n",
            STRING_OBJ_NAME(op), m->name);
            // restore msp->last
            for (temp = msp->first; temp; temp = temp->below)
            {
                msp->last = temp;
            }
        }
        if (flag & INS_BELOW) // we insert in our layer at last position, so we have lowest priority in this layer to be shown
        {
            // check if we want to insert a system layer 0 object, we can easy insert this in last position
            if (op->layer == MSP_SLAYER_SYSTEM)
            {
                op->above = msp->last; // we point now on (old) last object
                msp->last->below = op; // and this (old) last object points back to us
                msp->last = op; // now we are last object
            }
            else
            {
                // This is logic to speed up the loop around MSP_SLAYER_ITEMA (player items).
                // We avoid to search endless stacks of player items dropped somewhere (mainly in apartment).
                // To find our layer, we search from end if we are layer 0-3, we search from start if we are above layer 3.
                if (op->layer <= MSP_SLAYER_ITEMA)
                {
                    for (temp = msp->last; temp; temp = temp->above)
                    {
                        if (temp->layer >= op->layer) break;
                    }
                }
                else
                {
                    for (temp = msp->first; temp; temp = temp->below)
                    {
                        // here we must search the whole layer, till we find the end of this layer,
                        // but it's still faster, than to search a full MSP_SLAYER_ITEMA
                        if (temp->layer < op->layer) break;
                    }
                    // here we need 3 adjustments, first we searched one to far, to use following insert "behind" logic
                    // We need to adjust this, and if our match is first place, we need to NULL temp, so we want first place
                    // If we didn't find anything, this means we want last place.
                    if (temp)
                    {
                        if (temp->above)
                        {
                            temp = temp->above; // we want behind this
                        }
                        else
                        {
                            temp = NULL; // we want first place
                        }
                    }
                    else
                    {
                        temp = msp->last; // we want last place
                    }
                }

                if (temp) // we have a match, sort new item behind this
                {
                    if (msp->last == temp) // they want us behind the last item, connect 2 items
                    {
                        msp->last = op; // we take last place
                    }
                    else // they want us between 2 items, connect 3 items
                    {
                        op->below = temp->below; // we point where item before us points
                        op->below->above = op; // and this item behind us points back to us
                    }
                    op->above = temp; // we point in both situation to item before us
                    temp->below = op; // item before us points to us
                }
                else // they want us first place, then insert our item at start
                {
                    op->below = msp->first; // we point to old first item
                    msp->first->above = op; // and this to us
                    msp->first = op; // now we are first
                }
            }
        }
        else // default mode - we insert in our layer at first position, so we have highest priority in this layer to be shown
        {
            // check if we are a highest layer object, we can easy insert this in first position
            if (op->layer == MSP_SLAYER_EFFECT) // MSP_SLAYER_NROF-1 this is more compatible to future changes, other is one operation less
            {
                op->below = msp->first; // we point now on (old) first object
                msp->first->above = op; // and this (old) first object points back to us
                msp->first = op; // now we are first object
            }
            else
            {
                // This is logic to speed up the loop around MSP_SLAYER_ITEMA (player items).
                // We avoid to search endless stacks of player items dropped somewhere (mainly in apartment).
                // To find our layer, we search from start if we are layer 3-X, we search from end if we are below layer 3.
                if (op->layer >= MSP_SLAYER_ITEMA)
                {
                    for (temp = msp->first; temp; temp = temp->below)
                    {
                        if (temp->layer <= op->layer) break;
                    }
                }
                else
                {
                    for (temp = msp->last; temp; temp = temp->above)
                    {
                        // here we must search the whole layer, till we find the start of this layer,
                        // but it's still faster, than to search a full MSP_SLAYER_ITEMA
                        if (temp->layer > op->layer) break;
                    }

                    // Here we need 3 adjustments, first we searched one to far to use following insert "before" logic
                    // We need to adjust this, and if our match is last place, we need to NULL temp, so we want last place
                    // If we didn't find anything, this means we want first place.
                    if (temp)
                    {
                        if (temp->below)
                        {
                            temp = temp->below; // we want before this
                        }
                        else
                        {
                            temp = NULL; // we want last place
                        }
                    }
                    else
                    {
                        temp = msp->first; // we want first place
                    }
                }

                if (temp) // we have a match, sort new item before this
                {
                    if (msp->first == temp) // they want us before the first item, connect 2 items
                    {
                        msp->first = op; // we take first place
                    }
                    else // they want us between 2 items, connect 3 items
                    {
                        op->above = temp->above; // we point, where item behind us points
                        op->above->below = op; // and this item before us points to us
                    }
                    op->below = temp; // we point in both situation to item behind us
                    temp->above = op; // item behind us points to us
                }
                else // they want us last place, then insert our item at end
                {
                    op->above = msp->last; // we point to old first item
                    msp->last->below = op; // and this to us
                    msp->last = op; // now we are last
                }
            }
        }
    }

#ifdef INSERT_OB_IN_MAP_DEBUG
    LOG(llevInfo, "DONE INSERT %s\n",STRING_OBJ_NAME(op));
    if (msp->first) LOG(llevInfo, "msp->first = %s layer %d | ", STRING_OBJ_NAME(msp->first), msp->first->layer);
    if (msp->last) LOG(llevInfo, "msp->last = object %s layer %d\n", STRING_OBJ_NAME(msp->last), msp->last->layer);
    counter = 0;
    for (temp = msp->first; temp; temp = temp->below)
    {
        LOG(llevInfo, "->%d. %s layer %d\n", ++counter, STRING_OBJ_NAME(temp), temp->layer);
        if(temp->below) LOG(llevInfo, "-->below : %s layer %d\n", STRING_OBJ_NAME(temp->below), temp->below->layer);
        if(temp->above) LOG(llevInfo, "-->above : %s layer %d\n", STRING_OBJ_NAME(temp->above), temp->above->layer);

        if(temp->above == temp) exit(EXIT_FAILURE);
    }
#endif

    /* lets set some specials for our players
     * we adjust the ->player map variable and the local
     * map player chain.
     */
    if (op->type == PLAYER)
    {
        player_t *pl = CONTR(op);

        /* Bug #000120, Make sure we have a valid player object here */
        if(!pl)
        {
            LOG(llevBug, "BUG:: %s:insert_ob_in_map(): Player object %s[%d] without controller in map %s\n",
                __FILE__, STRING_OBJ_NAME(op), TAG(op),
                STRING_MAP_PATH(op->map));
            op->type = DEAD_OBJECT;
        }
        else
        {
            if (op->map->player_first)
            {
                CONTR(op->map->player_first)->map_below = op;
                pl->map_above = op->map->player_first;
            }

            op->map->player_first = op;
            pl->update_los = 1;
            MAP_SET_PLAYER_MAP_INFO_CURRENT(pl);
        }
    }

    if (op->layer > MSP_SLAYER_UNSLICED)
    {
        msp_rebuild_slices_with(msp, op);
    }

    /* On map load this is done once per msp after all insertions. */
    if (op->map->in_memory != MAP_MEMORY_LOADING)
    {
        uint32 mask = 0;

        /* Is inserted object msp-significant? If so, add to msp->flags. */
        MSP_UPDATE(mask, op);
        msp->flags |= msp->floor_flags | mask;
        msp->move_flags = msp->floor_terrain; // FIXME
        OBJECT_UPDATE_INS(op);

        if (op->glow_radius)
        {
            adjust_light_source(msp, op->glow_radius);
        }
    }

    /* See if op moved between maps */
    if(op->speed)
    {
        if(op->map != old_map)
        {
            // LOG(llevDebug, "Object moved between maps: %s (%s -> %s)\n", STRING_OBJ_NAME(op), STRING_MAP_PATH(old_map), STRING_MAP_PATH(op->map));
            activelist_remove_inline(op);
        }

        activelist_insert_inline(op);
    }

    /* Help pets to catch up if player entered another mapset or
     * went too far away */
    if (op->type == PLAYER)
    {
        if (op->map != old_map &&
            CONTR(op)->pets)
        {
            pets_follow_owner(op);
        }
    }
    /* For exits we NULL ->race, which is the destination path. This forces it
     * to be recalculated next time the exit is used. Which means that an
     * inherited exit can be moved to a different (status) map and still
     * function correctly as an exit. */
    else if (op->type == EXIT ||
             op->type == TELEPORTER ||
             op->type == PIT ||
             op->type == TRAPDOOR)
    {
        SHSTR_FREE(op->race);
    }

    /* check walk on/fly on flag if not canceled AND there is some to move on.
     * Note: We are first inserting the WHOLE object/multi arch - then we check all
     * part for traps. This ensures we don't must do nasty hacks with half inserted/removed
     * objects - for example when we hit a teleporter trap.
     * Check only for single tiles || or head but ALWAYS for heads.
     */
    if (!(flag & INS_NO_WALK_ON) &&
        !op->head &&
        (op->more ||
         (msp->flags & (MSP_FLAG_FLY_ON | MSP_FLAG_WALK_ON))))
    {
        if (move_check_on(op, originator, 0) == MOVE_RETURN_DESTROYED)
        {
            return NULL;
        }
    }

    return op;
}

/* this function inserts an object in the map, but if it
 *  finds an object of its own type, it'll remove that one first.
 *  op is the object to insert it under:  supplies x and the map.
 */
void replace_insert_ob_in_map(char *arch_string, object_t *op)
{
    map_t *m = op->map;
    sint16 x = op->x,
           y = op->y;
    msp_t  *msp = MSP_KNOWN(op);
    object_t *this, *next;

    /* Search for itself and remove any old instances */
    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if (!strcmp(this->arch->name, arch_string)) /* same archetype */
        {
            remove_ob(this); /* no move off here... should be ok, this is a technical function */
        }
    }

    /* Insert a replacement. */
    this = get_archetype(arch_string);
    this->x = x;
    this->y = y;
    insert_ob_in_map(this, m, op, 0);
}

/*
 * get_split_ob(ob,nr) splits up ob into two parts.  The part which
 * is returned contains nr objects, and the remaining parts contains
 * the rest (or is removed and freed if that number is 0).
 * On failure, NULL is returned.
 */

object_t * get_split_ob(object_t *orig_ob, uint32 nr)
{
    object_t *newob, *tmp, *next, *event;

    if (orig_ob == NULL)
        return NULL;

    if (orig_ob->nrof < nr)
    {
        LOG(llevDebug, "get_split_ob(): There are only %d %ss.", orig_ob->nrof ? orig_ob->nrof : 1, STRING_OBJ_NAME(orig_ob));
        return NULL;
    }

    if (orig_ob->env == NULL && orig_ob->map && orig_ob->map->in_memory != MAP_MEMORY_ACTIVE)
    {
        LOG(llevDebug, "get_split_ob(): Tried to split object whose map is not in memory.\n");
        return NULL;
    }

    newob = get_object();
    copy_object(orig_ob, newob);

    /* Gecko: copy inventory (event objects)  */
    // if we split items with event objects in, we need to copy this event objects also to the new object
    FOREACH_OBJECT_IN_OBJECT(tmp, orig_ob, next)
    {
        if (tmp->type == TYPE_EVENT_OBJECT)
        {
            event = get_object();
            copy_object(tmp, event);
            insert_ob_in_ob(event, newob);
        }
        // bebeniss buff system on stackables would fail on split
    }

    newob->nrof = nr;

    (void)decrease_ob_nr(orig_ob, nr);

    return newob;
}

/*
 * decrease_ob_nr(object, number) decreases a specified number from
 * the amount of an object.  If the amount reaches 0, the object
 * is subsequently removed and freed.
 *
 * Return value: 'op' if something is left, NULL if the amount reached 0
 */

object_t * decrease_ob_nr(object_t *op, uint32 i)
{
    if (i == 0) // objects with op->nrof require this check. // some more info why this is needed would be nice.
    // why should someone call decrease_ob_nr by 0? also we don't handle i <= 0
    {
        return op;
    }
    else if (i > op->nrof) // can't decrease more than we have
    {
        i = op->nrof;
    }

    /* If object is already removed everything is already handled elsewhere. */
    if (!QUERY_FLAG(op, FLAG_REMOVED))
    {
        if (op->env)
        {
            if (i < op->nrof) // remove partially (decrease a stack)
            {
                op->nrof -= i;
                uint16 flags = UPD_NROF;

                if (!QUERY_FLAG(op, FLAG_SYS_OBJECT))
                {
                    RegrowBurdenTree(op, i, -1);
                    fix_player_weight(is_player_inv(op->env));
                    flags |= UPD_WEIGHT;
                    // todo we need a fix_player_weight here?
                    // todo also there is some asyncronity in weight status changes when using sa mode between
                }

                OBJECT_UPDATE_UPD(op, flags);
            }
            else // remove all (remove object)
            {
                remove_ob(op);
                op->nrof = 0; // need to be done after remove_ob so RegrowBurdenTree can calc weight of op
            }
        }
        else // if (op->map)
        {
            // instead of remove nrof, we remove and reinsert op?
            // this triggers a second call to merge_ob including a call to can_merge
            op->nrof -= i;
            remove_ob(op);
            move_check_off(op, NULL, MOVE_FLAG_VANISHED);

            if (op->nrof) // something to reinsert?
            {
                insert_ob_in_map(op, op->map, op, 0);
            }
        }
    }

    if (op->nrof)
    {
        return op;
    }
    else
    {
        return NULL;
    }
}

// Everywhere, we have this massiv overloaded functions, want to handle a ton of different situations.
// In insert_ob_in_ob we see, how extrem this could be for performance.
// Better have some redundant code and two functions is this situation.
// Loading maps and players is costly, so why also slow this process down to handle non loading related insert logics?

// this is split of insert_ob_in_ob especially for loader
// loader is only calling this from one place, when loading containers
// this call is save, so op and where can't be NULL
object_t *loader_insert_ob_in_ob(object_t *op, object_t *where)
{
    // skip op and where NULL check
    // FLAG_REMOVED is not a flag saved or loaded by loader
    // loader starts with new initialised objects, where objects start with FLAG_REMOVED == "true"
    // so we can skip FLAG_REMOVED check
    // I keep the 3 other sanity checks, could be they are partially unnessary, because loader checks them too
    if (op->more)
    {
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert multipart %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));

        return NULL; // loader want for sure know about this
    }
    else if (where->head)
    {
        where = where->head;
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert %s[%d] in multipart's body, redirecting to head %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op), STRING_OBJ_NAME(where),
            TAG(where));
    }
    if (op->nrof == 0 && QUERY_FLAG(op, FLAG_CAN_STACK))
    {
        LOG(llevInfo, "Info:: %s:insert_ob_in_ob(): Called with FLAG_CAN_STACK on nrof 0 for %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));
        // I want to log this, if this is common practice or a rar situation, if so we should log it as llevBug
        return NULL;
    }

    // skip all on the fly value reset
    // we coming from loader, where objects starting clean initialised and values get loaded after in
    // so we have no old map, above, below pointers

    op->env = where;

#ifdef POSITION_DEBUG
    op->ox = 0;
    op->oy = 0;
#endif

    // cleaning x/y before inserting in other objects costs some extra time, but saves parsing time when saving/loading player/apartment/maps
    // op->x = 0;
    // op->y = 0;
    // I deactivated this, our current active player base should be cleaned enough
    // if we have a big revival of older players, we can activate this cleaning again
    // we also still have this cleaning activ on non loader inserts

    // I skip the merge logic during loading, checking each object if it can merge is expensive
    // normally in 99,99...% when we insert in envs for map loading or player loading there should be no situation to merge
    // it can only be a bad map definition or a merge bug at running time saved to player or apartment
    // to work again such rar situation with testing all inserts if they can merge is crazy
    // players can clean such bugs and merge on their own by simple droping/picking up
    // bugs in maps need to be notifed, so a mapmaker can fix this
    // loader gains a lot speed here, if we skip the merge check

    CLEAR_FLAG(op, FLAG_REMOVED); // !!! this is important to clear !!!
    // all new initialised objects are flagged by default with FLAG_REMOVED == "true"
    // missing this clean would wipe out all player data during loading and also would not load container and mobs on maps
    SET_FLAG(op, FLAG_INSERTED);
    if (where->inv == NULL) // no other item in where
    {
        // link us as first item in where
        where->inv = op;
    }
    else
    {
        // link us before the old first item in where
        op->below = where->inv;
        op->below->above = where->inv = op;
    }

    // we can skip activelist_remove_inline reset

    /* For event objects set the new env's event flags. */
    if (op->type == TYPE_EVENT_OBJECT)
    {
        if (op->subtype >= 1)
        {
            where->event_flags |= PLUGIN_EVENT_FLAG(op->subtype);
        }
    }
    /* For normal or item quest triggers being inserted into a container set
     * the container's event flag. */
    else if (op->type == TYPE_QUEST_TRIGGER)
    {
        if ((op->subtype == SUBTYPE_QUEST_TRIGGER_NORMAL ||
             op->subtype == SUBTYPE_QUEST_TRIGGER_ITEM) &&
             where->type == CONTAINER)
        {
            where->event_flags |= PLUGIN_EVENT_FLAG(PLUGIN_EVENT_SPECIAL_QUEST);
        }
    }

    // loader uses sum_weight logic to calc weight for envs each time a container is full loaded
    // also loader is probably in FLAG_NO_FIX_PLAYER mode, if not would be pain for cpu
    // so no need to check this flag and simply don't call fixplayer
    // also no need to call update client, for each object we are inserting during loading.
    // why do we need client update, when we are in loader mode?
    // in most cases for sure not and it would be only a waste of cpu ticks
    // if we have special situations where loader is used to insert content in player linked containers and a client update is needed
    // the calls there should trigger a client update
    // it's like in 1 of a several thousands calls we perhaps need this and then someone is saying:
    // "ok then let's do this for all x k objects to be save we trigger it on the one"
    // atm I also don't see situations, where we directly load in an object in a container/player
    // we use loader to generate objects with to parse strings, but don't load them directly.
    // also the insert_ob_in_ob is only called from loader directly when we load content from container.
    // in all other situations, we parse an object and insert it outside loading
    // map loading and player loading insert their parsed object on their own
    // map loading NEVER need a client update, because no other player can't be in an unloaded map
    // player loading needs an update client for other players at same spot, but thats done outside loader

    // update_ob_speed(op); // this is also done during loading when reaching an "end" command
    // also its not needed for arches and artifact loading, its only needed for "living" objects
    return op;
}

// macro to call insert_ob_in_ob with a fix_object behind, compatible to FIX_OBJECT macro in global.h
// object, where, message
#ifdef DEBUG_FIX_OBJECT
    #define INSERT_OB_IN_OB_FIX(_o_, _w_, _m_) insert_ob_in_ob(_o_, _w_); \
    fix_object(_o_, _w_, _m_);
#else
    #define INSERT_OB_IN_OB_FIX(_o_, _w_, _f_) insert_ob_in_ob(_o_, _w_); \
    fix_object(_o_, _w_);
#endif

// insert op in where
// return op or NULL (op can have different nrof after merged)
object_t *insert_ob_in_ob(object_t *op, object_t *where)
{
    map_t    *map;
    object_t *merged;

    if (op == NULL)
    {
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert nothing!\n", __FILE__);
        return NULL;
    }
    else if (where == NULL)
    {
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert %s[%d] in nowhere!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));
        return op;
    }
    if (!QUERY_FLAG(op, FLAG_REMOVED))
    {
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert non-removed %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));
        return NULL; // I changed the return to error code, lets check if this makes compatible problems
    }
    else if (op->more)
    {
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert multipart %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));

        return NULL; // I changed the return to error code, lets check if this makes compatible problems
    }
    else if (where->head)
    {
        where = where->head;
        LOG(llevBug, "BUG:: %s:insert_ob_in_ob(): Attempt to insert %s[%d] in multipart's body, redirecting to head %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op), STRING_OBJ_NAME(where), TAG(where));
    }

    /* A stackable object with nrof 0 is junk.
     * We do this because otherwise objects marked for removal by merge_ob()
     * can be un-removed here. */
    if (op->nrof == 0 && QUERY_FLAG(op, FLAG_CAN_STACK))
    {
        LOG(llevInfo, "Info:: %s:insert_ob_in_ob(): %s[%d] with FLAG_CAN_STACK and nrof 0! Skip insert in %s[%d]!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op), STRING_OBJ_NAME(where), TAG(where));
        // I want to log this, if this is common practice or a rar situation.
        // looks like this is more a situation a map maker is working unclean, so not good to log this as a llevBug.
        // to find map name, find highest env and check if it is in a map
        object_t *tmp;
        for (tmp = where; tmp->env != NULL; tmp = tmp->env);
        if (tmp->map)
        {
            LOG(llevInfo, "Info:: %s:insert_ob_in_ob(): map: %s, path %s!\n", tmp->map->name, tmp->map->path);
        }
        return NULL;
    }

    /* Sort out the revised object chain. */
    // thats so clean code
    // at other place, when we have removed our item from a map, we let the ob->map pointer untouched
    // so we can use it here as a flag to remove it later from activelist
    // but we need first to remember this flag-map-pointer
    // because we need to NULL it before calling merge
    // then we can later do the activelist_remove_inline(op) if we are flagged

    map = op->map; // if op was removed from a map op->map != NULL
    // remember map, we need this only as addionally flag. objects with speed and map need to be removed from activelist
    op->map = NULL; // op->map must be nulled for merge_ob()
    op->env = where;
    op->above = op->below = NULL;
#ifdef POSITION_DEBUG
    op->ox = 0;
    op->oy = 0;
#endif

    // cleaning x/y before inserting in other objects costs some extra time, but saves parsing time when saving/loading player/apartment/maps
    op->x = 0;
    op->y = 0;

    // merge uses twisted logic
    // when found a match it's adding his nrof to our op and deleting his match
    // so because of the remove_ob call in merge_ob when "merging", we would produce unnecessary FIX calls
    if (QUERY_FLAG(op, FLAG_NO_FIX_OBJECT)) // an outer function is in control of this flag
    {
        merged = merge_ob(op, NULL); // returns op or NULL
    }
    else // prevent a FIX
    {
        SET_FLAG(op, FLAG_NO_FIX_OBJECT);
        merged = merge_ob(op, NULL); // returns op or NULL
        CLEAR_FLAG(op, FLAG_NO_FIX_OBJECT);
    }

    // we use merged only as flag, when merged, the call to RegrowBurdenTree() was done in merge_ob
    // when not merged, we need to call the RegrowBurdenTree() inside here
    // merge is also manipulating directly nrof of op and is calling an OBJECT_UPDATE_UPD

    CLEAR_FLAG(op, FLAG_REMOVED);
    SET_FLAG(op, FLAG_INSERTED);

    if (where->inv == NULL) // no other item in where
    {
        // link us as first item in where
        where->inv = op;
    }
    else
    {
        // link us before the old first item in where
        op->below = where->inv;
        op->below->above = where->inv = op;
    }

    /* See if op moved between maps/containers. */
    // remove op with speed and map from activelist
    if (op->speed && map)
    {
        activelist_remove_inline(op);
    }

    /* For event objects set the new env's event flags. */
    if (op->type == TYPE_EVENT_OBJECT)
    {
        if (op->subtype >= 1)
        {
            where->event_flags |= PLUGIN_EVENT_FLAG(op->subtype);
        }
    }
    /* For normal or item quest triggers being inserted into a container set
     * the container's event flag. */
    else if (op->type == TYPE_QUEST_TRIGGER)
    {
        if ((op->subtype == SUBTYPE_QUEST_TRIGGER_NORMAL ||
             op->subtype == SUBTYPE_QUEST_TRIGGER_ITEM) &&
             where->type == CONTAINER)
        {
            where->event_flags |= PLUGIN_EVENT_FLAG(PLUGIN_EVENT_SPECIAL_QUEST);
        }
    }

    // call RegrowBurdenTree only when not done in merge and for non system objects
    if (!merged && !QUERY_FLAG(op, FLAG_SYS_OBJECT))
        RegrowBurdenTree(op, op->nrof, 1); // update weight of ->env

    update_ob_speed(op); // this is update_ob_speed on op, FIX_PLAYER or fix_player_weight do this on player
    OBJECT_UPDATE_INS(op); // for system objects probably not needed for players, but could be sa is linked to

    if (!QUERY_FLAG(op, FLAG_NO_FIX_OBJECT)) // an outer function is in control of this flag
    {
        FIX_OBJECT(op, where, "insert_ob_in_ob");
    }

    return op;
}

/* present_arch(arch, map, x, y) searches for any objects with
 * a matching archetype at the given map and coordinates.
 * The first matching object is returned, or NULL if none. */
object_t *present_arch(archetype_t *at, map_t *m, sint16 x, sint16 y)
{
    msp_t *msp = MSP_GET2(m, x, y);
    object_t   *this,
             *next;

    if (!msp)
    {
        return NULL;
    }

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if (this->arch == at)
        {
            return this;
        }
    }

    return NULL;
}

/* present(type, map, x, y) searches for any objects with
 * a matching type variable at the given map and coordinates.
 * The first matching object is returned, or NULL if none. */
object_t *present(unsigned char type, map_t *m, sint16 x, sint16 y)
{
    msp_t *msp = MSP_GET2(m, x, y);
    object_t   *this,
             *next;

    if (!msp)
    {
        LOG(llevBug, "BUG:: %s/present(): outside map!\n", __FILE__);
        return NULL;
    }

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if (this->type == type)
        {
            return this;
        }
    }

    return NULL;
}

/* present_in_ob(type, object) searches for any objects with
 * a matching type variable in the inventory of the given object.
 * The first matching object is returned, or NULL if none. */
object_t *present_in_ob(unsigned char type, object_t *op)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->type == type)
        {
            return this;
        }
    }

    return NULL;
}

/* present_arch_in_ob(archetype, object) searches for any objects with
 * a matching archetype in the inventory of the given object.
 * The first matching object is returned, or NULL if none. */
object_t *present_arch_in_ob(archetype_t *at, object_t *op)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->arch == at)
        {
            return this;
        }
    }

    return NULL;
}

/* present_arch_in_ob_temp(archetype, object) searches for any objects with
 * a matching archetype in the inventory of the given object which
 * has the flag FLAG_IS_USED_UP set.
 * The first matching object is returned, or NULL if none. */
object_t *present_arch_in_ob_temp(archetype_t *at, object_t *op)
{
    object_t *this,
           *next;

    FOREACH_OBJECT_IN_OBJECT(this, op, next)
    {
        if (this->arch == at &&
            QUERY_FLAG(this, FLAG_IS_USED_UP))
        {
            return this;
        }
    }

    return NULL;
}

/* GROS - Creates an object using a string representing its content.         */
/* Basically, we save the content of the string to a temp file, then call    */
/* load_object on it. I admit it is a highly inefficient way to make things, */
/* but it was simple to make and allows reusing the load_object function.    */
/* Remember not to use load_object_str in a time-critical situation.         */
/* Also remember that multiparts objects are not supported for now.          */
/* Rewritten to read the object definition from a string as the name suggests
 * rather than a file (uses LO_MEMORYMODE), which should avoid the above speed
 * issues and potential problems with the file being overwritten by a
 * concurrent call to load_object_str() (ie, via scripts using
 * game:LoadObject()). Also, multipart object loading is supported in Dai.
 * -- Smacky 20090314 */

object_t *load_object_str(char *obstr)
{
    object_t *ob;

    // check for a valid "arch...\nend" block
    if (strncmp(obstr, "arch ", 5) || strcmp(obstr + strlen(obstr) - 4, "\nend"))
    {
        LOG(llevBug, "BUG:: %s/load_object_str(): invalid form of object definition string: >%s<\n", __FILE__, obstr);
        return NULL;
    }

    ob = get_object();
    if (!load_object(ob, PARSE_OBJECT_STR, obstr, NULL, PARSE_SPECIAL_FIX, 0))
    {
        LOG(llevBug, "BUG:: %s/load_object_str(): load_object() failed!", __FILE__);
        remove_ob(ob);
        return NULL;
    }

    // LOG(llevInfo," load completed, object=%s %s (%d - %d)\n", ob->name, ob->title, ob->item_quality, ob->item_condition);
    return ob;
}


/** Tries to locate a beacon.
 * @return the named beacon object if it was in memory,
 *         or NULL otherwise */
object_t *locate_beacon(shstr_t *id)
{
    if(id == NULL)
    {
        LOG(llevBug, "locate_beacon(NULL)\n");
        return NULL;
    }
    return (object_t *)hashtable_find(beacon_table, id);
}

/** Intializer function for TYPE_BEACON objects.
 * Ensures the beacon is added to the beacon hashtable.
 */
static void beacon_initializer(object_t *op)
{
    object_t *parent;

    /* Beacons must be unique so do not register beacons in SPAWN_POINT_MOBs */
    for (parent = op; parent->env; parent = parent->env)
    {
        if (parent->type == SPAWN_POINT_MOB)
            return;
    }

    /* No env and no map means the beacon is in a mob's loot container
     * (during the spawn process) so ignore it). */
    if (!parent->map)
        return;

    /* At this point, parent must be on a map so check its type. Beacons do not
     * get registered -- in fact, get removed -- on instance and unique maps
     * (which by their nature can have multiple examples loaded at the same
     * time for different players. */
    /* TODO Perhaps a better way would be to add
     * the instance path to the beacon name here, so beacons can be used on
     * instances and are still unique. However, an allowance for this also
     * needs to be built into locate_beacon() and I am too lazy ATM.
     * -- Smacky 20081211 */
    /*  The above would not work on uniques.
     *  -- Smacky 20090414 */
    /* It seems we are trying to remove the beacon before it has been inserted,
     * so lets not actually remove it. This means the object is still there on
     * the map, which IIMO is not great, but it is not registered as a beacon.
     * -- Smacky 20091024 */
    if (!(parent->map->status & MAP_STATUS_MULTI))
    {
        LOG(llevMapbug, "MAPBUG:: Ignoring beacon on instance (%s[%s %d %d])!\n",
            STRING_OBJ_NAME(op), STRING_MAP_PATH(parent->map), parent->x,
            parent->y);
        //remove_ob(op);
        return;
    }

#ifdef DEBUG_BEACONS
    LOG(llevDebug, "DEBUG:: %s/beacon_initializer(): Initializing beacon (%s[%d])!\n",
        __FILE__, STRING_OBJ_NAME(op), TAG(op));
#endif

    if (op->custom_attrset)
    {
        LOG(llevMapbug, "MAPBUG:: Ignoring second initialization of single beacon (%s[%s %d %d])!\n",
            STRING_OBJ_NAME(op), STRING_MAP_PATH(parent->map), parent->x,
            parent->y);
        return;
    }
    else if (!op->name ||
             op->name == shstr_cons.beacon_default)
    {
        LOG(llevMapbug, "MAPBUG:: Ignoring initialization of beacon with NULL/default name (%s[%s %d %d])!\n",
            STRING_OBJ_NAME(op), STRING_MAP_PATH(parent->map), parent->x,
            parent->y);
        return;
    }

    /* Store original name in the attrset, so that a name change doesn't mess
     * things up */
    op->custom_attrset = (void *)op->name;
    shstr_add_refcount(op->name);

    if (!hashtable_insert(beacon_table, op->custom_attrset, op))
    {
        /* Replace existing entry TODO: speed up with hashtable_replace() or
         * something similar */
#ifdef DEBUG_BEACONS
        LOG(llevDebug, "DEBUG:: %s/beacon_initializer(): Replacing already registered beacon (%s[%d])!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));
#endif
        hashtable_erase(beacon_table, op->custom_attrset);
        hashtable_insert(beacon_table, op->custom_attrset, op);
    }
}

static void monster_initializer(object_t *op)
{
    /* We only want to initialize monsters inside objects here. Monsters on maps
     * are handled by map.c:map.c/LoadObjects() after they have been inserted onto the map */
    if (op->env)
        FIX_MONSTER(op, "monster_initializer");
}

/** Initialize the table of object initializers. */
void init_object_initializers()
{
    object_initializers[TYPE_BEACON] = beacon_initializer;
    object_initializers[MONSTER] = monster_initializer;
}

/* Returns the next object in the local object tree (according to mode and
 * root) of op which matches.
 * An object matches when it has the specified type.
 * A local object tree is defined as *up to* all the ancestors, descendants,
 * and siblings of op. This scope is modified according to mode and root.
 * If mode == FNO_MODE_INV_ONLY, only the immediate inventory of op is
 * included.
 * If mode == FNO_MODE_CONTAINERS, the inventories of all CONTAINER type
 * descendants is included as well.
 * If mode == FNO_MODE_ALL, the inventories of all descendants, regardless of
 * type, is included.
 * If root == NULL, all ancestors below the 'natural' root are included.
 * If root != NULL, only ancestors below the specified root are included.
 * The natural root is the ancestor which is on a map (the assumption is that
 * players and monsters must always be directly on a map, not in an
 * environment). */
object_t *find_next_object(object_t *op, uint8 type, uint8 mode, object_t *root)
{
    object_t *next;

#ifdef DEBUG_FNO
    LOG(llevDebug, "DEBUG:: %s/find_next_object(%s[%d], %d, %d, %s[%d]):",
        __FILE__,
        STRING_OBJ_NAME(op), TAG(op), type,
        mode, STRING_OBJ_NAME(root), TAG(root));
#endif

    next = op;

    do
    {
        if (next->inv &&
            ((mode == FNO_MODE_CONTAINERS &&
              (next->type == PLAYER ||
               next->type == MONSTER ||
               next->type == CONTAINER ||
               next->type == SPAWN_POINT_MOB)) ||
             mode == FNO_MODE_ALL))
        {
            next = next->inv;
#ifdef DEBUG_FNO
            LOG(llevDebug, "\n v");
#endif
        }
        else if (next->env && !next->below)
        {
            object_t *tmp = NULL;

            while (!tmp && next->env)
            {
                if (next == root)
                    break;
                next = next->env;
                tmp = (next->env) ? next->below : NULL;
#ifdef DEBUG_FNO
                LOG(llevDebug, "\n ^ %s[%d]",
                    STRING_OBJ_NAME(next), TAG(next));
#endif
            }

            if (next != root)
            {
                next = tmp;

                if (mode != FNO_MODE_ALL)
                    while (next && QUERY_FLAG(next, FLAG_SYS_OBJECT))
                        if (root && (next = next->below) == root)
                            break;
            }
#ifdef DEBUG_FNO
            LOG(llevDebug, "->");
#endif
        }
        else
        {
            if ((next = next->below) != root)
            {
                if (mode != FNO_MODE_ALL)
                    while (next && QUERY_FLAG(next, FLAG_SYS_OBJECT))
                        if ((next = next->below) == root && root)
                            break;
            }
#ifdef DEBUG_FNO
            LOG(llevDebug, " >");
#endif
        }

        if (next)
        {
#ifdef DEBUG_FNO
            LOG(llevDebug, " %s[%d]",
                STRING_OBJ_NAME(next), TAG(next));
#endif

            if (root && (next == root || next == root->env))
            {
#ifdef DEBUG_FNO
                LOG(llevDebug, " ROOT!\n");
#endif
                next = NULL;
            }
            else if (!type || next->type == type)
            {
#ifdef DEBUG_FNO
                LOG(llevDebug, " MATCHES!\n");
#endif
                break;
            }
        }
        else
        {
#ifdef DEBUG_FNO
            LOG(llevDebug, " NULL!\n");
#endif
        }
    }
    while (next);

    return next;
}

/* If item's original stats are not already saved, save them to a new buff_force.
 * If they are already saved, revert item to its original state. */
// When we do this and save original stats for our buffs, we undo each item changes from outside our buff system, when we call buff_fix_stats.
// This means, we must exclude sensible attributes like condition or quality to not to destroy smith logics.
// Also this buff logic is a bad boy, when we want to change an item attribute permanent for some reasons.
// In this situation we would have to do first a buff_reset stats, then delete our buff copy, then made our change on item we want permanent, then call a new buff_fix_stats
// So current buff system is killing every easy attribute change from gm, code, script, after an item was buffed.
void buff_set_original_stats(object_t *item)
{
    object_t *from;
    object_t *to;
    object_t *inv, *next;
    int i;

    if (item == NULL || item->buffed == 0 || item->type == PLAYER)
    {
        return;
    }

    if (item->original == NULL)
    {
        FOREACH_OBJECT_IN_OBJECT(inv, item, next)
        {
            if (inv->type == BUFF_FORCE && !strcmp(inv->name, inv->arch->clone.name))
            {
                item->original = inv;
                break;
            }
        }
    }

    if (item->original == NULL)
    {
        to = get_archetype("buff_force");
        to = insert_ob_in_ob(to, item);

        if (to == NULL)
        {
            LOG(llevBug, "Could not create/insert original buff force\n");
            return;
        }

        item->original = to;

        from = item;
        to = item->original;
    }
    else
    {
        from = item->original;
        to = item;
    }

    to->stats.ac = from->stats.ac;
    to->stats.Cha = from->stats.Cha;
    to->stats.Con = from->stats.Con;
    to->stats.dam = from->stats.dam;
    to->stats.Dex = from->stats.Dex;
    to->stats.food = from->stats.food;
    to->stats.grace = from->stats.grace;
    to->stats.hp = from->stats.hp;
    to->stats.Int = from->stats.Int;
    to->stats.maxgrace = from->stats.maxgrace;
    to->stats.maxhp = from->stats.maxhp;
    to->stats.maxsp = from->stats.maxsp;
    to->stats.Pow = from->stats.Pow;
    to->stats.sp = from->stats.sp;
    to->stats.Str = from->stats.Str;
    to->stats.wc = from->stats.wc;
    to->stats.Wis = from->stats.Wis;

    to->item_level = from->item_level;
    to->item_skill = from->item_skill;

    to->level = from->level;
    to->magic = from->magic;

    to->path_attuned = from->path_attuned;
    to->path_denied = from->path_denied;
    to->path_repelled = from->path_repelled;
    to->terrain_flag = from->terrain_flag;

    to->value = from->value;
    to->weapon_speed = from->weapon_speed;
    to->weight = from->weight;
    to->weight_limit = from->weight_limit;

    for (i = 0; i < NROFATTACKS; i++)
    {
        to->attack[i] = from->attack[i];
        to->resist[i] = from->resist[i];
    }
}

/* Copy stats from all BUFF_FORCEs in item's inventory to the item. */
void buff_fix_stats(object_t *item)
{
    int i = 0;
    uint32 n = 0;
    object_t *inv, *next;
    uint8 buffs = 0; // Only tracks if the object still has *any* buffs

    if (!item)
    {
        LOG(llevBug, "buff_fix_stats() called without item!\n");
        return;
    }

    if (!item->buffed)
    {
        return;
    }

    buff_set_original_stats(item);

    if (!item->original)
    {
        LOG(llevDebug, "buff_fix_stats() failed - could not revert original object\n");
        return;
     }

    FOREACH_OBJECT_IN_OBJECT(inv, item, next)
    {
        if (inv->type != BUFF_FORCE || inv == item->original)
        {
            continue;
        }

        buffs++;

        // Buff is disabled?
        if (!QUERY_FLAG(inv, FLAG_APPLIED))
        {
            continue;
        }

        n = inv->nrof;

        item->stats.ac += inv->stats.ac * n;
        item->stats.Cha += inv->stats.Cha * n;
        item->stats.Con += inv->stats.Con * n;
        item->stats.dam += inv->stats.dam * n;
        item->stats.Dex += inv->stats.Dex * n;
        item->stats.food += inv->stats.food * n;
        item->stats.grace += inv->stats.grace * n;
        item->stats.hp += inv->stats.hp * n;
        item->stats.Int += inv->stats.Int * n;
        item->stats.maxgrace += inv->stats.maxgrace * n;
        item->stats.maxhp += inv->stats.maxhp * n;
        item->stats.maxsp += inv->stats.maxsp * n;
        item->stats.Pow += inv->stats.Pow * n;
        item->stats.sp += inv->stats.sp * n;
        item->stats.Str += inv->stats.Str * n;

        item->stats.wc += inv->stats.wc * n;
        item->stats.Wis += inv->stats.Wis * n;

        item->item_level += inv->item_level;
        item->item_skill = inv->item_skill;

        item->level += inv->level;
        item->magic += inv->magic * n;

        item->path_attuned |= inv->path_attuned;
        item->path_denied |= inv->path_denied;
        item->path_repelled |= inv->path_repelled;
        item->terrain_flag |= inv->terrain_flag;

        item->value += inv->value * n;
        item->weapon_speed += inv->weapon_speed * n;
        item->weight += inv->weight * n;
        item->weight_limit += inv->weight_limit * n;

        for (i = 0; i < NROFATTACKS; i++)
        {
            item->attack[i] += inv->attack[i] * n;
            item->resist[i] += inv->resist[i] * n;
        }
    }

    // Make sure the player notices the change if they're wearing the item.
    if (item->env && QUERY_FLAG(item, FLAG_APPLIED))
    {
        // The item will have been unapplied by this point.
        //apply_object(item->env, item, AP_APPLY);
        // Only items in the root of players' inventories can be applied.
        FIX_PLAYER(item->env, "buff applied");
    }
}

/*
 * See if the item will exceed its buff limit when we add a buff.
 * This takes buff->nrof and op->max_buffs into account. Returns
 * 0 when the object cannot accept this buff, 1 when it can.
 * This does not take into account if the object has already taken
 * this buff.
 */
uint8 buff_check_limit(object_t *op, int nr)
{
    sint8 real_max = 0; // The max after considering item_quality
    sint8 buffs = 0;
    object_t *inv,
           *next;

    // -1 always means this item can never be buffed.
    if (op->max_buffs == -1)
    {
        return 0;
    }

    // Max buffs not specified so use qua/con instead.
    if (op->max_buffs == 0)
    {
        // Items with a higher condition are already powerful enough, so
        // they shouldn't be as enhanceable.
        real_max = (80 - op->item_quality) / 5;

        if (real_max <= 0)
        {
            // But give it at least 1 slot.
            real_max = 1;
        }

    } else
    {
        real_max = op->max_buffs;
    }

    FOREACH_OBJECT_IN_OBJECT(inv, op, next)
    {
        if (inv->type == BUFF_FORCE)
        {
            buffs += inv->nrof;
        }
    }

    if (buffs + nr > real_max)
    {
        return 0;
    }

    return 1;

}

object_t * buff_check_exists(object_t *item, const char *name)
{
    object_t *inv,
           *next;

    if (!item || !name)
    {
        LOG(llevDebug, "buff_check_exists() called without item or name!\n");
        return NULL;
    }

    FOREACH_OBJECT_IN_OBJECT(inv, item, next)
    {
        if (inv->type == BUFF_FORCE && strcmp(inv->name, name) == 0)
        {
            return inv;
        }
    }

    return NULL;
}

/*
 * Returns: 0 = success
 *          1 = item or buff == NULL
 *          2 = max_buffs exceeded
 *          3 = max of that particular buff exceeded
 *          4 = for whatever reason we can't put the buff in the item
 *
 * Multiple flags can be applied to better inform the user of why the buff wasn't applied.
 */
int buff_add(object_t *item, object_t *buff, short just_checking)
{
    object_t *oldbuff;
    uint8 ret = BUFF_ADD_SUCCESS;

    if (!item || !buff)
    {
        ret = BUFF_ADD_BAD_PARAMS;
        return ret; // No point in going on, only bad things will come.
    }

    // Make sure the item won't exceed its numerical buff limit.
    if (!buff_check_limit(item, buff->last_sp))
    {
        ret |= BUFF_ADD_LIMITED;
        ret &= ~BUFF_ADD_SUCCESS;
    }

    oldbuff = buff_check_exists(item, buff->name);

    if (oldbuff)
    {
        ret |= BUFF_ADD_EXISTS;

        if (oldbuff->last_sp + buff->last_sp > oldbuff->max_buffs)
        {
            ret |= BUFF_ADD_MAX_EXCEEDED;
            ret &= ~BUFF_ADD_SUCCESS;

            return ret;
        }

        // If we are actually adding the buff and it's still successful
        // Just increase the nrof since we already have the buff force.
        if (!just_checking && (ret & BUFF_ADD_SUCCESS))
        {
            oldbuff->last_sp += buff->last_sp;
        }
    } else
    {
        if (!just_checking && (ret & BUFF_ADD_SUCCESS))
        {
            buff = insert_ob_in_ob(buff, item);

            // Something has gone wrong - insert_ob_in_ob() will
            // return null if it shouldn't happen.
            if (!buff)
            {
                ret |= BUFF_ADD_NO_INSERT;
                ret &= ~BUFF_ADD_SUCCESS;
            }
        }
    }

    if ((ret & BUFF_ADD_SUCCESS) && !just_checking)
    {
        SET_FLAG(buff, FLAG_APPLIED);

        /* Copy stat boni from the buff force to the object. This uses buff
         * instead of oldbuff so that we can just merge the changes instead
         * of unmerging all and then remerging all.
         */
        item->buffed = 1;
        buff_fix_stats(item);
    }

    return ret;
}

int buff_remove(object_t *item, char *name, uint32 nrof)
{
    object_t *oldbuff;

    if (!item || !name)
    {
        return BUFF_ADD_BAD_PARAMS;
    }

    oldbuff = buff_check_exists(item, name);

    if (!oldbuff)
    {
        return BUFF_ADD_EXISTS;
    }

    decrease_ob_nr(oldbuff, (nrof > 0) ? nrof : oldbuff->nrof);

    buff_fix_stats(item);

    return BUFF_ADD_SUCCESS;
}

/* query_name() returns a pointer to a string which is the qualified name of
 * what.
 *
 * Qualified name means (often) much more than just what->name.
 *
 * If who is non-NULL then what will be named from who's perspective, where
 * appropriate.
 *
 * The article of the name has a somewhat broader, and narrower at the same
 * time, meaning than usual. article determines if we prefix the name both with
 * an article and what->nrof if this is > 1:
 *   ARTICLE_NONE means no article and no nrof.
 *   ARTICLE_INDEFINITE means the indefinite article ("a") and nrof.
 *   ARTICLE_DEFINITE means the definite article ("the") and nrof.
 *   ARTICLE_POSSESSIVE means the possessive article ("your") and nrof.
 *
 * While ARTICLE_NONE and ARTICLE_POSSESSIVE force the above, both
 * ARTICLE_INDEFINITE and ARTICLE_DEFINITE can be overridden if who is specified
 * and what is an applied item in who's inventory or who is the owner of what.
 *
 * Furthermore, the last three are overridden if what is named, in which case
 * no article but yes nrof.
 *
 * TODO: status will probably be removed and handled client-side in future.
 *
 * NOTE: Capitalisation, pluralisation and other string munging will be
 * handled client-side. */

#define QUERY_NAME_BUFFER 512 // MEDIUM_BUF * 2
char *query_name(object_t *what, object_t *who, uint32 article, uint8 status)
{
    static char   buf[5][QUERY_NAME_BUFFER];
    static uint8  n = 0;
    char         *cp;
    char         *pos; // position to write next text in buffer
    int           val; // how many chars sprintf has written (-1 error, we ignore here)

    if (!what)
    {
        return ">NONAME<";
    }

    /* We use 5 alternating static buffers to hold the qualified name. This
     * means we can have up to 5 query_name()s in the same format string
     * (which should be ample; I think the most currently used is 3). */
    *(cp = buf[(n = (n + 1) % 5)]) = '\0';
    pos = cp;
    val = 0;

    /* A bound egoitem will override any or no article with its emphasised egoname. */
    if (what->egomode > 0 &&
        what->type != PLAYER &&
        what->type != MONSTER)
    {
        if (what->egomode == EGOITEM_MODE_PLAYER || what->egomode == EGOITEM_MODE_FUN)
        {
            val = sprintf(pos, "|%s's| ", STRING_SAFE(what->egoname));
        }
        else if (what->egomode == EGOITEM_MODE_ACCOUNT)
        {
            val = sprintf(pos, "|ACCOUNT%s's| ", STRING_SAFE(what->egoname));
        }
        else
        {
            val = sprintf(pos, "~%s%s's~ ",
                (what->egoname == shstr_cons.any) ? "any" : STRING_SAFE(what->egoname),
                (what->egomode == EGOITEM_MODE_GUILD) ? " Guild" : " Clan");
        }
    }
    else if (article != ARTICLE_NONE &&
        !QUERY_FLAG(what, FLAG_IS_NAMED))
    {
        /* Possessive. */
        if (article == ARTICLE_POSSESSIVE ||
            who &&
            (what->env == who &&
             QUERY_FLAG(what, FLAG_APPLIED) ||
             get_owner(what) == who))
        {
            val = sprintf(pos, "your ");
        }
        /* Indefinite. */
        else if (article == ARTICLE_INDEFINITE)
        {
            val = sprintf(pos, "a ");
        }
        /* Definite. */
        else // if (article == ARTICLE_DEFINITE)
        {
            val = sprintf(pos, "the ");
        }
    }
    if (val > 0) pos += val;

    /* Quantity if > 1 (ie, don't call with article = 1 if what->nrof > 1). */
    if (article != ARTICLE_NONE &&
        what->nrof > 1)
    {
        val = sprintf(pos, "%u ", what->nrof);
        if (val > 0) pos += val;
    }

    if (what->subtype == ARROW &&
        what->type == MISC_OBJECT) /* special neutralized arrow! */
    {
        val = sprintf(pos, "broken ");
        if (val > 0) pos += val;
    }

    if(!QUERY_FLAG(what, FLAG_IS_NAMED)) /* named items has no prefix */
    {
        const char *prefix;

        /* add the item race name */
        if ((what->type != PLAYER &&
             what->type != MONSTER &&
             what->type != SPAWN_POINT_MOB &&
             what->type != TYPE_BASE_INFO) &&
            (prefix = item_race_table[what->item_race].name) != "")
        {
            val = sprintf(pos, "%s", prefix);
            if (val > 0) pos += val;
        }

        /* we add the real material name as prefix. Because real_material == 0 is
         * "" (clear string) we don't must check item types for adding something here
         * or not (artifacts for example has normally no material prefix) */
        if (what->material_real > 0 &&
            QUERY_FLAG(what, FLAG_IDENTIFIED) &&
            (prefix = material_real[what->material_real].name) != "")
        {
            val = sprintf(pos, "%s", prefix);
            if (val > 0) pos += val;
        }
    }

    /* Special cases. */
    if (what->type == PLAYER)
    {
        player_t * pl = CONTR(what);

        val = sprintf(pos, "|%s", STRING_OBJ_NAME(what));
        if (val > 0) pos += val;

        if (what->title)
        {
            val = sprintf(pos, " %s", what->title);
            if (val > 0) pos += val;
        }

        if (pl->gmaster_mode)
        {
            if ((pl->gmaster_mode & GMASTER_MODE_SA))
            {
                val = sprintf(pos, "[%s]", "SA");
                if (val > 0) pos += val;
            }
            else if ((pl->gmaster_mode & GMASTER_MODE_MM))
            {
                val = sprintf(pos, "[%s]", "MM");
                if (val > 0) pos += val;
            }
            else if ((pl->gmaster_mode & GMASTER_MODE_MW))
            {
                val = sprintf(pos, "[%s]", "MW");
                if (val > 0) pos += val;
            }
            else if ((pl->gmaster_mode & GMASTER_MODE_GM))
            {
                val = sprintf(pos, "[%s]", "GM");
                if (val > 0) pos += val;
            }
            else if ((pl->gmaster_mode & GMASTER_MODE_VOL))
            {
                val = sprintf(pos, "[%s]", "VOL");
                if (val > 0) pos += val;
            }
        }

        val = sprintf(pos, "|");
        if (val > 0) pos += val;
        if (pos >= cp + QUERY_NAME_BUFFER)
            LOG(llevError, "ERROR: query_name(): buffer overflow %s\n", STRING_OBJ_NAME(what));
        return cp;
    }
    else if (what->type == TYPE_QUEST_TRIGGER)
    {
        val = sprintf(pos, "~'%s'~", STRING_OBJ_NAME(what));
        if (val > 0) pos += val;
        if (pos >= cp + QUERY_NAME_BUFFER)
            LOG(llevError, "ERROR: query_name(): buffer overflow %s\n", STRING_OBJ_NAME(what));
        return cp;
    }
    else if (what->type == TYPE_SKILL ||
        what->type == TYPE_SKILLGROUP)
    {
        val = sprintf(pos, "~%s~", STRING_OBJ_NAME(what));
        if (val > 0) pos += val;
        if (pos >= cp + QUERY_NAME_BUFFER)
            LOG(llevError, "ERROR: query_name(): buffer overflow %s\n", STRING_OBJ_NAME(what));
        return cp;
    }

    val = sprintf(pos, "%s", STRING_OBJ_NAME(what));
    if (val > 0) pos += val;

    if (QUERY_FLAG(what, FLAG_IDENTIFIED))
    {
        switch (what->type)
        {
            case SPELLBOOK:
            if (!what->title)
            {
                if (what->slaying)
                {
                    val = sprintf(pos, " of %s", what->slaying);
                    if (val > 0) pos += val;
                }
                else
                {
                    val = sprintf(pos, " of %s",
                        (what->stats.sp == SP_NO_SPELL) ? "nothing" : spells[what->stats.sp].name);
                    if (val > 0) pos += val;
                }
            }
            else
            {
                val = sprintf(pos, " %s", what->title);
                if (val > 0) pos += val;
            }
            break;

            case SCROLL:
            case WAND:
            case ROD:
            case HORN:
            case POTION:
            if (!what->title)
            {
                val = sprintf(pos, " of %s",
                    (what->stats.sp == SP_NO_SPELL) ? "nothing" : spells[what->stats.sp].name);
                if (val > 0) pos += val;
            }
            else
            {
                val = sprintf(pos, " %s", what->title);
                if (val > 0) pos += val;
            }

            val = sprintf(pos, " (lvl %d)", what->level);
            if (val > 0) pos += val;
            break;

            case MONSTER:
            case TYPE_BASE_INFO:
            if (what->title)
            {
                val = sprintf(pos, " %s", what->title);
                if (val > 0) pos += val;
            }
            break;

            default:
            if (what->magic)
            {
                val = sprintf(pos, " %+d", what->magic);
                if (val > 0) pos += val;
            }

            if (what->title)
            {
                val = sprintf(pos, " %s", what->title);
                if (val > 0) pos += val;
            }

            if ((what->type == ARROW ||
                 (what->type == MISC_OBJECT &&
                  what->subtype == ARROW)) && // special neutralized arrow
                what->slaying)
            {
                val = sprintf(pos, " %s", what->slaying);
                if (val > 0) pos += val;
            }
        }
    }

    if (what->type == CONTAINER)
    {
        if (what->subtype == SUBTYPE_CONTAINER_CORPSE_player ||
            what->subtype == SUBTYPE_CONTAINER_CORPSE_group)
        {
            if (what->slaying)
            {
                val = sprintf(pos, " (bounty of %s%s)",
                    what->slaying,
                    ((who &&
                        who->name == what->slaying) &&
                        QUERY_FLAG(what, FLAG_BEEN_APPLIED)) ? ", SEARCHED" : "");
                if (val > 0) pos += val;
            }
            else if (QUERY_FLAG(what, FLAG_BEEN_APPLIED))
            {
                val = sprintf(pos, " (SEARCHED)");
                if (val > 0) pos += val;
            }
        }
    }

    if (!QUERY_FLAG(what, FLAG_NO_PICK))
    {
        if (QUERY_FLAG(what, FLAG_UNPAID))
        {
            val = sprintf(pos, " |U|");
            if (val > 0) pos += val;
        }

        if (QUERY_FLAG(what, FLAG_INV_LOCKED))
        {
            val = sprintf(pos, " |*|");
            if (val > 0) pos += val;
        }

        if (QUERY_FLAG(what, FLAG_NO_DROP))
        {
            val = sprintf(pos, " (~no-drop~)");
            if (val > 0) pos += val;
        }

        if (QUERY_FLAG(what, FLAG_QUEST_ITEM))
        {
            val = sprintf(pos, " (~quest~)");
            if (val > 0) pos += val;
        }

        if (QUERY_FLAG(what, FLAG_KNOWN_CURSED))
        {
            if (QUERY_FLAG(what, FLAG_PERM_DAMNED))
            {
                val = sprintf(pos, " (perm. damned)");
                if (val > 0) pos += val;
            }
            else if (QUERY_FLAG(what, FLAG_DAMNED))
            {
                val = sprintf(pos, " (damned)");
                if (val > 0) pos += val;
            }
            if (QUERY_FLAG(what, FLAG_PERM_CURSED))
            {
                val = sprintf(pos, " (perm. cursed)");
                if (val > 0) pos += val;
            }
            else if (QUERY_FLAG(what, FLAG_CURSED))
            {
                val = sprintf(pos, " (cursed)");
                if (val > 0) pos += val;
            }
        }
    }

    /* No status so we're done. */
    if (!status)
    {
        if (pos >= cp + QUERY_NAME_BUFFER)
            LOG(llevError, "ERROR: query_name(): buffer overflow %s\n", STRING_OBJ_NAME(what));
        return cp;
    }

    /* TODO: This will be handled differently in future. */
    switch (what->type)
    {
        case RING:
        case WEAPON:
        case ARMOUR:
        case BRACERS:
        case HELMET:
        case SHOULDER:
        case LEGS:
        case SHIELD:
        case BOOTS:
        case GLOVES:
        case AMULET:
        case GIRDLE:
        case BOW:
        case ARROW:
        case CLOAK:
        case FOOD:
        case DRINK:
        case CONTAINER:
        if (!what->title && !QUERY_FLAG(what, FLAG_IS_NAMED))
        {
            val = sprintf(pos, "%s", describe_object(what));
            if (val > 0) pos += val;
        }
        break;
    }

    /* TODO: I believe this is only of interest if (who && what->env == who).
     * This means that this info is better added client-side.
     *
     * -- Smacky 20140407 */
    if (QUERY_FLAG(what, FLAG_APPLIED))
    {
        switch (what->type)
        {
            case BOW:
            case WAND:
            case ROD:
            case HORN:
            val = sprintf(pos, " (readied)");
            break;
            case WEAPON:
            val = sprintf(pos, " (wielded)");
            break;
            case ARMOUR:
            case SHOULDER:
            case LEGS:
            case HELMET:
            case SHIELD:
            case RING:
            case BOOTS:
            case GLOVES:
            case AMULET:
            case GIRDLE:
            case BRACERS:
            case CLOAK:
            val = sprintf(pos, " (worn)");
            break;
            case CONTAINER:
            if (what->attacked_by &&
                what->attacked_by->type == PLAYER)
            {
                val = sprintf(pos, " (open)");
            }
            else
            {
                val = sprintf(pos, " (ready)");
            }
            break;
            default:
            val = sprintf(pos, " (applied)");
        }
        if (val > 0) pos += val;
    }

    if (pos >= cp + QUERY_NAME_BUFFER)
        LOG(llevError, "ERROR: query_name(): buffer overflow %s\n", STRING_OBJ_NAME(what));
    return cp;
}

map_t *parent_map(object_t *what)
{
    map_t *m = NULL;

    while (what)
    {
        if ((m = what->map))
        {
            break;
        }

        what = what->env;
    }

    return m;
}

// remove objects used by map logics, which should not stay in player inventory when homestoning/dying

// Remove objects flaged with FLAG_REMOVE_ON_JUMP
// Clean invalid forces ticking endless down with no FLAG_IS_USED_UP set
// This function should be called for sure after homestone and death. Perhaps also after summon, teleport and goto commands?
void clean_on_jump(object_t *obj)
{
    if (obj && obj->type == PLAYER)
    {
        object_t *tmp = obj->inv;
        object_t *next;
        while (tmp)
        {
            next = tmp->below;
            // remove forces or other objects flaged with remove_on_jump
            if (QUERY_FLAG(tmp, FLAG_REMOVE_ON_JUMP))
            {
                remove_ob(tmp);
            }
            else
            {
                // fix for unclean decaying type FORCE with no FLAG_IS_USED_UP
                // logic can't detect non decaying manuelly temporary forces, where removal logic is bypassed by jumping
                // for that we should use FLAG_REMOVE_ON_JUMP when adding such temporary logics
                if (tmp->type == FORCE && !tmp->subtype && tmp->speed_left < 0 && !QUERY_FLAG(tmp, FLAG_IS_USED_UP))
                {
                    SET_FLAG(tmp, FLAG_IS_USED_UP);

                    LOG(llevInfo, "INFO: fixed force: name >%s< slaying >%s< FLAG_IS_USED_UP.\n",
                        STRING_OBJ_NAME(tmp), tmp->slaying?tmp->slaying:"");
                }
            }
            tmp = next;
        }
    }
}

