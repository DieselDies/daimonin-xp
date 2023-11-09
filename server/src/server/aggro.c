/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2001-2005 Michael Toennies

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

/* aggro.c
 * In this module we check and maintain the "aggro/damage history" object.
 * In that object the server stores damage and "aggressive action"
 * information done to a object (normally a non player, living object).
 * This information is used to determinate their "aggro". The target of their
 * aggression is usually the target for attacks or other action.
 * Because a aggressive act is often and most times damage, the aggro history
 * is also used for DOT & AE damage to control the right DoT (damage over time)
 * to have a defined DPS (damage per second).
 */
#ifndef __AGGRO_C
#define __AGGRO_C
#endif

#include <global.h>

static uint32 exp_calc_tag=1; /* used to tag the player/group */

/*
 *    TODO: Quick access of this structures by a pointer initialized for players in fix_player and placed
 *  in the player struct.
 */

/*
 *    TODO: The code don't handle pet damage itself - its redirected to players.
 *  i played around a bit but i think its better to use a special "pet damage"
 *  history and adding it at the same time to the owner. Using 2 values:
 *  one is the "real" damage we use for exp, one is the "counted" exp we use for aggro.
 */

/* aggro_get_damage()
 * Get a damage object from target for damage source hitter.
 * This is used for AoE spells and other target synchronized damage dealers
 * Return: NULL or damage info object for hitter.
 */
object_t *aggro_get_damage(object_t *target, object_t *hitter)
{
    object_t *this,
           *next;

    /* damage objects are in a 2nd aggro_history object inside the base aggro history. */
    FOREACH_OBJECT_IN_OBJECT(this, target, next)
    {
        if (this->type == TYPE_AGGRO_HISTORY)
        {
            FOREACH_OBJECT_IN_OBJECT(this, this, next)
            {
                if (this->type == TYPE_AGGRO_HISTORY)
                {
                    FOREACH_OBJECT_IN_OBJECT(this, this, next) /* here are the damage infos */
                    {
                        if (this->type == TYPE_DAMAGE_INFO)
                        {
                            if (this->weight_limit == hitter->weight_limit)
                            {
                                return this;
                            }
                            /* because we have this sucker accessed...lets do some gc on the fly */
                            else if (this->damage_round_tag + DEFAULT_DMG_INVALID_TIME < ROUND_TAG)
                            {
                                remove_ob(this);
                            }
                        }
                    }

                    break;
                }
            }

            break;
        }
    }

    return this;
}

/*
 *
 */
object_t *aggro_insert_damage(object_t *target, object_t *hitter)
{
    object_t *tmp_t,
           *next,
           *tmp;

    /* find or insert base container */
    FOREACH_OBJECT_IN_OBJECT(tmp_t, target, next)
    {
        if(tmp_t->type == TYPE_AGGRO_HISTORY )
            break;
    }

    if(!tmp_t)
        tmp_t = insert_ob_in_ob(arch_to_object(archetype_global._aggro_history), target);

    /* find or insert 2nd damage info container */
    FOREACH_OBJECT_IN_OBJECT(tmp, tmp_t, next)
    {
        if(tmp->type == TYPE_AGGRO_HISTORY)
            break;
    }

    if(!tmp)
        tmp = insert_ob_in_ob(arch_to_object(archetype_global._aggro_history),  tmp_t);

    tmp = insert_ob_in_ob(arch_to_object(archetype_global._dmg_info), tmp);

    /* damage source is hitter and tick global_round_tag */
    tmp->weight_limit = hitter->weight_limit;
    /*LOG(llevNoLog,"add dmg: %x\n", hitter->weight_limit); */
    tmp->damage_round_tag = ROUND_TAG;

    return tmp;
}


/*
 * aggro_update_info()
 * This is the main setting function to update for a target the damage & aggro marker AFTER aggro and damage
 * is done from the hitter to the
 */
object_t *aggro_update_info(object_t *target, object_t *hitter, object_t *hitter_owner, int dmg)
{
    object_t *history,
           *next,
           *aggro = NULL,
           *tmp;
    int skill_nr = 0;

    /* no legal hitter, no need for aggro.
     * TODO: perhaps we will add a kind of "neutral" damage
     * but atm a player will get full exp when killing a damaged target.
     * lets give the players some gifts.
     */

    if(hitter && hitter->chosen_skill)
        skill_nr = hitter->chosen_skill->stats.sp;
    else if(hitter_owner && hitter_owner->chosen_skill)
        skill_nr = hitter_owner->chosen_skill->stats.sp;

    /* debug...
    if(hitter && hitter->chosen_skill)
        ndi( NDI_UNIQUE, 0, hitter->type!=PLAYER?hitter_owner:hitter, "SKILL-hitter: %s (%d)",
        hitter->chosen_skill->name, hitter->chosen_skill->stats.sp);
    if(hitter_owner && hitter_owner->chosen_skill)
        ndi( NDI_UNIQUE, 0, hitter->type!=PLAYER?hitter_owner:hitter, "SKILL-howner: %s (%d)",
        hitter_owner->chosen_skill->name, hitter_owner->chosen_skill->stats.sp);
    */

    if(hitter_owner && (hitter_owner==hitter))
        hitter_owner = NULL;
    if(!hitter && !hitter_owner)
        return NULL;

    /* This is the interface to the AI system. At least for now =) */
    if(target->type == MONSTER)
    {
        /* Update hittee's friendship level towards hitter */
        object_t *root_hitter;
        struct mob_known_obj *enemy;
        
        if (QUERY_FLAG(hitter, FLAG_LIFELINKED))
        {
            root_hitter = hitter;
        }
        else
        {
            root_hitter = hitter_owner ? hitter_owner : hitter;
        }

        enemy = update_npc_knowledge(target, root_hitter, NULL, -dmg, 0);

        /* Attacking someone neutral always makes you an enemy (for now) */
        if (enemy && enemy->friendship > FRIENDSHIP_ATTACK && dmg > 0)
            enemy->friendship += FRIENDSHIP_ATTACK;
    }

    /* get or create a aggro history container */
    FOREACH_OBJECT_IN_OBJECT(history, target, next)
    {
        if(history->type == TYPE_AGGRO_HISTORY)
            break;
    }
    if(!history)
        history = insert_ob_in_ob(arch_to_object(archetype_global._aggro_history), target);

    if(hitter_owner)
        hitter=hitter_owner; /* TODO: change when we do pet/owner handling */

    if(hitter)
    {
        /* check for aggro history of this object_t */
        FOREACH_OBJECT_IN_OBJECT(aggro, history, next)
        {
            if(aggro->type == TYPE_DAMAGE_INFO)
            {
                if(aggro->enemy_count == hitter->count)
                    break;
                if(aggro->damage_round_tag+DEFAULT_DMG_INVALID_TIME < ROUND_TAG)
                    remove_ob(aggro);
            }
        }

        if(aggro)
        {
            aggro->stats.hp += dmg;
            /* TODO: set flags for some specials */
        }
        else
        {
            aggro = insert_ob_in_ob(arch_to_object(archetype_global._dmg_info), history);
            aggro->enemy_count = hitter->count;    /* tag so we can identify the hitter */
            aggro->enemy = hitter;    /* so we can find later this damage dealer */
            aggro->stats.hp = dmg;
            aggro->update_tag = ROUND_TAG; /* using this we can determinate who does first damage */
            if(hitter->type == PLAYER)
                aggro->last_sp = PLAYER;
        }
        aggro->damage_round_tag = ROUND_TAG; /* last time this hitter does some = right now */

        /* for players, we want to store the used skills */
        if(hitter->type == PLAYER)
        {
            FOREACH_OBJECT_IN_OBJECT(tmp, aggro, next)
            {
                if(tmp->type == TYPE_DAMAGE_INFO && tmp->last_heal == skill_nr)
                    break;
            }
            if(!tmp)
            {
                tmp = insert_ob_in_ob(arch_to_object(archetype_global._dmg_info), aggro);
                tmp->last_heal = skill_nr;
                tmp->stats.hp = dmg;
                tmp->last_sp = PLAYER;
            }
            else
                tmp->stats.hp += dmg;
        }
    }

    /* TODO - handle target_owner. Lets say we attack a pet - thats target.
     * Then we need to tell target_owner whats going on and mark hitter/hitter_object as
     * bad guy here.
     */

    /* TODO: init history container object with master aggro holder */

    return aggro;
}

// this is no more used
/*static int give_default_guild_exp(player_t *pl, int base_exp)
{
    object_t *skill;
    int e1 = 0;
    int e2 = 0;
    int e3 = 0;

    if (pl->base_skill_group[0] >= 0 &&
        (skill = pl->highest_skill[pl->base_skill_group[0]]) &&
        skill->level > 1)
    {
        e1 = (int) ((float) base_exp * 0.55f);
        e1 = exp_from_base_skill(pl, e1, skill->stats.sp);
        exp_adjust(pl, skill->stats.sp, e1, EXP_FLAG_CAP);
    }

    if (pl->base_skill_group[1] >= 0 &&
        (skill = pl->highest_skill[pl->base_skill_group[1]]) &&
        skill->level > 1)
    {
        e2 = (int) ((float) base_exp * 0.30f);
        e2 = exp_from_base_skill(pl, e2, skill->stats.sp);
        exp_adjust(pl, skill->stats.sp, e2, EXP_FLAG_CAP);
    }

    if (pl->base_skill_group[2] >= 0 &&
        (skill = pl->highest_skill[pl->base_skill_group[2]]) &&
        skill->level > 1)
    {
        e3 = (int) ((float) base_exp * 0.15f);
        e3 = exp_from_base_skill(pl, e3, skill->stats.sp);
        exp_adjust(pl, skill->stats.sp, e3, EXP_FLAG_CAP);
    }

    if (e1 > 0 || e2 > 0 || e3 > 0)
    {
        ndi(NDI_UNIQUE | NDI_WHITE, 0, pl->ob, "You didn't fight this time.\nYou trained your default guild skills.");
    }

    return 1;
}*/

// we have a full history, with inflicted damage on target for each skill
// we count the max inflicted damage and calc the % for each skill
// aggro is history of highest_hitter
// when we come from aggro_group_exp we get our total_damage from there, if not we get -1
static inline int aggro_exp_single(object_t *victim, object_t *aggro, int total_damage)
{
    object_t *hitter = aggro->enemy;
    player_t *pl = CONTR(hitter);
    object_t *index, *next;
    int exp; // we use multiply times in loop and later for royal exp
    float factor; // we use multiply times in loop
    int real_level=0; // used as flag and also to remember player level when we are single player

    // this is for single player only
    if (total_damage<0) // we count total damage on enemy here, when not in group
    {
        // loop the full aggro object / exp_calc_obj
        total_damage = 0;
        FOREACH_OBJECT_IN_OBJECT(index, aggro, next)
        {
            total_damage+=index->stats.hp;
        }
        // we need real level
        object_t *drain;
        real_level=pl->ob->level;
        if (drain = present_arch_in_ob(archetype_global._drain, pl->ob)) real_level+= drain->level;

        // check kill quests for single player, group play has own checks
        if(pl->quests_type_kill && pl->quests_type_kill->inv)
            check_kill_quest_event(hitter, victim);
    }

    int given_exp = 0;
    // savety check if total is 0, we don't need loop, also don't want division by zero errors
    if (total_damage>0)
    {
        // now we can calculate the % for EACH skill
        FOREACH_OBJECT_IN_OBJECT(index, aggro, next)
        {
            if(!pl->skill_ptr[index->last_heal]) // savety check, target got hit with a skill which doesn't exists
            {
                LOG(llevDebug,"aggro_exp_single(): damage with no existing skill!\n");
                continue;
            }

            // calculate skill exp in relation to inflicted damage
            factor = 1.00f / total_damage * index->stats.hp;
            exp = calc_skill_exp(pl->ob, victim, factor, pl->skill_ptr[index->last_heal]->level);

            given_exp += exp_adjust(pl, index->last_heal, (int)(exp), EXP_FLAG_CAP);
        }
    }

    // this is for single player only
    if (real_level > 0)
    {
        // work passive bonus, we calc from player+drain level here instead of skill level
        exp = calc_royal_exp(pl->ob, victim, 0.10f, real_level); // 10% - if you adjust here, adjust also in aggro_exp_group to keep balance

        if (exp>0)
        {
            ndi(NDI_UNIQUE | NDI_YELLOW, 0, pl->ob, "You gain %d royal experience!", exp);
            given_exp+=exp;
        }
    }

    // if *all* possible skill exp has been zero because mob was to low - drop a message
    if (given_exp==0)
    {
        ndi(NDI_UNIQUE | NDI_GREY, 0, pl->ob, "Your enemy was too low for exp.");
    }

    // there is no need to return exp, only 0 for no loot or !0 for loot is important
    // and this is only for single player important, group is ignoring our return value
    // and when we come here, we are sure the player has the aggro (>50% damage inflicted))
    // so why not let players slay low mobs for fun, if they want, with 0 exp, but loot?
    return 1; // lets return 1 here
}

/* we test a group member in "in range" aka near the kill spot.
 * If the group member is not near, it gets no exp.
 * We avoid in this way multi spot farming
 */
static inline int in_group_exp_range(object_t *victim, object_t *hitter, object_t *member)
{
    int i;
    map_t *tmp_map, *map = member->map;

    /* we do 2 tests: Is member on the map or a DIRECT attached map
     * from victim or hitter? If not - no exp.
     */

    /* some sanity checks... */
    if(QUERY_FLAG(victim,FLAG_REMOVED) )
    {
        LOG(llevDebug,"in_group_exp_range(): victim %s is removed!\n", STRING_OBJ_NAME(victim));
        return 0;
    }
    if(hitter && QUERY_FLAG(hitter,FLAG_REMOVED) ) /* secure... */
    {
        LOG(llevDebug,"in_group_exp_range(): hitter %s is removed!\n", STRING_OBJ_NAME(hitter));
        return 0;
    }
    if(QUERY_FLAG(member,FLAG_REMOVED) ) /* secure... */
    {
        LOG(llevDebug,"in_group_exp_range(): member %s is removed!\n", STRING_OBJ_NAME(member));
        return 0;
    }

    /* quick check the easiest cases */
    if (map == victim->map || (hitter && map == hitter->map))
    {
#ifdef DEBUG_AGGRO
        LOG(llevNoLog,"->%s on same map as victim/hitter!\n", STRING_OBJ_NAME(member));
#endif
        return 1;
    }


    for (tmp_map = victim->map, i = 0; i < TILING_DIRECTION_NROF; i++)
    {
        if (tmp_map->tiling.tile_map[i] == map)
        {
#ifdef DEBUG_AGGRO
            LOG(llevNoLog,"->%s on attached map from victim!\n", STRING_OBJ_NAME(member));
#endif
            return 1;
        }
    }

    if(hitter)
    {
        for (tmp_map = hitter->map, i = 0; i < TILING_DIRECTION_NROF; i++)
        {
            if (tmp_map->tiling.tile_map[i] == map)
            {
#ifdef DEBUG_AGGRO
                    LOG(llevNoLog,"->%s on attached map from hitter!\n", STRING_OBJ_NAME(member));
#endif
                    return 1;
            }
        }
    }

#ifdef DEBUG_AGGRO
    LOG(llevNoLog,"->%s is out of range!\n", STRING_OBJ_NAME(member));
#endif

    /* don't give this group member quest items from victim */
    CONTR(member)->group_mask |= GROUP_BIT_NOQUEST;
    return 0;
}


/* calc exp for a group
 * CONTR() will access here always players, so no need for sanity checks
 */
 // function uses 2 loops (pre compute all necessary data and then handle the exp/quest)
static inline int aggro_exp_group(object_t *victim, object_t *aggro)
{
    object_t *leader = CONTR(aggro->enemy)->group_leader;
    object_t *member, *drain;
    int exp, real_level;
    int total_group_count = 0; // count near group members
    int total_group_level = 0; // count total group level
    int total_damage = 0; // count full damage from our group on enemy

#ifdef DEBUG_AGGRO
    LOG(llevNoLog,".. GROUP:: " );
#endif
    // TODO is it possible to count total damage on target, also from non group members and npc's?
    // this would mean guards/players helping inflicting <50% damage would also lower the exp for agro player/groups
    // atm we can use guards/other players to finish our mobs and get full exp.
    for(member=leader;member;member=CONTR(member)->group_next)
    {
        player_t *pl = CONTR(member);
        // only pre calculate players in range, if 2 players want group for chat, but play at different areas, we won't punish them
        if(in_group_exp_range(victim, aggro->enemy == member?NULL:aggro->enemy, member))
        {
            total_group_count++;

            // total level -> we need add player level and drain level
            total_group_level += member->level;
            if (drain = present_arch_in_ob(archetype_global._drain, member))
            {
              total_group_level += drain->level;
            }

            object_t *index, *next;

            // total damage
            FOREACH_OBJECT_IN_OBJECT(index, pl->exp_calc_obj, next)
            {
                 total_damage+=index->stats.hp;
            }

            pl->group_mask &= ~GROUP_BIT_NOQUEST;
        }
        else // we mask distance players here for no quest reward
        {
            pl->group_mask |= GROUP_BIT_NOQUEST;
        }
    }

    for(member=leader;member;member=CONTR(member)->group_next)
    {
        player_t *pl = CONTR(member);

#ifdef DEBUG_AGGRO
        LOG(llevNoLog,"GROUP_MEMBER: %s (%p)\n", STRING_OBJ_NAME(member), pl);
#endif
        // skip exp when we are not in range to victim/hitter.
        if(!in_group_exp_range(victim, aggro->enemy == member?NULL:aggro->enemy, member))
        {
            continue;
        }

        if(pl->quests_type_kill && pl->quests_type_kill->inv)
            check_kill_quest_event(member, victim);

        // we need calculate real_level again for this loop
        real_level = member->level;
        if (drain = present_arch_in_ob(archetype_global._drain, member)) real_level+= drain->level;

        // player contributed damage?
        if(pl->exp_calc_tag == exp_calc_tag)
        {
            // logic 1: what you hit, is what you get, give player exp same way, like he played single, but in relation to his contributed damage
            aggro_exp_single(victim, pl->exp_calc_obj, total_damage);
        }

        // logic 2 : now we give all players passiv exp. (royal experience)
        // exp is 10% for each player, but this is also split up in relation to level and group level
        float factor = 0.10f * total_group_count / total_group_level * real_level;  // 10% - if you adjust here, adjust also in aggro_exp_single to keep balance

        // passiv bonus, we calc from player real_level(level+drain)
        exp = calc_royal_exp(member, victim, factor, real_level);

        if (exp>0)
        {
            ndi(NDI_UNIQUE | NDI_YELLOW, 0, member, "You gain %d royal experience!", exp);
        }
    }

#ifdef DEBUG_AGGRO
    LOG(llevNoLog,"\n" );
#endif
    return 1;
}

/*
 *  Analyze all aggro info in this object and give player exp basing on this info.
 *    Well, if we ever merge libcross.a with the server we should merge all in one exp.c module
 *  If slayer is != NULL we use it to determinate we have kill steal or a NPC kill.
 *  We decide here what we will do in that cases.
 *  Return: The corpse owner (NULL: There is no owner, target was to low, NPC kill...)
 */
object_t *aggro_calculate_exp(object_t *victim, object_t *slayer)
{
    object_t *tmp,
           *tmp3,
           *history,
           *next,
           *highest_hitter = NULL;
    int ret, total_dmg=0,total_dmg_all=0, highest_dmg;

    /* slayer is not a player (if the kill hitter was a pet, slayer was set to owner) */
//    if(slayer && slayer->type != PLAYER)
//        return;

    /* TODO: don't give exp for player pets - lets add a "iam a pet" flag here later */

    FOREACH_OBJECT_IN_OBJECT(history, victim, next)
    {
        if(history->type == TYPE_AGGRO_HISTORY )
            break;
    }
    if(!history)
        return NULL;

    /* count damage, ignore non player damage.
     * we are fair - if helped us a NPC, we ignored
     * their damage here.
    */
    exp_calc_tag++; /* increase tag counter */

    /* TODO: lets look we have a kill steal here. */
    if(slayer)
    {
    }

    /* lets sort out every illegal damage which would count */
    FOREACH_OBJECT_IN_OBJECT(tmp, history, next)
    {
        total_dmg_all += tmp->stats.hp;
        /* remove illegal enemy pointer and/or non player dmg */
        if(tmp->type != TYPE_DAMAGE_INFO || tmp->damage_round_tag+DEFAULT_DMG_INVALID_TIME < ROUND_TAG ||
                          !tmp->enemy || tmp->enemy->count!=tmp->enemy_count /*|| tmp->enemy->type!=PLAYER*/)
            remove_ob(tmp);
        else
            total_dmg += tmp->stats.hp;
    }
#ifdef DEBUG_AGGRO
    LOG(llevNoLog,"%s (%d) KILLED (%d). All dmg: %d  - player dmg: %d \n", STRING_OBJ_NAME(victim), victim->count, history->stats.hp, total_dmg_all, total_dmg);
#endif
    highest_dmg = -1;
    /* now run through the dmg left and give all their share of the exp */
    while(history->inv)
    {
        tmp = history->inv;
#ifdef DEBUG_AGGRO
        LOG(llevNoLog,"--> %s [%s] (%x)--> dmg done: %d\n", STRING_OBJ_NAME(tmp->enemy),tmp->last_sp == PLAYER?"player":"non player",tmp->enemy->count, tmp->stats.hp );
#endif
        if(tmp->enemy && tmp->enemy->type == PLAYER) /* player? */
        {
            if(CONTR(tmp->enemy)->group_id <= 0) /* single player? */
            {
                if(tmp->stats.hp > highest_dmg)
                {
                    highest_dmg = tmp->stats.hp;
                    highest_hitter = tmp;
                }
                remove_ob(tmp);
            }
            else /* group */
            {
                sint32 g_id = CONTR(tmp->enemy)->group_id;
                sint32 g_dmg = tmp->stats.hp;

                /* i *love* our object system */
                CONTR(tmp->enemy)->exp_calc_tag = exp_calc_tag; /* marks this group member as active for this exp gain */
                CONTR(tmp->enemy)->exp_calc_obj = tmp; /* thats the related aggro/dmg history object as shortcut */
                remove_ob(tmp);

                /* count grp dmg at once.
                 * we can safely remove the group members - we still can
                 * access them over the group links
                 */
                FOREACH_OBJECT_IN_OBJECT(tmp3, history, next)
                {
                    if(CONTR(tmp3->enemy) && CONTR(tmp3->enemy)->group_id == g_id)
                    {
                        g_dmg+=tmp3->stats.hp;
                        CONTR(tmp3->enemy)->exp_calc_tag = exp_calc_tag;
                        CONTR(tmp3->enemy)->exp_calc_obj = tmp3;
                        remove_ob(tmp3);
                    }
                }

                if(g_dmg > highest_dmg)
                {
                    highest_dmg = g_dmg;
                    highest_hitter = tmp;
                }
            }
        }
        else /* non player */
        {
            if(tmp->stats.hp > highest_dmg)
            {
                highest_dmg = tmp->stats.hp;
                highest_hitter = tmp;
            }
            remove_ob(tmp);
        }
    }
    if(!highest_hitter) /* funny situation: A shot arrow to C, B killed A, arrow killed C - slayer A is dead = no highest_hitter */
        return NULL;

#ifdef DEBUG_AGGRO
    LOG(llevNoLog," -> highest_hitter: %s ", STRING_OBJ_NAME(highest_hitter->enemy));
#endif

    /* we have a winner... highest_hitter is now a non player, single player or a group */
    if(!highest_hitter->enemy || highest_hitter->enemy->type!=PLAYER) /* NPC kill - no exp, no loot */
    {
#ifdef DEBUG_AGGRO
        LOG(llevNoLog,"--> NPC kill.\nend.\n");
#endif
        return highest_hitter->enemy;
    }

    if(CONTR(highest_hitter->enemy)->group_id <= 0)
        ret = aggro_exp_single(victim, highest_hitter, -1);
    else
        ret = aggro_exp_group(victim, highest_hitter);
#ifdef DEBUG_AGGRO
    LOG(llevNoLog,"end.\n");
#endif

    /* be sure not to drop items */
    if(ret == 0)
        SET_FLAG(victim, FLAG_NO_DROP);

    return highest_hitter->enemy; /* used to create the corpse bounty */
}
