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

#define RN_DEFAULT      1<< 0 /* Always use this form when a value is 2^x */
#define RN_DWARVEN      1<< 1
#define RN_ELVEN        1<< 2
#define RN_GNOMISH      1<< 3
#define RN_DROW         1<< 4
#define RN_ORCISH       1<< 5
#define RN_GOBLIN       1<< 6
#define RN_KOBOLD       1<< 7
#define RN_GIANT        1<< 8
#define RN_TINY         1<< 9
#define RN_GENIE        1<<10
#define RN_DEMONISH     1<<11
#define RN_DRACONISH    1<<12

_races          item_race_table[RACE_NAME_INIT] =
{
    {"",           RN_DEFAULT},   /* default value - human like */
    {"dwarven ",   RN_DWARVEN},
    {"elven ",     RN_ELVEN},
    {"gnomish ",   RN_GNOMISH},
    {"drow ",      RN_DROW},
    {"orcish ",    RN_ORCISH},
    {"goblin ",    RN_GOBLIN},
    {"kobold ",    RN_KOBOLD},    /* count also as tiny, but "unclean" */
    {"giant ",     RN_GIANT},     /* all demihumans "bigger as humans" */
    {"tiny ",      RN_TINY},      /* different small race (sprites, ...) */
    {"demonish ",  RN_DEMONISH},  /* this is usable from all sizes */
    {"draconish ", RN_DRACONISH}, /* usable from all sizes */
    {"ogre ",      RN_GIANT}      /* count as giant */
};

/* when we carry more as this of our weight_limit, we get encumbered. */
#define ENCUMBRANCE_LIMIT 0.35f

/* stat_bonus[] is a multiplier for any stat value. */
/* TODO: Currently this is just a steady and predictable progression from 1-200
 * subdivided into 4 broad categories (1-9 malus, 10-19 creation, 20-99 normal,
 * 100+ exceptional). This will be refined over time. */
/*const float stat_bonus[MAX_STAT + 1] =
{
    0.00f, // 0 is impossible
    0.10f, 0.20f, 0.30f, 0.40f, 0.50f, 0.60f, 0.70f, 0.80f, 0.90f, // 1-9 gives a malus
    1.00f, 1.01f, 1.02f, 1.03f, 1.04f, 1.05f, 1.06f, 1.07f, 1.08f, 1.09f, // 10-19 is the racial start range
    1.11f, 1.13f, 1.15f, 1.17f, 1.19f, 1.21f, 1.23f, 1.25f, 1.27f, 1.29f, 1.31f, 1.33f, 1.35f, 1.37f, 1.39f, 1.41f, 1.43f, 1.45f, 1.47f, 1.49f, 1.51f, 1.53f, 1.57f, 1.59f, 1.61f, 1.63f, 1.65f, 1.67f, 1.69f, 1.71f, 1.73f, 1.75f, 1.77f, 1.79f, 1.81f, 1.83f, 1.85f, 1.87f, 1.89f, 1.91f, 1.93f, 1.95f, 1.97f, 1.99f, 2.01f, 2.03f, 2.05f, 2.07f, 2.09f, 2.11f, 2.13f, 2.15f, 2.17f, 2.19f, 2.21f, 2.23f, 2.25f, 2.27f, 2.29f, 2.31f, 2.33f, 2.35f, 2.37f, 2.39f, 2.41f, 2.43f, 2.45f, 2.47f, 2.49f, 2.51f, 2.53f, 2.57f, 2.59f, 2.61f, 2.63f, 2.65f, 2.67f, 2.69f, 2.71f, 2.73f, // 20-99 is the 'normal' in play range
    2.78f, 2.83f, 2.88f, 2.93f, 2.98f, 3.03f, 3.08f, 3.13f, 3.18f, 3.23f, 3.28f, 3.33f, 3.38f, 3.43f, 3.48f, 3.53f, 3.58f, 3.63f, 3.68f, 3.73f, 3.78f, 3.83f, 3.88f, 3.93f, 3.98f, 4.03f,  // 100+ are exceptional values
};*/

// that's +/- 2% each point from 10 up/down
// compared to the old table it removes the hard penality on low stats.
// on 1 its no more a -90% drop, the stats around 11-19 are boosted now by 2% each point instead 1%
// so there is a slightly +shift in the range 20-99, above 100 it's 2% instead of 5%
// most player don't reach this area, or only temporary for some special builds finding their limits
// this is atm only used for maxhp/maxsp/maxgrace
#define STAT_BONUS_SLOPE 0.02f
#define GET_STAT_MULTIPLIER(STAT_VALUE) \
    (1.0f + STAT_BONUS_SLOPE * ((STAT_VALUE) - 10.0f))

static const char *drain_msg[STAT_NROF] =
{
    "Oh no! You are weakened!",
    "You're feeling clumsy!",
    "You feel less healthy",
    "You suddenly begin to lose your memory!",
    "Your spirit feels drained!",
    "Watch out, your mind is going!",
    "Your face gets distorted!",
};

// atm not used
static const char *gain_msg[STAT_NROF] =
{
    "You feel stronger.",
    "You feel more agile.",
    "You feel healthy.",
    "You feel smarter.",
    "You feel wiser.",
    "You feel more potent.",
    "You seem to look better.",
};

// atm not used
const char *lose_msg[STAT_NROF] =
{
    "You feel weaker!",
    "You feel clumsy!",
    "You feel less healthy!",
    "You feel stupid!",
    "You lose some of your memory!",
    "You feel less potent!",
    "You look ugly!",
};

const char *restore_msg[STAT_NROF] =
{
    "You feel your strength return.",
    "You feel your agility return.",
    "You feel your health return.",
    "You feel your memory return.",
    "You feel your wisdom return.",
    "You feel your spirits return.",
    "You feel your charisma return.",
};

const char *stat_name[STAT_NROF]  =
{
    "strength",
    "dexterity",
    "constitution",
    "intelligence",
    "wisdom",
    "power",
    "charisma",
};

const char *short_stat_name[STAT_NROF] =
{
    "Str",
    "Dex",
    "Con",
    "Int",
    "Wis",
    "Pow",
    "Cha",
};

/*The value (which can be negative) is added to the specified stat. */
// added an under/overflow catch logic
// todo at some point we should change to 16 bit for this stats
void set_stat_value(living_t *stats, stat_nr_t stat, sint16 value) // allowing sint16 on value, when stats are only sint8, makes no sense
{
    if (value == 0)
    {
        return;
    }

    int tmp;
    switch (stat)
    {
        case STAT_STR:
            tmp = stats->Str + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Str = tmp;
            break;

        case STAT_DEX:
            tmp = stats->Dex + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Dex = tmp;
            break;

        case STAT_CON:
            tmp = stats->Con + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Con = tmp;
            break;

        case STAT_INT:
            tmp = stats->Int + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Int = tmp;
            break;

        case STAT_WIS:
            tmp = stats->Wis + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Wis = tmp;
            break;

        case STAT_POW:
            tmp = stats->Pow + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Pow = tmp;
            break;

        case STAT_CHA:
            tmp = stats->Cha + value;
            if (tmp > 127) tmp = 127;
            else if (tmp < -128) tmp = -128;
            stats->Cha = tmp;
            break;

        default:
        LOG(llevBug, "BUG:: %s/set_stat_value(): Unknown stat (%d)!\n",
            __FILE__, stat);
    }
}

/* returns the specified stat.  See also set_stat_value(). */
stat_t get_stat_value(const living_t *const stats, const stat_nr_t stat)
{
    switch (stat)
    {
        case STAT_STR:
        return(stats->Str);

        case STAT_DEX:
        return(stats->Dex);

        case STAT_CON:
        return(stats->Con);

        case STAT_INT:
        return(stats->Int);

        case STAT_WIS:
        return(stats->Wis);

        case STAT_POW:
        return(stats->Pow);

        case STAT_CHA:
        return(stats->Cha);

        default:
        LOG(llevBug, "BUG:: %s/get_stat_value(): Unknown stat (%d)!\n",
            __FILE__, stat);
    }

    return 0;
}

/*
 * Ensures that all stats (str/dex/con/int/wis/pow/cha) are within the
 * stat limit.
 * not so "smart" as the solution before but simple, fast and easy.
 * MT-2004
 */
// this is to late if we have over/underuns on the maths before, because of sint8 types
// max min is currently 1-125
void check_stat_bounds(living_t *stats)
{
#if 0
    if (stats->Str > MAX_STAT)
        stats->Str = MAX_STAT;
    else if (stats->Str < MIN_STAT)
        stats->Str = MIN_STAT;

    if (stats->Dex > MAX_STAT)
        stats->Dex = MAX_STAT;
    else if (stats->Dex < MIN_STAT)
        stats->Dex = MIN_STAT;

    if (stats->Con > MAX_STAT)
        stats->Con = MAX_STAT;
    else if (stats->Con < MIN_STAT)
        stats->Con = MIN_STAT;

    if (stats->Int > MAX_STAT)
        stats->Int = MAX_STAT;
    else if (stats->Int < MIN_STAT)
        stats->Int = MIN_STAT;

    if (stats->Wis > MAX_STAT)
        stats->Wis = MAX_STAT;
    else if (stats->Wis < MIN_STAT)
        stats->Wis = MIN_STAT;

    if (stats->Pow > MAX_STAT)
        stats->Pow = MAX_STAT;
    else if (stats->Pow < MIN_STAT)
        stats->Pow = MIN_STAT;

    if (stats->Cha > MAX_STAT)
        stats->Cha = MAX_STAT;
    else if (stats->Cha < MIN_STAT)
        stats->Cha = MIN_STAT;
#else
    stat_t *stat;

    stat = &stats->Str;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Dex;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Con;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Int;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Wis;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Pow;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
    stat = &stats->Cha;
    *stat = MAX(MIN_STAT, MIN(*stat, MAX_STAT));
#endif
}

/*
 * This is mainly used by forces that can modify stats, which are caused by being hit with poison attacks, eating food, etc.
 * It's here to make sure the force doesn't make the player stats go out of range (< 1 or > MAX_STAT).
 */

object_t * check_obj_stat_buffs(object_t *ob, object_t *pl)
{
    if (ob->stats.Str <= -pl->stats.Str)
        ob->stats.Str = -(pl->stats.Str - 1);
    else if (ob->stats.Str > MAX_STAT - pl->stats.Str)
        ob->stats.Str = MAX_STAT - pl->stats.Str;

    if (ob->stats.Dex <= -pl->stats.Dex)
        ob->stats.Dex = -(pl->stats.Dex - 1);
    else if (ob->stats.Dex > MAX_STAT - pl->stats.Dex)
        ob->stats.Dex = MAX_STAT - pl->stats.Dex;

    if (ob->stats.Con <= -pl->stats.Con)
        ob->stats.Con = -(pl->stats.Con - 1);
    else if (ob->stats.Con > MAX_STAT - pl->stats.Con)
        ob->stats.Con = MAX_STAT - pl->stats.Con;

    if (ob->stats.Int <= -pl->stats.Int)
        ob->stats.Int = -(pl->stats.Int - 1);
    else if (ob->stats.Int > MAX_STAT - pl->stats.Int)
        ob->stats.Int = MAX_STAT - pl->stats.Int;

    if (ob->stats.Wis <= -pl->stats.Wis)
        ob->stats.Wis = -(pl->stats.Wis - 1);
    else if (ob->stats.Wis > MAX_STAT - pl->stats.Wis)
        ob->stats.Wis = MAX_STAT - pl->stats.Wis;

    if (ob->stats.Pow <= -pl->stats.Pow)
        ob->stats.Pow = -(pl->stats.Pow - 1);
    else if (ob->stats.Pow > MAX_STAT - pl->stats.Pow)
        ob->stats.Pow = MAX_STAT - pl->stats.Pow;

    if (ob->stats.Cha <= -pl->stats.Cha)
        ob->stats.Cha = -(pl->stats.Cha - 1);
    else if (ob->stats.Cha > MAX_STAT - pl->stats.Cha)
        ob->stats.Cha = MAX_STAT - pl->stats.Cha;

    return ob;
}

/*
 * Stat draining by Vick 930307
 * (Feeling evil, I made it work as well now.  -Frank 8)
 */

// drain a random stat
void drain_stat(object_t *op)
{
    drain_specific_stat(op, RANDOM() % STAT_NROF);
}

// drain a specific stat
void drain_specific_stat(object_t *op, int deplete_stats)
{
    // such things could be done also in a global init
    // this way, EACH call we check first for NULL, and if we fail on find_archetype("depletion"),
    // we will call find_archetype again and again, luckly someone made it a llevBug, so when we flooding bugs server would stop
    static archetype_t *at = NULL;
    if (!at)
    {
        at = find_archetype("depletion");
        if (!at)
        {
            LOG(llevBug, "BUG: Couldn't find archetype depletion.\n");
            return;
        }
    }

    object_t *tmp = present_arch_in_ob(at, op); // we have an activ "depletion" object in op->inv
    if (!tmp) // if not, create a new "depletion" object
    {
        tmp = arch_to_object(at);
        tmp = insert_ob_in_ob(tmp, op);
        SET_FLAG(tmp, FLAG_APPLIED);

        // depleted players, can use potion, spells or priests to clean
        // mobs can't, so they get this effect temporary
        if (op->type != PLAYER)
        {
            tmp->stats.food = 122 + RANDOM() % 70;
            tmp->speed = 1.0;
            update_ob_speed(tmp);
            SET_FLAG(tmp, FLAG_IS_USED_UP);
        }
    }

    set_stat_value(&tmp->stats, deplete_stats, -1);

    FIX_PLAYER(op, "drain_specific_stat");
}

/* Drain the "real" level of a player or mob.
 * This can be permanent or temporary (if we use drain on a mob).
 * It works more or less like the depletion force
 * mode: 0 means permanent(until active removed), 1 means temporary,
 * then the effect removes itself.
 */
void drain_level(object_t *op, int level, int mode, int ticks)
{
    object_t *force;
    int original_level = op->level;

    if (op->level <= 1) /* level 1 mobs can't get drained any further */
        return;

    if (mode == 0)
        force = present_arch_in_ob(archetype_global._drain, op);
    else
        force = present_arch_in_ob_temp(archetype_global._drain, op);

    if (!force)
    {
        force = arch_to_object(archetype_global._drain);

        // todo clean this manipulation chain

        if (mode != 0) /* create a temp., self destructing force */
        {
            force->stats.food = ticks;
            force->speed = 1.0;
            update_ob_speed(force);
            SET_FLAG(force, FLAG_IS_USED_UP);
        }

        SET_FLAG(force, FLAG_APPLIED);

        SET_FLAG(op, FLAG_NO_FIX_PLAYER);
        force = insert_ob_in_ob(force, op); // we can't use insert_ob_in_ob to call intern FIX_PLAYER for us
        // because there are more adjustments on the force behind
        CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER);
     }

    /* we don't want drain to make the mob's level be at a value that shouldn't exist */
    original_level = force->level + op->level;
    force->level += level;
    if (force->level < 1 || force->level >= original_level)
        force->level = original_level - 1; /* cap force->level at one below the mob's original undrained level */

    FIX_OBJECT(force, op, "drain_level");

    if (op->type == PLAYER)
        ndi(NDI_UNIQUE, 0, op, "You lose a level!");
}

/* helper function to catch double applied items from same type (like 2 helms at once for example) */

// setting the player equipment pointer
// validates if pointer is NULL
// if not it clears apply flag, inform clients and log this
// return 0 also stops fix_player for this item
static inline int set_player_equipment(player_t *pl, object_t *optr, int num)
{
    /* this should not happen ... */
    if (pl->equipment[num] != NULL)
    {
        CLEAR_FLAG(optr, FLAG_APPLIED);
        OBJECT_UPDATE_UPD(optr, UPD_FLAGS);
        LOG(llevDebug, "FIX_PLAYER BUG: Item %s for player %s on place %d is already set!\n", STRING_OBJ_NAME(optr), STRING_OBJ_NAME(pl->ob), num);
        return 0;
    }

    pl->equipment[num] = optr;

    return 1;
}

/* calculate speed through carrying, weight & encumbrance for fix_player() and fix_player_weight() */
static inline void set_speed_encumbrance(object_t *op, player_t *pl)
{
    int tmp_speed_enc = pl->speed_enc;
    float speed_factor = 0.0f;

    /* calculate the increase/decrease multiplier */
    pl->speed_enc = 1000 - (pl->speed_enc_base + pl->speed_reduce_from_disease);

    /* now... if we carry more as weight_limit - encumbrance limit (aka around 65%) then we have a speed decrease */
    if (op->carrying > (sint32) (pl->weight_limit - pl->speed_enc_limit))
    {
        /* the * 1.15f is the trick. We add 15% because we don't want 0% speed (rooted) */
        speed_factor = (float)(op->carrying - (sint32) (pl->weight_limit - pl->speed_enc_limit))
            / ((float)pl->speed_enc_limit * 1.15f);
        /* speed_factor should be now something between 0.15 and x.0 (when weight is normal) */

        /* we never "overtaxe" like in nethack. We want avoid a "side effect" rooting effect when
         * we draw away strength. The decreased damage and base speed is worse enough.
         * We *always* allow with 15% min moving
         */
        if (speed_factor < 0.0f)
            speed_factor = 0.0f;
        else if (speed_factor > 0.85f) /* we never lose more as 85% of our speed by weight. unlogical, but key game element */
            speed_factor = 0.85f;

        pl->speed_enc -= (int)(speed_factor * 1000.0f); /* remove the missing f % from speed_enc */
    }

    if (pl->speed_enc == tmp_speed_enc) /* speed is unchanged! */
        return;

    if (pl->speed_enc < 150)
        pl->speed_enc = 150;
    else if (pl->speed_enc > 1000)
        pl->speed_enc = 1000;

    /* now we have ->speed filled with our base speed and speed_enc with % of speed we are allowed */
    op->speed = op->arch->clone.speed * (((float)pl->speed_enc) / 1000.0f);
    op->speed += pl->speed_bonus * 0.0875f * pl->speed_enc / 1000.0f;

    /* lets have a fair min. speed.
    * When we have added smooth scrolling, the whole
    * handling will change so or so. MT-06.2005
    */
    if (op->speed < 0.05f)
        op->speed = 0.05f; /* ouch */
    else if (op->speed > 1.5f)
        op->speed = 1.5f;

    if (op->speed > op->arch->clone.speed)
    {
        pl->speed_enc += (int)((1.0f - speed_factor) * op->speed / op->arch->clone.speed * 100);
    }

    update_ob_speed(op);
}

/* this is a special function handling inventory changes for a player
 * where the result is only a different weight - and the issues (speed) around it.
 * Its for example called from split object functions
 * It can be called instead of fix_player() when we are sure that nothing has
 * changed as the player carrying value.
 * We adjust speed and send the new values to the client.
 */

// here is no fix for the weight, we only call set_speed_encumbrance to calc the player speed
// weight fixing is done in RegrowBurdenTree or inital in sum_weight
void fix_player_weight(object_t *op)
{
    player_t *pl;
    if (!op || !(pl = CONTR(op)))
        return;

    int old_speed_enc = pl->speed_enc;
    set_speed_encumbrance(op, pl);

    char *format_str;
    int diff = pl->speed_enc - old_speed_enc;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(speed %+1.1f%%)~";
        else
            format_str = "(speed %+1.1f%%)";
        ndi(NDI_UNIQUE | NDI_RED, 0, op, format_str, 0.1f * diff);
    }
}

// this function calculates a + b, but don't overflow/underflow min/max
// it is limited to int type and could still overflow when used with to big values
// it has no sanity check for min/max values
int sum_in_range(int a, int b, int min, int max)
{
    a += b;
    if (a < min) return min;
    if (a > max) return max;
    return a;
}

// this can be used instead of fix_player, when only light need to be recalced
// what is with negativ glow_radius items ? atm they don't work
// would be funny to let players run around with the halloween jack helm in pitch black
void fix_player_light(player_t *pl)
{
    object_t *who = pl->ob;
    object_t *tmp;

    int old_glow = who->glow_radius; // remember old value
    int light;

    // let's try this, if sa wants to walk around invisible, then don't reveal him with light effects
    // there is also no need to browse inv for light items
    if (pl->gmaster_invis)
    {
        light = 0;
        // except they have applied a TYPE_LIGHT_APPLY with glow_radius then use this (only for fun)
        // todo toogle to gmaster_invis mode need a call to fix_player or at least fix_player_light
        if (pl->equipment[PLAYER_EQUIP_ITEM])
        {
            tmp = pl->equipment[PLAYER_EQUIP_ITEM];
            if (tmp->type == TYPE_LIGHT_APPLY && tmp->glow_radius > 0)
                light = tmp->glow_radius;
        }
    }
    else
    {
        light = who->arch->clone.glow_radius; // init new value with arch definition

        // browse applied items
        for (tmp = who->inv; tmp != NULL; tmp = tmp->below)
            if (QUERY_FLAG(tmp, FLAG_APPLIED))
                 if (tmp->glow_radius > light)
                     light = tmp->glow_radius;
    }

    who->glow_radius = light;

    if (old_glow != light)
    {
        msp_t *msp = MSP_KNOWN(who);
        adjust_light_source(msp, light - old_glow); // adjust_light_source wants the relative change
    }
}

// get the pl->equipment number in relation to ob->type
// return pl->equipment number or -1
// for type RING return is first ring num in list -> see player.h
int find_equipment_pointer_number_by_type(object_t *ob)
{
    switch (ob->type)
    {
        case ARROW:
            if (ob->subtype < SUBTYPE_MISSILE_THROW)
                return PLAYER_EQUIP_AMUN; // amunition
            // throwing weapons return PLAYER_EQUIP_BOW
            // fall through
        case BOW:
        case WAND:
        case ROD:
        case HORN:
            return PLAYER_EQUIP_BOW;
         case WEAPON:
            return PLAYER_EQUIP_WEAPON1;
        case TYPE_ITEM:
        case TYPE_LIGHT_APPLY:
            return PLAYER_EQUIP_ITEM;
        case RING:
            // in this case the return slot, must not be the correct ring slot
            // rings need always a special logic, see apply_equipment and fix_player
            // but for a simple type check if this object needs a slot it's enough
            return PLAYER_EQUIP_RRING;
        case AMULET:
            return PLAYER_EQUIP_AMULET;
        case BRACERS:
            return PLAYER_EQUIP_BRACER;
        case ARMOUR:
            return PLAYER_EQUIP_MAIL;
        case SHIELD:
            return PLAYER_EQUIP_SHIELD;
        case GIRDLE:
            return PLAYER_EQUIP_GIRDLE;
        case HELMET:
            return PLAYER_EQUIP_HELM;
        case SHOULDER:
            return PLAYER_EQUIP_SHOULDER;
        case LEGS:
            return PLAYER_EQUIP_LEGS;
        case BOOTS:
            return PLAYER_EQUIP_BOOTS;
        case GLOVES:
            return PLAYER_EQUIP_GAUNTLET;
        case CLOAK:
            return PLAYER_EQUIP_CLOAK;
    }
    return -1; // this type has no pl->equipment pointer
}

// search if there is a pl->equipment pointer targeting ob
// return pl->equipment number or -1
// no NULL check for pl and ob
// call with ob == NULL you get the first pl->equipment number pointing on NULL
int find_equipment_pointer_number_by_object(player_t *pl, object_t *ob)
{
    int i;
    for (i = 0; i < PLAYER_EQUIP_MAX; i++)
    {
        if (pl->equipment[i] == ob)
            return i;
    }
    return -1;
}

// small extraction of fix_player, when we only need to fix player_equipment_pointers
void fix_player_equipment_pointers(player_t *pl)
{
    memset(&pl->equipment, 0, sizeof(pl->equipment)); // clean
    // and reassign player_equipment_pointers
    object_t *tmp;
    for (tmp = pl->ob->inv; tmp != NULL; tmp = tmp->below)
    {
        if (QUERY_FLAG(tmp, FLAG_APPLIED))
        {
            switch (tmp->type)
            {
                case ARROW:
                    if (tmp->subtype < SUBTYPE_MISSILE_THROW) // amunition
                    {
                        set_player_equipment(pl, tmp, PLAYER_EQUIP_AMUN);
                        break;
                    }
                    // throwing weapon
                    // fall through
                case BOW:
                case WAND:
                case ROD:
                case HORN:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_BOW);
                    break;
                case WEAPON:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_WEAPON1);
                    break;
                case TYPE_ITEM:
                case TYPE_LIGHT_APPLY:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_ITEM);
                    break;
                case RING:
                    // first applied ring we find goes right
                    if (pl->equipment[PLAYER_EQUIP_RRING] == NULL)
                        pl->equipment[PLAYER_EQUIP_RRING] = tmp; // we set pointer ourself, no need to call set_player_equipment
                    else // second goes left
                        set_player_equipment(pl, tmp, PLAYER_EQUIP_LRING); // third should be catched and unapplied here
                    break;
                case AMULET:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_AMULET);
                    break;
                case BRACERS:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_BRACER);
                    break;
                case ARMOUR:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_MAIL);
                    break;
                case SHIELD:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_SHIELD);
                    break;
                case GIRDLE:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_GIRDLE);
                    break;
                case HELMET:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_HELM);
                    break;
                case SHOULDER:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_SHOULDER);
                    break;
                case LEGS:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_LEGS);
                    break;
                case BOOTS:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_BOOTS);
                    break;
                case GLOVES:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_GAUNTLET);
                    break;
                case CLOAK:
                    set_player_equipment(pl, tmp, PLAYER_EQUIP_CLOAK);
                    break;
            }
        }
    }
}

// centralized jump in with redirection switches
// we can still jumpin manuelly in FIX_PLAYER, fix_player_weight, fix_monster, ...
#ifdef DEBUG_FIX_OBJECT
void fix_object(object_t *what, object_t *where, char *debug_msg)
#else
void fix_object(object_t *what, object_t *where)
#endif
{
    if (QUERY_FLAG(where, FLAG_NO_FIX_PLAYER)) // skip order for all situations (player, monster, ...)
    {
#ifdef DEBUG_FIX_OBJECT
        LOG(llevDebug, "FIX_OBJECT *SKIP*(what: %s [%x])(where: %s[%x]): >> %s\n",
            STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
        return;
    }

    if (where->type == PLAYER) // directly in player
    {
        // redirect non system to fix_player_weight saves a lot cpu ticks
        if (QUERY_FLAG(what, FLAG_SYS_OBJECT))
        {
            // we save more cpu ticks when we only call fixplayer, when what is in our white list
            if (what->type == FORCE || // this needs for sure a fixplayer
                what->type == TYPE_SKILL || // needs a fixplayer (e.g. attack skill toogle, results in different stats)
                what->type == TYPE_QUEST_CONTAINER || // not sure if this really need to kick a full fix_player
                (what->type == TYPE_GUILD_FORCE && what->subtype == SUBTYPE_GUILD_IN)) // this needs for sure a fixplayer
                {
#ifdef DEBUG_FIX_OBJECT
                    LOG(llevDebug, "FIX_OBJECT -> FIX_PLAYER(what: %s [%x])(where: %s[%x]): >> %s)\n",
                        STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
                    FIX_PLAYER(where, "fix_object()");
                    return;
                }
#ifdef DEBUG_FIX_OBJECT
                else
                {
                    LOG(llevDebug, "FIX_OBJECT -> FIX_PLAYER *SKIP*(what: %s [%x])(where: %s[%x]): >> %s)\n",
                        STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
                    return;
                }
#endif
        }
        else // no system
        {
#ifdef DEBUG_FIX_OBJECT
            LOG(llevDebug, "FIX_OBJECT -> fix_player_weight(what: %s [%x])(where: %s[%x]): >> %s)\n",
                STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
            fix_player_weight(where);
            return;
        }
    }
    else if (where->type == MONSTER)
    {

        if (what->type == FORCE) // lets try to call fix_monster only for forces
        {
#ifdef DEBUG_FIX_OBJECT
            LOG(llevDebug, "FIX_OBJECT -> FIX_MONSTER(what: %s [%x])(where: %s[%x]): >> %s)\n",
            STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
            FIX_MONSTER(where, "fix_object"); // atm fix monster handles strict only type == MONSTER
            return;
        }
#ifdef DEBUG_FIX_OBJECT
        else
        {
            LOG(llevDebug, "FIX_OBJECT -> FIX_MONSTER *SKIP*(what: %s [%x])(where: %s[%x]): >> %s)\n",
            STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
            return;
       }
#endif
    }
    else // no player and no monster, but could be we are in an env of a player/monster
    {
        // now the case where we insert in an env inside player, where we only need to call a fix_player_weight(env)
        while (where->env != NULL)
        {
            where = where->env;
            if (where->type == PLAYER)
            {
                if (!QUERY_FLAG(where, FLAG_NO_FIX_PLAYER))
                {
#ifdef DEBUG_FIX_OBJECT
                    LOG(llevDebug, "FIX_OBJECT -> fix_player_weight(what: %s [%x])(where: %s[%x]): >> %s)\n",
                        STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
                    fix_player_weight(where);
                    return;
                }
                break;
            }
            // we can't check here for a monster in same iteration, because a monster can be picked up by sa
        }
    }
    // we could check here for an env in a monster
    // but this would mainly only needed, if we want to build a carry system for monsters
    // atm I don't see, we want do this
    // also monsters load their ammo directly in their bows (see -> fix_monster)
    // so another reason to ignore the case env in monster

#ifdef DEBUG_FIX_OBJECT
        LOG(llevDebug, "FIX_OBJECT *NOTHING*(what: %s [%x])(where: %s[%x]): >> %s)\n",
            STRING_OBJ_NAME(what), what->count, STRING_OBJ_NAME(where), where->count, debug_msg);
#endif
}

/*
 * Updates all abilities given by applied objects in the inventory
 * of the given object.  Note: This function works for both monsters
 * and players; the "player" in the name is purely an archaic inheritance.
 */
/* July 95 - inserted stuff to handle new skills/exp system - b.t.
   spell system split, grace points now added to system  --peterm
 */
/* Oct 02 - i reworked this function in all parts. Beside a major speed up, i split it
 * in a player and a monster function. All calls goes still to fix_player, but it filters
 * the mobs out and call fix_monster. This function is still a heavy weight. There
 * is a lot of abuse and redundant call of this function, so it is worth to monitor it. MT
 */

// made hp, sp, grace max and regen working on weapons/range weapons (this fixes non working +50 hp on elven hunter)
// catch overflow on stats (str, dex, con, int, pow, wis, cha)
// started to clean the function to build first a sum inside the loop and
// to do the stat min/max caps at end of loop and not each time on manipulation
// todo we still have a lot manipulations need to be cleaned
// also redundance, unnessary math and unclean logics

#ifdef DEBUG_FIX_PLAYER
void fix_player(object_t *op, char *debug_msg)
#else
void fix_player(object_t *op)
#endif
{
    if (QUERY_FLAG(op, FLAG_NO_FIX_PLAYER)) // skip order for all situations (player, monster, ...)
    {
#ifdef DEBUG_FIX_PLAYER
        LOG(llevDebug, "FIX_PLAYER *SKIP*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        return;
    }
    if (op->type == MONSTER)
    {
#ifdef DEBUG_FIX_PLAYER
        LOG(llevDebug, "FIX_PLAYER *MONSTER*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        FIX_MONSTER(op, "fix_player");
        return;
    }
    if (op->type != PLAYER)
    {
#ifdef DEBUG_FIX_PLAYER
        LOG(llevDebug, "FIX_PLAYER *INVALID*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        return;
    }
#ifdef DEBUG_FIX_PLAYER
    LOG(llevDebug, "FIX_PLAYER(%s [%x]): >> %s)\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif

    int                 snare_penalty = 0, slow_penalty = 0, skill_level_drain = 0, skill_level_max = 1;
    int                 tmp_item, old_glow, max_boni_hp = 0, max_boni_sp = 0, max_boni_grace = 0;
    int                 i, j, inv_flag, inv_see_flag, light;
    float               weapon_speed_mod = 0.0f;
    sint8               tmp_deflect_castable = 0;
    sint8               tmp_deflect_missile = 0;
    int                 temp_fumble = 0;
    int                 resists_boni[NROFATTACKS], resists_mali[NROFATTACKS];
    int                 potion_resist_boni[NROFATTACKS], potion_resist_mali[NROFATTACKS], potion_attack[NROFATTACKS];
    object_t           *tmp, *tmp_ptr, *skill_weapon = NULL, *applied_skill = NULL;
    player_t           *pl;
    float               f;
    msp_t               *msp;
    sint32 maxhp, hp;
    sint16 maxsp, sp, maxgrace, grace;

    // we use hp, sp, grace on player object for current hp, sp, grace, where it is on items for the regen definition
    // that's reason we have sint32 on hp regen
    sint32 sum_gen_hp;
    sint16 sum_gen_sp, sum_gen_grace;
    sint16 sum_ac, sum_wc, sum_dam;
    float sum_weapon_speed;

    // I use sint16 instead of stat_t alias sint8 here, to not run in overflows
    // todo we should change/replace stat_t to/by sint16
    sint16 sum_str, sum_dex, sum_con, sum_wis, sum_cha, sum_int, sum_pow;

    msp = MSP_KNOWN(op);

    // to have a reference object to "old" player stats before the fix
    // this way we can show players their relative changes
    object_t old; // this is NO pointer
    memcpy(&old, op, sizeof(object_t));

    // avoids looping this function, when we jump in possible recursions (inserting, removing items)
    SET_FLAG(op, FLAG_NO_FIX_PLAYER);

    pl = CONTR(op);
    int old_spell_fumble = pl->spell_fumble;
    int old_gen_hp = pl->gen_hp;
    int old_gen_sp = pl->gen_sp;
    int old_gen_grace = pl->gen_grace;
    int old_dps = pl->dps;
    int old_dist_wc = pl->dist_wc;
    int old_dist_dps = pl->dist_dps;
    int old_dist_action_time = pl->dist_action_time;
    int old_speed_enc = pl->speed_enc;

    inv_flag = inv_see_flag = 0;

    pl->speed_enc_base = pl->speed_reduce_from_disease = 0;
    pl->speed_enc = pl->dist_dps = pl->dist_wc = -1;
    pl->speed_bonus = 0;
    pl->dist_action_time = 0;

    op->stats.maxhp = op->arch->clone.stats.maxhp;
    op->stats.maxsp = op->arch->clone.stats.maxsp;
    op->stats.maxgrace = op->arch->clone.stats.maxgrace;

    // init op stats with orig_stats
    op->stats.Str = pl->orig_stats.Str;
    op->stats.Dex = pl->orig_stats.Dex;
    op->stats.Con = pl->orig_stats.Con;
    op->stats.Int = pl->orig_stats.Int;
    op->stats.Wis = pl->orig_stats.Wis;
    op->stats.Pow = pl->orig_stats.Pow;
    op->stats.Cha = pl->orig_stats.Cha;

    // init natural wc/ac/dam settings
    op->stats.ac = op->arch->clone.stats.ac;
    op->stats.wc = op->arch->clone.stats.wc; // used melee only
    op->stats.dam = op->arch->clone.stats.dam; // used melee only
    // pl->dist_wc and pl->dist.dist_dps is used for range
    // pl->wc_bonus and pl->dam_bonus is used for both

    // init regen with default (0.1) - this is enough to regen 1 point standing AND fighting in early game
    pl->gen_hp = 1; pl->gen_sp = 1; pl->gen_grace = 1;

    op->manashield_level = 0; // atm this can only come from a force in player, so init it here with 0

    // init sums
    sum_str = 0, sum_dex = 0, sum_con = 0, sum_int = 0, sum_wis = 0, sum_pow = 0, sum_cha = 0;
    sum_ac = 0, sum_wc = 0, sum_dam = 0;
    sum_gen_hp = 0; sum_gen_sp = 0; sum_gen_grace = 0;

    sum_weapon_speed = 0.0f;

    validate_skills(pl);
    pl->guild_force = pl->selected_weapon = pl->skill_weapon = NULL;
    pl->quest_one_drop = pl->quests_done = pl->quests_type_kill = pl->quests_type_normal = NULL;
    pl->wc_bonus = pl->dam_bonus = pl->spell_fumble = pl->exp_bonus = pl->encumbrance = 0;
    pl->set_skill_weapon = pl->set_skill_archery = NO_SKILL_READY;
    pl->reserved_hp = pl->reserved_sp = pl->reserved_grace = 0;

    // I didn't know this is also here, I changed non guild players exp to no bonus.
    // We don't want use these mechanics to balance game exp for non guild members.
    // If they play guild less they don't get any bonus/restrictions
    // could be cleaner code, if we use values from default guild_force arch
    // instead of having below hardcoded logic multiply times and redundant in code
    pl->base_skill_group[0] = -1;
    pl->base_skill_group[1] = -1;
    pl->base_skill_group[2] = -1;
    pl->base_skill_group_exp[0] = 0;
    pl->base_skill_group_exp[1] = 0;
    pl->base_skill_group_exp[2] = 0;

    /* for players, we adjust with the values */
    op->weight_limit = op->arch->clone.weight_limit;

    old_glow = op->glow_radius;
    light = op->arch->clone.glow_radius;

    op->deflect_castable = op->arch->clone.deflect_castable;
    op->deflect_missile = op->arch->clone.deflect_missile;
    op->speed = op->arch->clone.speed;
    op->weapon_speed = op->arch->clone.weapon_speed;
    op->path_attuned = op->arch->clone.path_attuned;
    op->path_repelled = op->arch->clone.path_repelled;
    op->path_denied = op->arch->clone.path_denied;
    op->terrain_flag = op->arch->clone.terrain_flag; // reset terrain moving abilities

    /* only adjust skills which has no own level/exp values */
    if (op->chosen_skill &&
        op->chosen_skill->last_eat == NONLEVELING &&
        op->chosen_skill->skillgroup)
    {
        op->chosen_skill->level = op->chosen_skill->skillgroup->level;
    }

    SHSTR_FREE(op->slaying);

    /* HOTFIX: we parted refl_xxx from can_refl_xxx */
    CLEAR_FLAG(op, FLAG_REFL_MISSILE);
    CLEAR_FLAG(op, FLAG_REFL_CASTABLE);

    CLEAR_FLAG(op, FLAG_EATING);

    if (QUERY_FLAG(op, FLAG_IS_INVISIBLE))
        inv_flag = 1;
    if (QUERY_FLAG(op, FLAG_SEE_INVISIBLE))
        inv_see_flag = 1;
    if (!QUERY_FLAG(&op->arch->clone, FLAG_XRAYS))
        CLEAR_FLAG(op, FLAG_XRAYS);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_CAN_PASS_THRU))
        CLEAR_MULTI_FLAG(op, FLAG_CAN_PASS_THRU);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_IS_ETHEREAL))
        CLEAR_MULTI_FLAG(op, FLAG_IS_ETHEREAL);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_IS_INVISIBLE))
        CLEAR_MULTI_FLAG(op, FLAG_IS_INVISIBLE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_SEE_INVISIBLE))
        CLEAR_FLAG(op, FLAG_SEE_INVISIBLE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_LIFESAVE))
        CLEAR_FLAG(op, FLAG_LIFESAVE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_STEALTH))
        CLEAR_FLAG(op, FLAG_STEALTH);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_BLIND))
        CLEAR_FLAG(op, FLAG_BLIND);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_SLOWED))
        CLEAR_FLAG(op, FLAG_SLOWED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_FEARED))
        CLEAR_FLAG(op, FLAG_FEARED);
    /* rooted is set when a snare effect has reached 100% */
    if (!QUERY_FLAG(&op->arch->clone, FLAG_ROOTED))
        CLEAR_FLAG(op, FLAG_ROOTED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_CONFUSED))
        CLEAR_FLAG(op, FLAG_CONFUSED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_PARALYZED))
        CLEAR_FLAG(op, FLAG_PARALYZED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_FLYING))
        CLEAR_MULTI_FLAG(op, FLAG_FLYING);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_LEVITATE))
        CLEAR_MULTI_FLAG(op, FLAG_LEVITATE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_REFL_CASTABLE))
        CLEAR_FLAG(op, FLAG_REFL_CASTABLE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_REFL_MISSILE))
        CLEAR_FLAG(op, FLAG_REFL_MISSILE);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_UNDEAD))
        CLEAR_FLAG(op, FLAG_UNDEAD);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_SEE_IN_DARK))
        CLEAR_FLAG(op, FLAG_SEE_IN_DARK);

    memset(&potion_resist_boni, 0, sizeof(potion_resist_boni));
    memset(&potion_resist_mali, 0, sizeof(potion_resist_mali));
    memset(&potion_attack, 0, sizeof(potion_attack));
    memset(&pl->equipment, 0, sizeof(pl->equipment));

    /* initializing player arrays from the values in player archetype clone:  */
    memcpy(&op->attack, &op->arch->clone.attack, sizeof(op->attack));
    memcpy(&op->resist, &op->arch->clone.resist, sizeof(op->resist));
    for (i = 0; i < NROFATTACKS; i++)
    {
        if (op->resist[i] > 0)
        {
            resists_boni[i] = op->resist[i];
            resists_mali[i] = 0;
        }
        else
        {
            resists_mali[i] = -(op->resist[i]);
            resists_boni[i] = 0;
        }
    }

    for (i = 0; i < NROFSKILLGROUPS; i++)
        pl->highest_skill[i] = NULL;

    // check if applied amunition is valid
    // with the memset reset above this is never triggering
    /*if (pl->equipment[PLAYER_EQUIP_AMUN])
    {
        if (!pl->equipment[PLAYER_EQUIP_BOW] || pl->equipment[PLAYER_EQUIP_BOW]->type != BOW ||
            pl->equipment[PLAYER_EQUIP_AMUN]->subtype != pl->equipment[PLAYER_EQUIP_BOW]->subtype)
        {
            // wrong amunition - unapply it
            CLEAR_FLAG(pl->equipment[PLAYER_EQUIP_AMUN], FLAG_APPLIED);
            OBJECT_UPDATE_UPD(pl->equipment[PLAYER_EQUIP_AMUN], UPD_FLAGS);
            pl->equipment[PLAYER_EQUIP_AMUN] = NULL;
        }
    }*/

    // with the memset reset above this is never triggering
    /*if (pl->equipment[PLAYER_EQUIP_WEAPON1])
    {
        if (!pl->skill_ptr[pl->set_skill_weapon]) // weapon without the skill applied
        {
            LOG(llevBug, "BUG: fix_player(): player %s has weapon selected but not the skill #%d!!!\n",
                STRING_OBJ_NAME(op), pl->set_skill_weapon);
            (void)apply_equipment(op, pl->equipment[PLAYER_EQUIP_WEAPON1],
                AP_UNAPPLY | AP_IGNORE_CURSE);
            pl->equipment[PLAYER_EQUIP_WEAPON1] = NULL;
        }
    }*/

// inventory loop

// adjust guildforces boni/mali
// adjust some values in relation to quest containers
// get the best skill in relation to exp and the best skill in relation to damage
// adjust applied objects
// adjust glowing after validating all applied objects

    // browse player inventory, check first for unapplied non system objects, then check for apply flag, then check applied objects
    for (tmp = op->inv; tmp != NULL; tmp = tmp_ptr)
    {
        tmp_ptr = tmp->below;

        uint32 tmpflags[NUM_FLAGS_32];
        /* Remember tmp->flags. They PROBABLY won't be changed here but various
         * illegalities can force an object to be unapplied, etc. */
        for (i = 0; i < NUM_FLAGS_32; i++)
        {
            tmpflags[i] = tmp->flags[i];
        }

// guild force

        if (tmp->type == TYPE_GUILD_FORCE && tmp->subtype == SUBTYPE_GUILD_IN)
        {
            pl->guild_force = tmp;
            if (tmp->stats.Str) sum_str += tmp->stats.Str;
            if (tmp->stats.Dex) sum_dex += tmp->stats.Dex;
            if (tmp->stats.Con) sum_con += tmp->stats.Con;
            if (tmp->stats.Int) sum_int += tmp->stats.Int;
            if (tmp->stats.Wis) sum_wis += tmp->stats.Wis;
            if (tmp->stats.Pow) sum_pow += tmp->stats.Pow;
            if (tmp->stats.Cha) sum_cha += tmp->stats.Cha;

            if (tmp->stats.ac) sum_ac += tmp->stats.ac;
            // guild force has not split between mellee/range weapon wc/damage
            if (tmp->stats.wc) sum_wc += tmp->stats.wc;
            if (tmp->stats.dam) sum_dam += tmp->stats.dam;

            // guild bonus uses twisted logic, positive weapon speed there (guilds.lua) means we need to sub this here
            if (tmp->weapon_speed) weapon_speed_mod -= tmp->weapon_speed; // this is weapon speed for melee and range

            if (tmp->stats.hp) sum_gen_hp += tmp->stats.hp;
            if (tmp->stats.sp) sum_gen_sp += tmp->stats.sp;
            if (tmp->stats.grace) sum_gen_grace += tmp->stats.grace;

            if (tmp->stats.maxhp) max_boni_hp += tmp->stats.maxhp;
            if (tmp->stats.maxsp) max_boni_sp += tmp->stats.maxsp;
            if (tmp->stats.maxgrace) max_boni_grace += tmp->stats.maxgrace;

            pl->base_skill_group[0] = tmp->last_eat;
            pl->base_skill_group[1] = tmp->last_sp;
            pl->base_skill_group[2] = tmp->last_heal;
            pl->base_skill_group_exp[0] = tmp->last_grace;
            pl->base_skill_group_exp[1] = tmp->magic;
            pl->base_skill_group_exp[2] = tmp->state;

            for (i = 0; i < NROFATTACKS; i++)
            {
                if (tmp->resist[i] > 0)
                    resists_boni[i] += tmp->resist[i];
                else
                    resists_mali[i] -= tmp->resist[i];
                op->attack[i] += tmp->attack[i];
            }
            continue;
        }

// quest container

        else if (tmp->type == TYPE_QUEST_CONTAINER)
        {
            /* one drop container */
            /* TODO: this should be replaced with a switch statement */
            if (tmp->subtype == SUBTYPE_QUEST_CONTAINER_ONEDROP)
            {
                pl->quest_one_drop = tmp;
                pl->quest_one_drop_count = tmp->count;
            }
            else if(tmp->subtype == SUBTYPE_QUEST_CONTAINER_DONE)
            {
                pl->quests_done = tmp;
                pl->quests_done_count = tmp->count;
            }
            else if(tmp->subtype == SUBTYPE_QUEST_CONTAINER_NORMAL)
            {
                pl->quests_type_normal = tmp;
                pl->quests_type_normal_count = tmp->count;
            }
            else if(tmp->subtype == SUBTYPE_QUEST_CONTAINER_KILL)
            {
                pl->quests_type_kill = tmp;
                pl->quests_type_kill_count = tmp->count;
            }
            else /* this really should not happens... */
            {
                LOG(llevBug,"BUG: fix_player(): found illegal quest container (st: %d) in player %s\n",
                    tmp->subtype, STRING_OBJ_NAME(op));
                remove_ob(tmp);
            }
            continue;
        }

// skills

       else if (tmp->type == TYPE_SKILL)
        {
            /* create list of highest skills */
            if (!pl->highest_skill[tmp->magic] || tmp->stats.exp > pl->highest_skill[tmp->magic]->stats.exp)
                pl->highest_skill[tmp->magic] = tmp;

            /* TODO: no "crafting/trade" skills here */
            /* get highest single skill - thats our "main" skill */
            if (tmp->level > skill_level_max)
                skill_level_max = tmp->level;
            /* lets remember the best bare hand skill */
            if (tmp->stats.dam > 0)
            {
                if (!skill_weapon || skill_weapon->stats.dam < tmp->stats.dam)
                    skill_weapon = tmp;
            }
        }

// applied items

        if (QUERY_FLAG(tmp, FLAG_APPLIED))
        {
            switch (tmp->type)
            {
                // filter out applied containers
                case CONTAINER:
                    continue;

                case WAND:
                case ROD:
                case HORN:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_BOW))
                        continue;

                    goto fix_player_weapon;

                    break;

                /* throw/arrow dam & wc are dynmically calculated in the do_throw() function */
                case ARROW:
                    if (tmp->subtype < SUBTYPE_MISSILE_THROW) // amunition
                    {
                        if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_AMUN))
                            continue;
                        break;
                    }
                    // throwing weapon
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_BOW))
                        continue;
                    break;

                /* bow dam/wc are also added in the fire functions */ // is this still?
                // bow dam/wc is calculated behind this loop checking directly the PLAYER_EQUIP_BOW slot
                case BOW:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_BOW))
                        continue;

                    if (tmp->subtype == RANGE_WEAP_BOW)
                        pl->set_skill_archery = SK_RANGE_BOW;
                    else if (tmp->subtype == RANGE_WEAP_XBOWS)
                        pl->set_skill_archery = SK_RANGE_XBOW;
                    else
                        pl->set_skill_archery = SK_RANGE_SLING;

                    goto fix_player_weapon;

                    break;

                case WEAPON:
                  /* Weapons need weapon speed. If it has none, lets unapply
                   * it. We could use a default value but if it fails this
                   * basic requirement, who knows what else is wrong with it? */
                  if (!tmp->weapon_speed)
                  {
                      LOG(llevBug, "BUG:: %s:fix_player(): %s applied weapon %s[%d] without weapon speed -- unapplying!\n",
                          __FILE__, STRING_OBJ_NAME(op), STRING_OBJ_NAME(tmp), TAG(tmp));
                      ndi(NDI_UNIQUE | NDI_RED, 0, op, "You sense that your weapon is bugged so you unapply it!");
                      (void)apply_equipment(op, tmp, AP_UNAPPLY | AP_IGNORE_CURSE);
                      pl->equipment[PLAYER_EQUIP_WEAPON1] = NULL;

                      continue;
                  }
                  else
                  {
                      if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_WEAPON1))
                      {
                          continue;
                      }

                      pl->selected_weapon = tmp; /* thats our weapon */
                      pl->encumbrance += (sint16) (3 * tmp->weight / 1000);

                      if ((i = tmp->subtype % 4) == WEAP_1H_IMPACT)
                      {
                          pl->set_skill_weapon = SK_MELEE_IMPACT;
                      }
                      else if (i == WEAP_1H_SLASH)
                      {
                          pl->set_skill_weapon = SK_MELEE_SLASH;
                      }
                      else if (i == WEAP_1H_CLEAVE)
                      {
                          pl->set_skill_weapon = SK_MELEE_CLEAVE;
                      }
                      else
                      {
                          pl->set_skill_weapon = SK_MELEE_PIERCE;
                      }

                      // wc and damage of a melee weapon only count for melee!
                      if (tmp->stats.wc)
                      {
                          op->stats.wc += tmp->stats.wc;
                          if (tmp->magic)
                              op->stats.wc += tmp->magic;
                      }
                      if (tmp->stats.dam)
                      {
                          sint32 d = tmp->stats.dam;
                          if (tmp->magic) d += tmp->magic;
                          // condition/and quality changes
                          float df = 0.01f * tmp->item_condition;
                          df *= QUALITY_FACTOR(tmp->item_quality);
                          op->stats.dam = (sint32)(df * d);
                          // todo would be better to adjust the damage bonus from skill level only on the weapon_sp
                          // but this is minor problem atm, could be a player char has some base damage
                          // then quality/condition of weapon would "adjust" this too
                          // atm the adjustment from the skill level is behind this loop
                      }

                      op->weapon_speed = tmp->weapon_speed;

                      if (tmp->slaying)
                      {
                          SHSTR_FREE_AND_ADD_STRING(op->slaying, tmp->slaying);
                      }

                      goto fix_player_weapon;
                  }

                  break;

                case TYPE_LIGHT_APPLY:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_ITEM))
                        continue;
                    break;

                case TYPE_ITEM:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_ITEM))
                        continue;
                    goto fix_player_armour;

                case TYPE_SKILL:
                    applied_skill = tmp;
                    break;

                case RING:
                    // first applied ring we find goes right
                    if (pl->equipment[PLAYER_EQUIP_RRING] == NULL)
                        pl->equipment[PLAYER_EQUIP_RRING] = tmp;
                    else // second goes left
                        if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_LRING)) // third should be catched here
                            continue;
                    goto fix_player_no_armour;
                case AMULET:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_AMULET))
                        continue;
                  if (tmp->last_grace)
                      pl->exp_bonus += tmp->last_grace;
                  goto fix_player_no_armour;

                case BRACERS:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_BRACER))
                        continue;
                    goto fix_player_armour;
                case ARMOUR:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_MAIL))
                        continue;
                    pl->encumbrance += (int) tmp->weight / 1000;
                    goto fix_player_armour;
                case SHIELD:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_SHIELD))
                        continue;
                    pl->encumbrance += (int) tmp->weight / 2000;
                    goto fix_player_armour;
                case GIRDLE:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_GIRDLE))
                        continue;
                    goto fix_player_armour;
                case HELMET:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_HELM))
                        continue;
                    goto fix_player_armour;
                case SHOULDER:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_SHOULDER))
                        continue;
                    goto fix_player_armour;
                case LEGS:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_LEGS))
                        continue;
                    goto fix_player_armour;
                case BOOTS:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_BOOTS))
                        continue;
                    goto fix_player_armour;
                case GLOVES:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_GAUNTLET))
                        continue;
                    goto fix_player_armour;
                case CLOAK:
                    if (!set_player_equipment(pl, tmp, PLAYER_EQUIP_CLOAK))
                        continue;
// jump in armour
fix_player_armour:
                    pl->speed_enc_base += tmp->last_sp;
// jump in non armour like rings
fix_player_no_armour:
                    // wc and damage of non weapons go to mellee and range
                    // for weapons this must be done inside switch logic
                    if (tmp->stats.wc)
                    {
                        pl->wc_bonus += tmp->stats.wc;
                        if (tmp->magic)
                            pl->wc_bonus += tmp->magic;
                    }

                    if (tmp->stats.dam)
                    {
                        // if damage on weapons scales to condition/quali, we should use same scaling for damage on armour/rings
                        sint32 d = tmp->stats.dam;
                        if (tmp->magic) d += tmp->magic;
                        // condition/and quality changes
                        float df = 0.01f * tmp->item_condition;
                        df *= QUALITY_FACTOR(tmp->item_quality);
                        pl->dam_bonus += (sint32)(df * d);
                    }

// jumpin for weapon (range/melee), devices
fix_player_weapon:
                    temp_fumble += tmp->last_heal; // spell fumble

                    if (tmp->stats.ac)
                    {
                        sum_ac += tmp->stats.ac;
                        if (tmp->magic)
                            sum_ac += tmp->magic;
                    }

                    if (tmp->stats.maxhp)
                        max_boni_hp += tmp->stats.maxhp;
                    if (tmp->stats.maxsp)
                        max_boni_sp += tmp->stats.maxsp;
                    if (tmp->stats.maxgrace)
                        max_boni_grace += tmp->stats.maxgrace;

                    if (tmp->stats.sp)
                        sum_gen_sp += tmp->stats.sp;
                    if (tmp->stats.grace)
                        sum_gen_grace += tmp->stats.grace;
                    if (tmp->stats.hp)
                        sum_gen_hp += tmp->stats.hp;

                    if (tmp->stats.Str)
                        sum_str += tmp->stats.Str;
                    if (tmp->stats.Dex)
                        sum_dex += tmp->stats.Dex;
                    if (tmp->stats.Con)
                        sum_con += tmp->stats.Con;
                    if (tmp->stats.Int)
                        sum_int += tmp->stats.Int;
                    if (tmp->stats.Wis)
                        sum_wis += tmp->stats.Wis;
                    if (tmp->stats.Pow)
                        sum_pow += tmp->stats.Pow;
                    if (tmp->stats.Cha)
                        sum_cha += tmp->stats.Cha;

                    if (tmp->stats.exp) // player speed
                        pl->speed_bonus += tmp->stats.exp;

                    break;

                /* now calc resistance and stuff for all the rest applyable objects! */
                /* i am not 100% sure this is safe for *all* objects - i have used for that
                 * reason not default here. */
                case TYPE_FOOD_FORCE:
                    SET_FLAG(op, FLAG_EATING);
                    goto fix_player_jump_resi;

                case TYPE_AGE_FORCE:
                    pl->age_force = tmp; /* store our age force */
                    pl->age = tmp->stats.hp;
                    pl->age_max = tmp->stats.maxhp;
                    pl->age_add = tmp->stats.sp;
                    pl->age_changes = tmp->stats.grace;
                    if (pl->age >= (sint16) (((float) pl->age_max / 100.0f) * 60.0f))
                        SET_FLAG(op, FLAG_IS_AGED);
                    else
                        CLEAR_FLAG(op, FLAG_IS_AGED);
                    goto fix_player_jump_resi;

                case FORCE:
                    if (tmp->subtype == SUBTYPE_FORCE_SNARE)
                    {
                        if (tmp->last_heal >= 100)
                            SET_FLAG(op, FLAG_ROOTED);
                        snare_penalty += tmp->last_heal;
                    }
                    else if (tmp->subtype == SUBTYPE_FORCE_PARALYZE)
                        SET_FLAG(op, FLAG_PARALYZED);
                    else if (tmp->subtype == SUBTYPE_FORCE_CONFUSED)
                        SET_FLAG(op, FLAG_CONFUSED);
                    else if (tmp->subtype == SUBTYPE_FORCE_BLIND)
                        SET_FLAG(op, FLAG_BLIND);
                    else if (tmp->subtype == SUBTYPE_FORCE_FEAR)
                        SET_FLAG(op, FLAG_FEARED);
                    else if (tmp->subtype == SUBTYPE_FORCE_SLOWED) /* slowness */
                    {
                        slow_penalty += tmp->last_heal;
                        SET_FLAG(op, FLAG_SLOWED);
                    }
                    else if (tmp->subtype == SUBTYPE_FORCE_DRAIN) /* level drain */
                    {
                        // normaly we do something like drain = present_arch_in_ob(archetype_global._drain, player);
                        // to grap the drain object and get the drain level from
                        // present_arch_in_ob logic takes the first match and stops the search
                        // so, we should do here same and not add all matches to a sum
                        // we take only the first, but we are fixplayer here, if we find more we fix this
                        if (skill_level_drain)
                        {
                            // more than 2 drain objects in one char
                            // normally this should not happen, but sa mechanic can pickup drain objects from other players
                            LOG(llevDebug, "DEBUG:: %s:fix_player(): multiply drain object in %s!\n",
                                __FILE__, STRING_OBJ_NAME(op));
                            remove_ob(tmp);
                        }
                        else
                        {
                            skill_level_drain = tmp->level;
                        }
                    }
                    else if (tmp->subtype == SUBTYPE_FORCE_POISON) /* applied poison  */
                    {
                        if (tmp->stats.Str) sum_str += tmp->stats.Str;
                        if (tmp->stats.Dex) sum_dex += tmp->stats.Dex;
                        if (tmp->stats.Con) sum_con += tmp->stats.Con;
                        if (tmp->stats.Int) sum_int += tmp->stats.Int;
                        if (tmp->stats.Wis) sum_wis += tmp->stats.Wis;
                        if (tmp->stats.Pow) sum_pow += tmp->stats.Pow;
                        if (tmp->stats.Cha) sum_cha += tmp->stats.Cha;
                    }
                    else if (tmp->subtype == SUBTYPE_FORCE_POTION) /* applied potion  */
                    {
                        if (tmp->stats.Str) sum_str += tmp->stats.Str;
                        if (tmp->stats.Dex) sum_dex += tmp->stats.Dex;
                        if (tmp->stats.Con) sum_con += tmp->stats.Con;
                        if (tmp->stats.Int) sum_int += tmp->stats.Int;
                        if (tmp->stats.Wis) sum_wis += tmp->stats.Wis;
                        if (tmp->stats.Pow) sum_pow += tmp->stats.Pow;
                        if (tmp->stats.Cha) sum_cha += tmp->stats.Cha;

                        // collect highest/lowest resistance
                        for (i = 0; i < NROFATTACKS; i++)
                        {
                            if (tmp->resist[i] > potion_resist_boni[i])
                                potion_resist_boni[i] = tmp->resist[i];
                            else if (tmp->resist[i] < potion_resist_mali[i])
                                potion_resist_mali[i] = tmp->resist[i];

                            // collect highest attack
                            // no attack mali - this is a unsigned value
                            if (tmp->attack[i] > potion_attack[i])
                                potion_attack[i] = tmp->attack[i];
                        }
                        break;
                    }
                    else // all other forces
                    {
                        pl->speed_enc_base += tmp->last_sp;

                        // I added mana shield here, we could also add a subtype for the mana shield force? todo?
                        if (tmp->manashield_level) op->manashield_level = tmp->manashield_level;

                        if (tmp->stats.Str) sum_str += tmp->stats.Str;
                        if (tmp->stats.Dex) sum_dex += tmp->stats.Dex;
                        if (tmp->stats.Con) sum_con += tmp->stats.Con;
                        if (tmp->stats.Int) sum_int += tmp->stats.Int;
                        if (tmp->stats.Wis) sum_wis += tmp->stats.Wis;
                        if (tmp->stats.Pow) sum_pow += tmp->stats.Pow;
                        if (tmp->stats.Cha) sum_cha += tmp->stats.Cha;

                        if (tmp->stats.wc)
                        {
                            pl->wc_bonus += tmp->stats.wc;
                            if (tmp->magic)
                                pl->wc_bonus += tmp->magic;
                        }

                        // I changed this, that damage also goes to melee and range like the wc bonus above
                        if (tmp->stats.dam)
                        {
                            pl->dam_bonus += tmp->stats.dam;
                            if (tmp->magic)
                                pl->dam_bonus += tmp->magic;
                        }

                        if (tmp->stats.ac)
                        {
                            sum_ac += tmp->stats.ac;
                            if (tmp->magic)
                                sum_ac += tmp->magic;
                        }

                        if (tmp->weapon_speed)
                            weapon_speed_mod += tmp->weapon_speed;

                        if (tmp->subtype == SUBTYPE_FORCE_RESERVATION)
                        {
                            pl->reserved_hp += tmp->stats.hp;
                            pl->reserved_sp += tmp->stats.sp;
                            pl->reserved_grace += tmp->stats.grace;
                        }
                        else
                        {
                            if (tmp->stats.maxhp)
                                op->stats.maxhp += tmp->stats.maxhp;
                            if (tmp->stats.maxsp)
                                op->stats.maxsp += tmp->stats.maxsp;
                            if (tmp->stats.maxgrace)
                                op->stats.maxgrace += tmp->stats.maxgrace;
                        }
                    }
                    goto fix_player_jump_resi;

                case DISEASE:
                case SYMPTOM:
                    pl->speed_reduce_from_disease = tmp->last_sp;

                    if (tmp->stats.Str) sum_str += tmp->stats.Str;
                    if (tmp->stats.Dex) sum_dex += tmp->stats.Dex;
                    if (tmp->stats.Con) sum_con += tmp->stats.Con;
                    if (tmp->stats.Int) sum_int += tmp->stats.Int;
                    if (tmp->stats.Wis) sum_wis += tmp->stats.Wis;
                    if (tmp->stats.Pow) sum_pow += tmp->stats.Pow;
                    if (tmp->stats.Cha) sum_cha += tmp->stats.Cha;

fix_player_jump_resi:

                    /* calculate resistance and attacks */
                    for (i = 0; i < NROFATTACKS; i++)
                    {
                        /* we add resists boni/mali */
                        if (tmp->resist[i] > 0)
                        {
                            if (tmp->resist[i] >= 100)
                                resists_boni[i] = 100;
                            else if (resists_boni[i] < 100)
                                resists_boni[i] += ((100 - resists_boni[i]) * tmp->resist[i]) / 100;
                        }
                        else if (tmp->resist[i] < 0)
                            resists_mali[i] += ((100 - resists_mali[i]) * (-tmp->resist[i])) / 100;

                        /* and we use adding attack boni - i set this for 120% max...
                         * exclude all what is damaging itself with attack[] */
                        if (tmp->type != DISEASE &&
                            tmp->type != SYMPTOM &&
                            (tmp->type != FORCE ||
                             tmp->subtype != SUBTYPE_FORCE_POISON))
                        {
                            if (tmp->attack[i] > 0)
                            {
                                if ((op->attack[i] + tmp->attack[i]) <= 120)
                                    op->attack[i] += tmp->attack[i];
                                else
                                    op->attack[i] = 120;
                            }
                        }
                    }
                    break;

                default:
                    LOG(llevDebug, "DEBUG: fix_player(): unexpected applied object %s (%d)(clear flag now!)\n", STRING_OBJ_NAME(tmp), tmp->type);
                    CLEAR_FLAG(tmp, FLAG_APPLIED);
                    OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
                    continue;
            }/*switch*/

            op->terrain_flag |= tmp->terrain_type;    /* we just add a given terrain */
            op->path_attuned |= tmp->path_attuned;
            op->path_repelled |= tmp->path_repelled;
            op->path_denied |= tmp->path_denied;

            if (QUERY_FLAG(tmp, FLAG_LIFESAVE))
                SET_FLAG(op, FLAG_LIFESAVE);
            if (QUERY_FLAG(tmp, FLAG_REFL_CASTABLE))
                SET_FLAG(op, FLAG_REFL_CASTABLE);
            if (QUERY_FLAG(tmp, FLAG_REFL_MISSILE))
                SET_FLAG(op, FLAG_REFL_MISSILE);
            if (QUERY_FLAG(tmp, FLAG_STEALTH))
                SET_FLAG(op, FLAG_STEALTH);
            if (QUERY_FLAG(tmp, FLAG_UNDEAD) && !QUERY_FLAG(&op->arch->clone, FLAG_UNDEAD))
                SET_FLAG(op, FLAG_UNDEAD);
            if (QUERY_FLAG(tmp, FLAG_XRAYS))
                SET_FLAG(op, FLAG_XRAYS);
            if (QUERY_FLAG(tmp, FLAG_BLIND))
                SET_FLAG(op, FLAG_BLIND);
            if (QUERY_FLAG(tmp, FLAG_SEE_IN_DARK))
                SET_FLAG(op, FLAG_SEE_IN_DARK);

            if (QUERY_FLAG(tmp, FLAG_SEE_INVISIBLE))
                SET_FLAG(op, FLAG_SEE_INVISIBLE);
            if (QUERY_FLAG(tmp, FLAG_MAKE_INVISIBLE))
                SET_MULTI_FLAG(op, FLAG_IS_INVISIBLE);
            if (QUERY_FLAG(tmp, FLAG_CAN_PASS_THRU))
                SET_MULTI_FLAG(op, FLAG_CAN_PASS_THRU);
            if (QUERY_FLAG(tmp, FLAG_MAKE_ETHEREAL))
                SET_MULTI_FLAG(op, FLAG_IS_ETHEREAL);
            if (QUERY_FLAG(tmp, FLAG_LEVITATE))
                SET_MULTI_FLAG(op, FLAG_LEVITATE);

            if (QUERY_FLAG(tmp, FLAG_FLYING))
                SET_MULTI_FLAG(op, FLAG_FLYING);

 // glow radius

            // here is the correct place to adjust the glow radius
            // so only validated and applied items can adjust the glow_radius
            // non equiped items like bard's ring or phoenix feather should not grant light
            // forces need also to be applied to be activ
            // so we can still build a force like a mage light spell or a holy aura
            if (tmp->glow_radius > light)
            {
                light = tmp->glow_radius;
            }
        } /* if applied */

        /* Update the client if anything has changed about tmp. */
        for (i = 0; i < NUM_FLAGS_32; i++)
        {
            if (tmp->flags[i] != tmpflags[i])
            {
                OBJECT_UPDATE_UPD(tmp, UPD_FLAGS);
                break;
            }
        }
    } // loop

    // atm MIN_STAT is 1 and MAX_STAT is 125, stat_t is sint8
    // we must stay in range of sint8, later we can go higher if we changes stat_t to sint16

    if (sum_str) op->stats.Str = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Str + sum_str));
    if (sum_dex) op->stats.Dex = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Dex + sum_dex));
    if (sum_con) op->stats.Con = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Con + sum_con));
    if (sum_int) op->stats.Int = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Int + sum_int));
    if (sum_wis) op->stats.Wis = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Wis + sum_wis));
    if (sum_pow) op->stats.Pow = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Pow + sum_pow));
    if (sum_cha) op->stats.Cha = (stat_t) MAX(MIN_STAT, MIN(MAX_STAT, op->stats.Cha + sum_cha));

    // theoretically we could go for 0 regen
    // but there is a min check at other place to don't go under 1
    // so makes no sense to go under 1 here
    // we have no overflow check here, sint16/32 should be enough range

    if (sum_gen_hp) pl->gen_hp = MAX(1, pl->gen_hp + sum_gen_hp);
    if (sum_gen_sp) pl->gen_sp = MAX(1, pl->gen_sp + sum_gen_sp);
    if (sum_gen_grace) pl->gen_grace = MAX(1, pl->gen_grace + sum_gen_grace);

    if (sum_ac) op->stats.ac += sum_ac; // negativ ac is allowed
    if (sum_wc) op->stats.wc += sum_wc; // negativ wc is allowed
    if (sum_dam) op->stats.dam += sum_dam; // we cap dam later to min 1 damage

    // str goes only in melee
    op->stats.dam += 5 * (op->stats.Str - 10); // superior strength would be a little higher than superior damage
    // damage goes in melee and range
    if (pl->dam_bonus) op->stats.dam += pl->dam_bonus; // pl->dam_bonus uses the server format

    // at this point op->weapon speed is the speed value of the used melee weapon or the player themselves
    // player base speed it mostly useless, we overwrite it with weapon speed or skill speed (punch)
    if (pl->set_skill_weapon == NO_SKILL_READY) // no weapon
    {
        if (skill_weapon)
        {
            pl->skill_weapon = skill_weapon;

            if (skill_weapon->slaying)
            {
                SHSTR_FREE_AND_ADD_STRING(op->slaying, skill_weapon->slaying);
            }

            /* now we must add this special skill attack */
            for (i = 0; i < NROFATTACKS; i++)
            {
                if (skill_weapon->attack[i])
                {
                    op->attack[i] += skill_weapon->attack[i];
                    if (op->attack[i] > 120)
                        op->attack[i] = 120;
                }
            }

            // here we overwrite
            op->weapon_speed = skill_weapon->weapon_speed - 0.01f * skill_weapon->level;

            // here we add
            op->stats.ac += skill_weapon->stats.ac + skill_weapon->level / 2;
            op->stats.wc += skill_weapon->stats.wc + skill_weapon->level / 2;
            op->stats.dam += (sint32) ((float) (op->stats.dam + skill_weapon->stats.dam) * LEVEL_DAMAGE(skill_weapon->level));
        }
        else
        {
            LOG(llevInfo, "INFO:: %s:fix_player(): Player %s has no HTH skill!\n",
                __FILE__, STRING_OBJ_NAME(op));
        }
    }
    else // weapon in hand
    {
        object_t *sk = pl->skill_ptr[pl->set_skill_weapon];
        sint8 slevel = sk->level;

        // becoming a master in a weapon skill, means not only you can better attack with your weapon
        // this means also you can better defend
        op->stats.ac += sk->stats.ac + slevel / 2;
        op->stats.wc += sk->stats.wc + slevel / 2;
        op->stats.dam = (sint32) ((float) (op->stats.dam + sk->stats.dam) * LEVEL_DAMAGE(slevel));

        op->weapon_speed -= 0.01f * slevel; // weapon speed adjustment by level should be relative to the skill/weapon
    }

// bow damage

    // setup the distance weapon && calculate the distance dps/wc/time values for the client (visual values)
    if (pl->equipment[PLAYER_EQUIP_BOW])
    {
        if (pl->equipment[PLAYER_EQUIP_BOW]->type == BOW || pl->equipment[PLAYER_EQUIP_BOW]->type == ARROW)
        {
            object_t *skill_ptr;
            int tmp_dam, tmp_wc, tmp_time;

            if ((tmp = pl->equipment[PLAYER_EQUIP_BOW])->type == ARROW)
            {
                skill_ptr = pl->skill_ptr[SK_THROWING];
                tmp_dam = tmp_wc = tmp_time = 0;

            }
            else // calc ammo
            {
                if (tmp->subtype == RANGE_WEAP_BOW)
                    skill_ptr = pl->skill_ptr[SK_RANGE_BOW];
                else if (tmp->subtype == RANGE_WEAP_XBOWS)
                    skill_ptr = pl->skill_ptr[SK_RANGE_XBOW];
                else
                    skill_ptr = pl->skill_ptr[SK_RANGE_SLING];

                tmp_dam = tmp->stats.dam;
                tmp_wc = tmp->stats.wc;
                if (tmp->magic)
                {
                  tmp_dam += tmp->magic;
                  tmp_wc += tmp->magic;
                }
                tmp_time = tmp->last_grace;

                /* map it over to the real arrow */
                tmp = pl->equipment[PLAYER_EQUIP_AMUN];
            }

            /* a last sanity check with emergency jmp */
            if (!skill_ptr || !tmp)
                goto no_skill_ptr_jmp;

            if (tmp->stats.dam) tmp_dam += tmp->stats.dam;
            if (tmp->stats.wc) tmp_wc += tmp->stats.wc;
            if (tmp->magic)
            {
                tmp_dam += tmp->magic;
                tmp_wc += tmp->magic;
            }

            // adjust damage by condition and quality
            f = 0.01f * pl->equipment[PLAYER_EQUIP_BOW]->item_condition;
            f *= QUALITY_FACTOR(pl->equipment[PLAYER_EQUIP_BOW]->item_quality);
            tmp_dam = (int)(f * tmp_dam);

            tmp_time += tmp->last_grace; // sling is defined 7, bow 8, crossbow 9, throwing weapon 10
            // pticks_second is defined with 8, so atm 8 is weapon speed 1.0

            // at this point tmp_dam, tmp_wc, tmp_time is from range weapon and ammo

            tmp_time += skill_ptr->last_grace; // add skill base speed
            // atm we have no base speed for range skills, so makes no sense to calc skill level bonus relativ to skill base value

            // sling starts with 7, we should cap the speed on 4 (thats 0.5 weapon speed)
            // so there is not much range for sling speedup
            // so 20, 40, 60, 80, 100 steps and shift so 60 is neutral

            // speed in relation to level
            // 1 is +3 (+0.375) sling 10, bow 11, crossbow 12, throwing 13
            // 20 +2 +(+0.250) sling 9
            // 40 +1 (+0.125) sling 8
            // 60 0 sling 7
            // 80 -1 (-0.125) sling 6
            // 100 -2 (-0.250) sling 5
            // using an if/else logic here could be faster than this math
            tmp_time += 3 - (int) (0.05f * skill_ptr->level); // add skill level bonus/malus

            // add guild force speed value, guilds should not grant more than 1 (0.125) speed bonus for range
            if (pl->guild_force &&
                pl->guild_force->weapon_speed)
            {
                 // guilds.lua uses positiv float to make weapons faster
                 // we need subtract this here and multiply it with pticks_second (8)
                 tmp_time -= (int)(pl->guild_force->weapon_speed * pticks_second);
            }

            if (tmp_time < 4) tmp_time = 4; //  min cap for range (ws 0.5)

            // adjusting ac is done outside here for all items "some" lines below (it's collected in sum_ac)

            // add skill base wc and skill level bonus wc
            tmp_wc += skill_ptr->stats.wc + skill_ptr->level / 2;
            // add dex bonus/malus, dex should grant similiar bonus like it do to melee
            tmp_wc += (op->stats.Dex - 10) / 2; // dex influences wc each 2 points, where 10 is neutral
            // add all other wc bonus/malus calced before in loop and write it to pl->dist_wc
            pl->dist_wc = tmp_wc + pl->wc_bonus; // pl->wc bonus is bonus for melee and weapon

            tmp_dam += pl->dam_bonus; // pl->dam_bonus uses the server format
            // add all the other damage boni before the skill level scaling
            // +10 damage on a ring/armour should be scaled same way than +10 damage on a weapon

            // adjust damage by skill level
            tmp_dam = (int) ((float) tmp_dam * LEVEL_DAMAGE(skill_ptr->level));

            // wrap str and dex in pure damage makes no sense, dex goes wc and crit now
            // str buff on crossbow makes no sense, also not that much sense on bow or sling
            // perhaps a little more sense for throwing, but I think best is to remove str also in total here
            // throwing weapons need a damage buff themselves on skill or need better throwing weapons

            pl->dist_dps = tmp_dam / 10;  // somehow someone decided that we need to scale down now by / 10
            // so looks like server uses intern *10 for the damage values
            // we scale this down by / 10 to get real damage, cap it to min 1, add the % attack boni,
            // calc the dps and finally shift it by *10 for the client transfer

            if (pl->dist_dps < 1)
                pl->dist_dps = 1;

            /* in pl->dist_dps is now only the "real" dmg this item does - now calculate human readable dps */
            for (tmp_item = i = 0; i <= LAST_ATNR_ATTACK; i++) /* collect the dmg parts */
                tmp_item += tmp->attack[i];

            f = RANGED_DELAY_TIME * tmp_time; /* the action time */

            /* because we transfer dps as INT to the client, we store it right shifted >>1 */
            pl->dist_dps = (int) ( 0.1f * pl->dist_dps * tmp_item / f); // 0.01f * 10.0f = 0.1f

            /* last work - cast the swing time to INT for transfering */
            pl->dist_action_time = (int)(f * 1000.0f);
        }
        else
        {
no_skill_ptr_jmp:
            /* show '**' in the range weapon area of the client */
            pl->dist_dps = -2;
            pl->dist_wc = -1;
        }
    }
    else
    {
       /* show '--' in the range weapon area of the client */
        pl->dist_dps = -1;
        pl->dist_wc = -1;
    }

    if (weapon_speed_mod) op->weapon_speed += weapon_speed_mod;

    // min cap for weapon swing
    if (op->weapon_speed < 0.5f) op->weapon_speed = 0.5f;

    op->stats.dam = op->stats.dam / 10; // downscale to real damage (server uses *10 format)
    // so this is the rule breaker, everywhere we use raw dam format on ob->stats.dam (like rings, weapons ...)
    // and here we say, ey lets scale it down to real damage
    // e.g. RoA raw 60 is real 6.0

    if (op->stats.dam < 1) op->stats.dam = 1; // give at least one damage when we hit something

    /* now collect all our real armour stuff - this will now add *after* all force
     * or non potion effects effecting resist, attack or protection - also this will
     * give us a sorted adding.
     * But the most important point is that we calc *here* and only here the equipment
     * quality modifier for players.
     * Note, that for bows/arrows the calculation is done "one the fly" when the
     * throw/fire object is created! */
    for (j = 0; j < PLAYER_EQUIP_MAX; j++)
    {
        if (pl->equipment[j])
        {
            tmp = pl->equipment[j];
            f = (float) QUALITY_FACTOR(tmp->item_quality) * (float) tmp->item_condition / 100.0f;

            /* calculate resistance and attacks */
            for (i = 0; i < NROFATTACKS; i++)
            {
                /* we add resists boni/mali */
                if (tmp->resist[i] > 0 && resists_boni[i]<100)
                {
                    tmp_item = (int) ((float) tmp->resist[i] * f);
                    if (tmp_item >= 100)
                        resists_boni[i] = 100;
                    else
                        resists_boni[i] += ((100 - resists_boni[i]) * tmp_item) / 100;
                }
                else if (tmp->resist[i] < 0)
                    resists_mali[i] += ((100 - resists_mali[i]) * (-tmp->resist[i])) / 100;

                /* and we use adding attack boni - i set this for 120% max...
                 * exclude all what is damaging itself with attack[] */
                if (tmp->type != BOW && tmp->type != ARROW && tmp->type != ROD && tmp->type != WAND && tmp->type != HORN)
                {
                    if (tmp->attack[i] > 0)
                    {
                        tmp_item = tmp->attack[i];
                        if(i >= ATNR_GODPOWER) /* Important: Don't add condition to damage attack - we did it to dmg! */
                            tmp_item = (int) ((float)tmp_item * f);
                        if ((op->attack[i] + tmp_item) <= 120)
                            op->attack[i] += tmp_item;
                        else
                            op->attack[i] = 120;
                    }
                }
            }

            if (tmp->deflect_castable > 0)
            {
                tmp_deflect_castable += ((100 - tmp_deflect_castable) * tmp->deflect_castable) / 100;
            }
            else if (tmp->deflect_castable < 0)
            {
                tmp_deflect_castable -= ((100 - tmp_deflect_castable) * (-tmp->deflect_castable)) / 100;
            }

            if (tmp->deflect_missile > 0)
            {
                tmp_deflect_missile += ((100 - tmp_deflect_missile) * tmp->deflect_missile) / 100;
            }
            else if (tmp->deflect_missile < 0)
            {
                tmp_deflect_missile -= ((100 - tmp_deflect_missile) * (-tmp->deflect_missile)) / 100;
            }
        }
    }

    op->deflect_castable = MAX(MIN(tmp_deflect_castable, 100), 0);
    op->deflect_missile = MAX(MIN(tmp_deflect_missile, 100), 0);

    /* 'total resistance = total protections - total vulnerabilities'.
     * If there is an uncursed potion in effect, granting more protection
     * than that, we take: 'total resistance = resistance from potion'.
     * If there is a cursed (and no uncursed) potion in effect, we take
     * 'total resistance = vulnerability from cursed potion'.
     */

    /* now we add in all our values... we add in our potions effects as well as
     * our attack boni and/or protections. */
    for (j = 1, i = 0; i < NROFATTACKS; i++, j <<= 1)
    {
        if (potion_attack[i])
        {
            if ((op->attack[i] + potion_attack[i]) > 120)
                op->attack[i] = 120;
            else
                op->attack[i] += potion_attack[i];
        }

        /* add in the potion resists boni/mali */
        if (potion_resist_boni[i] > 0 && resists_boni[i] < 100)
        {
            if (potion_resist_boni[i] >= 100)
                resists_boni[i] = 100;
            else
                resists_boni[i] += ((100 - resists_boni[i]) * potion_resist_boni[i]) / 100;
        }

        if (potion_resist_mali[i] < 0)
            resists_mali[i] += ((100 - resists_mali[i]) * (-potion_resist_mali[i])) / 100;

        /* and generate the REAL resists of the player! */
        op->resist[i] = resists_boni[i] - resists_mali[i];
    }

    /* calculate the max. value what the player can carry */
    /* TODO: This is an approximation of what was here before -- allows 5kg for
     * each point of Str > 10.
     *
     * -- Smacky 20150714 */
    /* I (hopefully) temporarily changed this until I can figure out a good way
     * to adjust stat boni. It's the same as the old version (i.e. it doesn't
     * use the stat_bonus table).
     * -- _people_ 20160601
     */

    // op->weight_limit base value is 105 kg (human male)
    // above str 10 + 5 kg each point
    // on str 1 we have 60 kg weight limit
    pl->weight_limit = op->weight_limit + 5000 * (op->stats.Str - 10);

    pl->gen_sp += MAX(op->stats.Int - 15, 0) / 2;
    pl->gen_grace += MAX(op->stats.Cha - 15, 0) / 2;

    /* we calculate this: we get weight_limit - ENCUMBRANCE_LIMIT %. Thats around 35% of the
    * value ATM. Thats our base. Then we check how much of this last 35% we really carry. Thats
    * our encumbrance value in % that we assign to speed_enc */
    pl->speed_enc_limit = (int) ((float) pl->weight_limit * ENCUMBRANCE_LIMIT); /* = 35% of our max value */

    /* CALCULATE REAL PLAYER SPEED */
    set_speed_encumbrance(op, pl);

    // let's try this, if sa wants to walk around invisible, then don't reveal him with light effects
    if (pl->gmaster_invis)
    {
        light = 0;
        // except they have applied a TYPE_LIGHT_APPLY with glow_radius then use this (only for fun)
        // todo toogle to gmaster_invis mode need a call to fix_player or at least fix_player_light
        if (pl->equipment[PLAYER_EQUIP_ITEM])
        {
            tmp = pl->equipment[PLAYER_EQUIP_ITEM];
            if (tmp->type == TYPE_LIGHT_APPLY && tmp->glow_radius > 0)
                light = tmp->glow_radius;
        }
    }

    op->glow_radius = light;
    if (old_glow != light)
    {
        adjust_light_source(msp, light - old_glow); // adjust_light_source wants the relative change
    }

    // atm fixplayer derives max level from best skill
    op->level = skill_level_max;
    if (op->level < 1)
    {
        LOG(llevBug, "FIX_PLAYER(%s): player has no skill or no skill with level > 0\n", STRING_OBJ_NAME(op));
        op->level = 1;
    }
    int real_player_level = op->level; // this is player level without drain

    // initial values are now set once on player init in addme_login_msg player_load and stored in index 1
    // also we can use the cache, if cache is still valid (pl->levhp[0] == 1)
    if (pl->levhp[0] == 0) // need to iterate and build the sum
    {
        maxhp = pl->levhp[1];
        for (i = 2; i <= real_player_level; i++) // we loop also the drained level, we want the sum for our cache
          maxhp += pl->levhp[i];

        pl->levhp_sum = maxhp; // cache this value
        pl->levhp[0] = 1; // and flag as actuell
    }
    else // use the cached value
    {
        maxhp = pl->levhp_sum;
    }

    // for sp we check against SKILLGROUP_MAGIC level
    int level_magic = pl->skillgroup_ptr[SKILLGROUP_MAGIC]->level;
    if (pl->levsp[0] == 0)
    {
        maxsp = pl->levsp[1];
        for (i = 2; i <= level_magic; i++)
          maxsp += pl->levsp[i];

        pl->levsp_sum = maxsp; // cache this value
        pl->levsp[0] = 1; // and flag as actuell
    }
    else
    {
        maxsp = pl->levsp_sum; // use the cached value
    }

    // for grace we check against SKILLGROUP_WISDOM level
    int level_wisdom = pl->skillgroup_ptr[SKILLGROUP_WISDOM]->level;
    if (pl->levgrace[0] == 0)
    {
        maxgrace = pl->levgrace[1];
        for (i = 2; i <= level_wisdom; i++)
          maxgrace += pl->levgrace[i];

        pl->levgrace_sum = maxgrace; // cache this value
        pl->levgrace[0] = 1; // and flag as actuell
    }
    else
    {
        maxgrace = pl->levgrace_sum; // use the cached value
    }

    // we need to sub the drained levels
    if (skill_level_drain > 0)
    {
        op->level -= skill_level_drain;
        if (op->level < 1)
        {
            LOG(llevBug, "FIX_PLAYER(%s): player has invalid drain leading to lvl < 1.\n", STRING_OBJ_NAME(op));
            op->level = 1;
        }

        for (i = op->level + 1; i <= real_player_level; i++)
            maxhp -= pl->levhp[i];

        // only sub drained levels, when they matching/overlapping the magic level
        int skill_level_drain_relativ = (level_magic - op->level) > 0 ? level_magic - op->level : 0;
        if (skill_level_drain_relativ > 0)
            for (i = op->level + 1; i <= op->level + skill_level_drain_relativ; i++)
                maxsp -= pl->levsp[i];

        // only sub drained levels, when they matching/overlapping the wisdom level
        skill_level_drain_relativ = (level_wisdom - op->level) > 0 ? level_wisdom - op->level : 0;
        if (skill_level_drain_relativ > 0)
            for (i = op->level + 1; i <= op->level + skill_level_drain_relativ; i++)
                maxgrace -= pl->levgrace[i];
    }

    // old logic. doing always on each fixplayer call the full iteration till drained level
    // with addionally 2 if checks (including 2 pointer cascading and one index) against skill groups

    /*
    for (i = 2; i <= pl->ob->level; i++)
    {
        maxhp += pl->levhp[i];

        if (i <= pl->skillgroup_ptr[SKILLGROUP_MAGIC]->level)
        {
            maxsp += pl->levsp[i];
        }

        if (i <= pl->skillgroup_ptr[SKILLGROUP_WISDOM]->level)
        {
            maxgrace += pl->levgrace[i];
        }
    }*/

    /* now adjust with the % of the stats mali/boni. */
    maxhp = (sint32)((float)maxhp * GET_STAT_MULTIPLIER(op->stats.Con)) + max_boni_hp;
    maxhp -= pl->reserved_hp;
    if (maxhp < 1)
        maxhp = 1;
    maxsp = (sint16)((float)maxsp * GET_STAT_MULTIPLIER(op->stats.Pow)) + max_boni_sp;
    maxsp -= pl->reserved_sp;
    if (maxsp < 1)
        maxsp = 1;
    maxgrace = (sint16)((float)maxgrace * GET_STAT_MULTIPLIER(op->stats.Wis)) + max_boni_grace;
    maxgrace -= pl->reserved_grace;
    if (maxgrace < 1)
        maxgrace = 1;

    /* now we calculate the regeneration points we get every reg heart beat */
    pl->reg_hp_num = (int)((float)maxhp * (float)pl->gen_hp / 1000.0f);
    if (pl->reg_hp_num < 1)
        pl->reg_hp_num = 1;
    pl->reg_sp_num = (int)((float)maxsp * (float)pl->gen_sp / 1000.0f);
    if (pl->reg_sp_num < 1)
        pl->reg_sp_num = 1;
    pl->reg_grace_num = (int)((float)maxgrace * (float)pl->gen_grace / 1000.0f);
    if (pl->reg_grace_num < 1)
        pl->reg_grace_num = 1;

    hp = op->stats.hp;
    op->stats.maxhp = maxhp;
    op->stats.hp = (hp >= 0 && hp <= maxhp) ? hp : maxhp;
    sp = op->stats.sp;
    op->stats.maxsp = maxsp;
    op->stats.sp = (sp >= 0 && sp <= maxsp) ? sp : maxsp;
    grace = op->stats.grace;
    op->stats.maxgrace = maxgrace;
    op->stats.grace = (grace >= 0 && grace <= maxgrace) ? grace : maxgrace;

    /* Calculate the spell fumble here because it is affected by int.
       read the above by temp_fumble to learn more. */
    pl->spell_fumble = temp_fumble + pl->encumbrance - op->stats.Int;

    int mod = (op->stats.Dex - 10) / 2; // dex influence ac/wc each 2 points, the wc change for range is done in bow logic above
    op->stats.ac += mod;
    op->stats.wc += pl->wc_bonus + mod;

    /* adjust swing speed and move speed by slow penalty */
    if (QUERY_FLAG(op, FLAG_FEARED))
    {
        op->stats.wc -= MAX(1, op->stats.wc / 8); /* 15% mali wc */
        op->stats.ac -= MAX(1, op->stats.ac / 8); /* 15% mali ac */
        slow_penalty += 15; /* add a 15% slowness factor to swing & movement */
    }

    /* first, we cap slow effects to 80% */
    if (slow_penalty > 80)
        slow_penalty = 80;

    if (slow_penalty)
    {
        snare_penalty += slow_penalty;
        op->weapon_speed *= 0.01f * (100 + slow_penalty);
    }

    /* we don't cap snare effects - if >=100% we set root flag */
    if (snare_penalty)
    {
        if (snare_penalty >= 100)
        {
            SET_FLAG(op, FLAG_ROOTED);
            op->speed = 0.0075f;
        }
        else
        {
            op->speed *= 0.01f * (100 - snare_penalty);
        }
    }

    /* this is right, root & paralyze flags will handle no movement
     * for all other movement penalties, this is the cap */
    if (op->weapon_speed < 0.15f)
        op->weapon_speed = 0.15f;

    // LOG(llevBug, "snare %d, slow %d weapon %f move %f\n", snare_penalty, slow_penalty, op->weapon_speed, op->speed);

    /* thats for the client ... */
    // this is ugly hack for client visual effect WS 0, but leading -3xxxx WS in client view when PARALYZED is ending
    /*if(QUERY_FLAG(op,FLAG_PARALYZED))
    {
        pl->weapon_sp = 0;
        pl->speed = 0;
    }
    else
    {
        if(QUERY_FLAG(op,FLAG_ROOTED))
            pl->speed = 0;
        else
        {
            pl->weapon_sp = (int) (op->weapon_speed * 1000.0f);
            pl->speed = op->speed;
        }
    }*/

    // this is better, server and client working synchronous
    pl->weapon_sp = (int) (op->weapon_speed * 1000.0f);
    pl->speed = op->speed;

    /* in stats.dam is now the real base damage we feed the attack function with. For the client
     * and for probing we need to show a better "human readable" value - damage per second = DPS */
    for (tmp_item = i = 0; i <= LAST_ATNR_ATTACK; i++) /* we can have more or less 100% damage output by attack modifiers */

        /* Screen through to make sure we aren't adding corruption attacks to DPS.
         * Some attacks such as psionic attack for HP and either mana or grace through corruption.
         * So corruption is the only one that needs to be ignored. */
        if (i != ATNR_CORRUPTION)
            tmp_item += op->attack[i];

    /* because we transfer dps as INT to the client, we store it right shifted >>1 */
    pl->dps = (int) (0.1f * op->stats.dam * tmp_item / op->weapon_speed); // 0.01f * 10.0f = 0.1f

    /* If op wasn't invisible and now is, or was and now isn't, update the layer. */
    if (!inv_flag &&
        QUERY_FLAG(op, FLAG_IS_INVISIBLE))
    {
        CLEAR_FLAG(op, FLAG_IS_INVISIBLE);
        msp_rebuild_slices_without(msp, op);
        SET_FLAG(op, FLAG_IS_INVISIBLE);
        msp_rebuild_slices_with(msp, op);
        OBJECT_UPDATE_VIS(op);
    }
    else if (inv_flag &&
             !QUERY_FLAG(op, FLAG_IS_INVISIBLE))
    {
        SET_FLAG(op, FLAG_IS_INVISIBLE);
        msp_rebuild_slices_without(msp, op);
        CLEAR_FLAG(op, FLAG_IS_INVISIBLE);
        msp_rebuild_slices_with(msp, op);
        OBJECT_UPDATE_VIS(op);
    }

    /* If op couldn't see invisible and now can, or could and now can't, send a
     * new below inventory to his client. */
    if ((!inv_see_flag &&
         QUERY_FLAG(op, FLAG_SEE_INVISIBLE)) ||
        (inv_see_flag &&
         !QUERY_FLAG(op, FLAG_SEE_INVISIBLE)))
    {
        esrv_send_below(pl);
    }

    // this flag was set above to "avoid looping" fix_player
    CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER);

    /* Update the client if anything has changed about op->flags. */
    for (i = 0; i < NUM_FLAGS_32; i++)
    {
        if (op->flags[i] != old.flags[i])
        {
            OBJECT_UPDATE_UPD(op, UPD_FLAGS);
            break;
        }
    }

    // on first player load, some pl->... values are not set
    // they will always trigger as a change here
    // we could catch this by an addionally flag or parameter
    // or we use one of these 0 values as flag
    // we can use player "speed" as flag. it's 0 before first fix_player call and later can't reach 0% because of it's min cap.

    if (old_speed_enc == 0)
        return;

    // this is the fix_player part to inform player about value changes

    // I changed output to be more compact
    // no need to spam player status text resist changes (could be massiv for resist all items with 32 stats)

    // I changed output to show relativ changes
    // players can see their absolut changes in client window

    // I added also more output for all the player doll values

    // todo cosmetics

    // I don't check for negativ values, this should not be on attack values
    // check if op jumps on ATNR_CONFUSION > 0 or jumps back on ATNR_CONFUSION == 0
    if (op->attack[ATNR_CONFUSION] > 0)
    {
        if (old.attack[ATNR_CONFUSION] == 0)
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "Your hands begin to glow red.");
    }
    else if (old.attack[ATNR_CONFUSION] > 0)
        ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Your hands stop glowing red.");

    // check if op FLAG_LIFESAVE has changed
    if (QUERY_FLAG(op, FLAG_LIFESAVE) != QUERY_FLAG(&old, FLAG_LIFESAVE))
    {
        if (QUERY_FLAG(op, FLAG_LIFESAVE))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You feel very protected.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "You don't feel protected anymore.");
        }
    }
    // check if op FLAG_REFL_MISSILE has changed
    // I don't think we use this for players anymore, we have deflect mechanics now
    if (QUERY_FLAG(op, FLAG_REFL_MISSILE) != QUERY_FLAG(&old, FLAG_REFL_MISSILE))
    {
        if (QUERY_FLAG(op, FLAG_REFL_MISSILE))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "A magic force shimmers around you.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "The magic force fades away.");
        }
    }
    // check if op FLAG_REFL_CASTABLE has changed
    // I don't think we use this for players anymore, we have deflect mechanics now
    if (QUERY_FLAG(op, FLAG_REFL_CASTABLE) != QUERY_FLAG(&old, FLAG_REFL_CASTABLE))
    {
        if (QUERY_FLAG(op, FLAG_REFL_CASTABLE))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You feel more safe now, somehow.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Suddenly you feel less safe, somehow.");
        }
    }

    // currently players can't reach these states, it could also break a lot map logics
    if (QUERY_FLAG(op, FLAG_FLYING) != QUERY_FLAG(&old, FLAG_FLYING))
    {
        if (QUERY_FLAG(op, FLAG_FLYING))
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You fly.");
        else if (QUERY_FLAG(op, FLAG_LEVITATE))
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You no longer fly. But you still levitate.");
        else
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You are back to ground!");
    }
    else if (QUERY_FLAG(op, FLAG_LEVITATE) != QUERY_FLAG(&old, FLAG_LEVITATE))
    {
        if (!QUERY_FLAG(op, FLAG_FLYING)) // ignore levitation changes, when player is flying
        {
            if (QUERY_FLAG(op, FLAG_LEVITATE))
                ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You levitate.");
            else
                ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You are back to ground!");
        }
    }

    /* becoming UNDEAD... a special treatment for this flag. Only those not
     * originally undead may change their status */
    if (!QUERY_FLAG(&op->arch->clone, FLAG_UNDEAD))
        if (QUERY_FLAG(op, FLAG_UNDEAD) != QUERY_FLAG(&old, FLAG_UNDEAD))
        {
            if (QUERY_FLAG(op, FLAG_UNDEAD))
            {
                SHSTR_FREE_AND_ADD_STRING(op->race, "undead");
                ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Your lifeforce drains away!");
            }
            else
            {
                if (op->arch->clone.race)
                {
                    SHSTR_FREE_AND_ADD_STRING(op->race, op->arch->clone.race);
                }
                else
                {
                    SHSTR_FREE(op->race);
                }

                ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "Your lifeforce returns!");
            }
        }
    // check if op FLAG_STEALTH has changed
    if (QUERY_FLAG(op, FLAG_STEALTH) != QUERY_FLAG(&old, FLAG_STEALTH))
    {
        if (QUERY_FLAG(op, FLAG_STEALTH))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You walk more quietly.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "You walk more noisily.");
        }
    }
    // check if op FLAG_SEE_INVISIBLE has changed
    if (QUERY_FLAG(op, FLAG_SEE_INVISIBLE) != QUERY_FLAG(&old, FLAG_SEE_INVISIBLE))
    {
        if (QUERY_FLAG(op, FLAG_SEE_INVISIBLE))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You see invisible things.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Your vision becomes less clear.");
        }
    }
    // check if op FLAG_IS_INVISIBLE has changed
    if (QUERY_FLAG(op, FLAG_IS_INVISIBLE) != QUERY_FLAG(&old, FLAG_IS_INVISIBLE))
    {
        if (QUERY_FLAG(op, FLAG_IS_INVISIBLE))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You become transparent.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "You can see yourself.");
        }
    }
    // check if op FLAG_BLIND has changed
    if (QUERY_FLAG(op, FLAG_BLIND) != QUERY_FLAG(&old, FLAG_BLIND))
    {
        if (QUERY_FLAG(op, FLAG_BLIND))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "You are blinded.");
            CONTR(op)->update_los = 1;
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Your vision returns.");
            CONTR(op)->update_los = 1;
        }
    }
    // check if op FLAG_SEE_IN_DARK has changed
    if (QUERY_FLAG(op, FLAG_SEE_IN_DARK) != QUERY_FLAG(&old, FLAG_SEE_IN_DARK))
    {
        if (QUERY_FLAG(op, FLAG_SEE_IN_DARK))
        {
            ndi(NDI_UNIQUE | NDI_WHITE, 0, op, "Your vision is better in the dark.");
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "You see less well in the dark.");
        }
    }
    // check if op FLAG_XRAYS has changed
    if (QUERY_FLAG(op, FLAG_XRAYS) != QUERY_FLAG(&old, FLAG_XRAYS))
    {
        if (QUERY_FLAG(op, FLAG_XRAYS))
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Everything becomes transparent.");
            CONTR(op)->update_los = 1;
        }
        else
        {
            ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Everything suddenly looks very solid.");
            CONTR(op)->update_los = 1;
        }
    }

    // only react on vanishing mana shield, all other ndi is done in spell_effect.c cast_buff_force
    if (op->manashield_level != old.manashield_level && op->manashield_level == 0)
    {
        ndi(NDI_UNIQUE | NDI_GREY, 0, op, "Your mana shield fades away. The blue barrier is gone.");
    }

    char *buf_out = global_string_buf4096;
    char *pos; // position to write next text in buffer
    int   val; // how many chars sprintf has written (-1 error, we ignore here)
    *buf_out = '\0';
    pos = buf_out;
    val = 0;

    // thx to Gemini 2.5 Flash for helping me on the diff logic, so it works for all 6 cases
    // new 20 old 10   diff = 10
    // new 10 old 20   diff = -10
    // new +10 old -10 diff = +10 -(-10) = 20
    // new -10 old +10 diff = -10 -(+10) = -20
    // new -20 old -10 diff = -20 -(-10) = -10
    // new -10 old -20 diff = -10 -(-20) = +10

    // also i found out that we can't compare floats with == or !=
    // this is reason I multiplicate with *10 for each place behind the comma we want to include in the compare
    // for sure the ndi output must shift this later back to the format we want to print

    char *format_str; // %+d forces the + in output
    int diff = op->stats.ac - old.stats.ac;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(ac %+d)~"; // green is toogled on and off by ~
        else // diff < 0
            format_str = "(ac %+d)"; // red is default color picked by ndi command

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.wc - old.stats.wc;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(wc %+d)~";
        else
            format_str = "(wc %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    // this is normally a value, players can't see directly, they only can watch their damage hitting targets
    // stats.dam is here shifted down to real damage, but inside a sint16, so we lost the decimal place
    diff = op->stats.dam - old.stats.dam;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dam %+d)~";
        else
            format_str = "(dam %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    // this uses twisted colors (lower weapon_speed is better)
    diff = (int)(100.f * op->weapon_speed) - (int)(100.0f * old.weapon_speed);
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "(ws %+1.2f sec)";
        else
            format_str = "~(ws %+1.2f sec)~";

        val = sprintf(pos, format_str, 0.01f * diff);
        if (val > 0) pos += val;
    }

    diff = pl->dps - old_dps;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dps %+1.1f)~";
        else
            format_str = "(dps %+1.1f)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    // client has this extra mode when wc -1 dps -1 to show --
    // client has this extra mode when wc -1 dps -2 to show **
    // we need to catch this and adjust to 0
    int tmp_pl_dist_wc;
    int tmp_old_dist_wc;
    int tmp_pl_dist_dps;
    int tmp_old_dist_dps;
    if (old_dist_wc == -1 && (old_dist_dps == -1 || old_dist_dps == -2))
    {
        tmp_old_dist_wc = 0;
        tmp_old_dist_dps = 0;
    }
    else
    {
        tmp_old_dist_wc = old_dist_wc;
        tmp_old_dist_dps = old_dist_dps;
    }

    if (pl->dist_wc == -1 && (pl->dist_dps == -1 || pl->dist_dps == -2))
    {
        tmp_pl_dist_wc = 0;
        tmp_pl_dist_dps = 0;
    }
    else
    {
        tmp_pl_dist_wc = pl->dist_wc;
        tmp_pl_dist_dps = pl->dist_dps;
    }

    diff = tmp_pl_dist_wc - tmp_old_dist_wc;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dist_wc %+d)~";
        else
            format_str = "(dist_wc %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = tmp_pl_dist_dps - tmp_old_dist_dps;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dist_dps %+1.1f)~";
        else
            format_str = "(dist_dps %+1.1f)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    diff = pl->dist_action_time - old_dist_action_time;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dist_ws %+1.2f)~";
        else
            format_str = "(dist_ws %+1.2f)";

        val = sprintf(pos, format_str, 0.001f * diff);
        if (val > 0) pos += val;
    }

    // logic uses twisted colors, because negativ spell fumble is better
    diff = pl->spell_fumble - old_spell_fumble;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "(sf %+1.1f)";
        else
            format_str = "~(sf %+1.1f)~";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    diff = pl->speed_enc - old_speed_enc;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(speed %+1.1f%%)~";
        else
            format_str = "(speed %+1.1f%%)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Str - old.stats.Str;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(str %+d)~";
        else
            format_str = "(str %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Dex - old.stats.Dex;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(dex %+d)~";
        else
            format_str = "(dex %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Con - old.stats.Con;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(con %+d)~";
        else
            format_str = "(con %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Int - old.stats.Int;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(int %+d)~";
        else
            format_str = "(int %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Wis - old.stats.Wis;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(wis %+d)~";
        else
            format_str = "(wis %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Pow - old.stats.Pow;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(pow %+d)~";
        else
            format_str = "(pow %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.Cha - old.stats.Cha;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(cha %+d)~";
        else
            format_str = "(cha %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    // NOTE: Due to the stat_bonus multiplier (< 1.0f for stats 1-9),
    // small bonus changes on maxhp, maxsp, maxgrace from levelup/pois may not result in a visible change.

    diff = op->stats.maxhp - old.stats.maxhp;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(hp %+d)~";
        else
            format_str = "(hp %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.maxsp - old.stats.maxsp;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(mana %+d)~";
        else
            format_str = "(mana %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = op->stats.maxgrace - old.stats.maxgrace;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(grace %+d)~";
        else
            format_str = "(grace %+d)";

        val = sprintf(pos, format_str, diff);
        if (val > 0) pos += val;
    }

    diff = pl->gen_hp - old_gen_hp;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(reg hp %+1.1f)~";
        else
            format_str = "(reg _hp %+1.1f)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    diff = pl->gen_sp - old_gen_sp;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(gen_sp %+1.1f)~";
        else
            format_str = "(gen_sp %+1.1f)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    diff = pl->gen_grace - old_gen_grace;
    if (diff != 0)
    {
        if (diff > 0)
            format_str = "~(reg grace %+1.1f)~";
        else
            format_str = "(reg grace %+1.1f)";

        val = sprintf(pos, format_str, 0.1f * diff);
        if (val > 0) pos += val;
    }

    if (val > 0)
        ndi(NDI_UNIQUE | NDI_RED, 0, op, "%s", buf_out);

    *buf_out = '\0';
    pos = buf_out;
    val = 0;
    for (i = 0; i < NROFATTACKS; i++)
    {
        diff = op->attack[i] - old.attack[i];
        if (diff != 0)
        {
            if (diff > 0)
                format_str = "~(%s %+d%%)~";
            else
                format_str = "(%s %+d%%)";

            val = sprintf(pos, format_str, attack_name[i].name, diff);
            if (val > 0) pos += val;
        }
    }

    if (val > 0)
        ndi(NDI_UNIQUE | NDI_RED, 0, op, "|attack:| %s", buf_out);

    *buf_out = '\0';
    pos = buf_out;
    val = 0;
    for (i = 0; i < NROFATTACKS; i++)
    {

        diff = op->resist[i] - old.resist[i];
        if (diff != 0)
        {
            if (diff > 0)
                format_str = "~(%s %+d%%)~";
            else
                format_str = "(%s %+d%%)";

            val = sprintf(pos, format_str, attack_name[i].name, diff);
            if (val > 0) pos += val;
        }
    }

    // we could add here a val >=4096 check to catch a possible buffer overflow,
    // but the max possible situation with 32 resist changes should be under 4096
    if (val > 0)
        ndi(NDI_UNIQUE | NDI_RED, 0, op, "|resist:| %s", buf_out);

}

/* Adjust the monster's datas for level, map settings and game settings when put in play. */
#ifdef DEBUG_FIX_MONSTER
void fix_monster(object_t *op, char *debug_msg)
#else
void fix_monster(object_t *op)
#endif
{
    if (QUERY_FLAG(op, FLAG_NO_FIX_PLAYER))
    {
#ifdef DEBUG_FIX_MONSTER
        LOG(llevDebug, "FIX_MONSTER *SKIP*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        return;
    }
    if (op->type != MONSTER)
    {
#ifdef DEBUG_FIX_MONSTER
        LOG(llevDebug, "FIX_MONSTER *NO MONSTER*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        return;
    }
    if (op->head)
    {
#ifdef DEBUG_FIX_MONSTER
        LOG(llevDebug, "FIX_MONSTER *SKIP TAIL*(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif
        return;
    }
#ifdef DEBUG_FIX_MONSTER
    LOG(llevDebug, "FIX_MONSTER(%s [%x]): >> %s\n", STRING_OBJ_NAME(op), op->count, debug_msg);
#endif

    int wc_mali = 0, ac_mali = 0, snare_penalty = 0, slow_penalty = 0;
    object_t *base, *tmp, *next, *spawn_info = NULL, *bow = NULL, *arch_clone;

    base = insert_base_info_object(op); /* will insert or/and return base info */
    op->level = base->level;

    if (!QUERY_FLAG(&op->arch->clone, FLAG_BLIND))
        CLEAR_FLAG(op, FLAG_BLIND);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_SLOWED))
        CLEAR_FLAG(op, FLAG_SLOWED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_FEARED))
        CLEAR_FLAG(op, FLAG_FEARED);
    /* rooted is set when a snare effect has reached 100% */
    if (!QUERY_FLAG(&op->arch->clone, FLAG_ROOTED))
        CLEAR_FLAG(op, FLAG_ROOTED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_CONFUSED))
        CLEAR_FLAG(op, FLAG_CONFUSED);
    if (!QUERY_FLAG(&op->arch->clone, FLAG_PARALYZED))
        CLEAR_FLAG(op, FLAG_PARALYZED);

    CLEAR_FLAG(op, FLAG_READY_BOW);
    CLEAR_FLAG(op, FLAG_READY_SPELL);

    FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
    {
        // applied forces
        if (tmp->type == FORCE && QUERY_FLAG(tmp, FLAG_APPLIED))
        {
            if (tmp->subtype == SUBTYPE_FORCE_FEAR)
            {
                SET_FLAG(op, FLAG_FEARED);
            }
            else if (tmp->subtype == SUBTYPE_FORCE_SNARE)
            {
                snare_penalty += tmp->last_heal;

                if (snare_penalty >= 100)
                    SET_FLAG(op, FLAG_ROOTED);
            }
            else if (tmp->subtype == SUBTYPE_FORCE_SLOWED)
            {
                slow_penalty += tmp->last_heal;
                SET_FLAG(op, FLAG_SLOWED);
            }
            else if (tmp->subtype == SUBTYPE_FORCE_PARALYZE)
            {
                SET_FLAG(op, FLAG_PARALYZED);
            }
            else if (tmp->subtype == SUBTYPE_FORCE_DRAIN) /* level drain */
            {
                op->level -= tmp->level;
                if (op->level < 1)
                    op->level = 1;
            }
            else if (tmp->subtype == SUBTYPE_FORCE_DEPLETE) /* depletion */
            {
                // wc_mali = tmp->stats.Str + tmp->stats.Con + tmp->stats.Int;
                // ac_mali = tmp->stats.Dex + tmp->stats.Wis + tmp->stats.Pow;
                // dex should be the only stat influencing ac/wc
                wc_mali = tmp->stats.Dex;
                ac_mali = tmp->stats.Dex;
                // str should reduce damage, con should drop hp, where int/pow is for spells and wis/cha for prayers
                // but that don't work this clean, wis is used for agro and hear range and int buffs all spellcasters, also priests
                // most mobs have low dex and 0 str
            }
        }
        // grap the first bow and ready and apply it
        else if (tmp->type == BOW && !bow && tmp->subtype == 128) // <-- is this correct? also 128 is hardcoded here
        {
            bow = tmp;
            SET_FLAG(op, FLAG_READY_BOW);
            SET_FLAG(tmp, FLAG_APPLIED);
        }
        // find one ability will set FLAG_READY_SPELL
        // this limits monster activ use only one ability
        else if (tmp->type == ABILITY)
            SET_FLAG(op, FLAG_READY_SPELL);
        // grap the last SPAWN_POINT_INFO
        else if (tmp->type == SPAWN_POINT_INFO)
            spawn_info = tmp;
    }

    /* assign amun to our ability bow - and put them inside the inventory of it
     * one time a bit more work here but then fast access to amun for range firing mobs. */

    if (bow)
    {
        object_t *tmp2;
        for (tmp = op->inv; tmp; tmp = tmp2)
        {
            if (tmp->type == ARROW && tmp->race == bow->race)
            {
                // monsters insert their ammo directly in bow->inv

                // !!! to prevent endless looping !!!
                SET_FLAG(op, FLAG_NO_FIX_PLAYER);
                remove_ob(tmp);
                insert_ob_in_ob(tmp, bow);
                CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER);
            }
            tmp2 = tmp->below;
        }
    }

    // level 0 monster?
    // temporary logic to find out, whats going on here
    int level_we_want_calc_for;
    if (op->level < 1)
    {
        // I want see, if and how often this triggers
        LOG(llevInfo, "fix_monster(%s [%x]): >> level is %d\n", STRING_OBJ_NAME(op), op->count, op->level);
        level_we_want_calc_for = 1;
    }
    else
    {
        level_we_want_calc_for = op->level;
    }
    // better and easier would be
    // if (op->level < 1) op->level = 1;

    /* pre adjust */
    // op->stats.maxhp = (base->stats.maxhp * (op->level + 2) + (sint32)((float)(op->level) / 1.25f) * base->stats.maxhp) / 10 - 7;
    // devide with 1.25f is 80%, this could be done faster with multiplication 0.8f, also no need to manuelly typecast to float
    // op->stats.maxhp = (base->stats.maxhp * (op->level + 2) + (sint32)(0.8f * op->level) * base->stats.maxhp) / 10 - 7;
    // this is same as
    // op->stats.maxhp = (base->stats.maxhp * ( (op->level + 2) + (sint32)(0.8f * op->level) ) / 10 - 7;
    // now skip this unnessary math and try to rebalance it cleaner, also atm monsters have to less hp
    // a level 1 player starts around 20+ hp
    // early level 1 monsters have their base->stats.maxhp, so this is "normally" a good value for level 1 mobs
    // the adjustment -7 is mainly a balance for level 1 mobs. Higher mobs come in ranges where this -7 is more and more irrelevant
    // (lvl + 2 + 0.8f * lvl) is very close to 1.8f * lvl
    // so finally this formula is mainly a "better" base->stats.maxhp / 10 * lvl * 2
    // this is leading to less hp in endgame like the formulas for maxsp and maxgrace
    // so restart this with the maxsp and maxgrace formula
    // op->stats.maxhp = base->stats.maxhp * (op->level + 1);

    // now focus this + 1, this is a fast but unclean solution to save against level 0
    // I am not sure if we have level 0 monsters?
    // but simpler would be adjust level to 1 before the math
    // this is shifting down also early game, because lvl 1 get calced as lvl 1 and not as lvl 2

    // problem now are our arches, an ant scout is definied with 40 hp, 20 sp
    // level 1 player starting half this around 20+ hp
    // jumping to level 2, joining merc guild, fanrir ring make player very fast ant killers
    // but 40 hp when players hit around 3 damage is to much grind for newbies
    // we should rework the arches. level 1 ants with double hp than level 1 players?
    // but we can also add a global balance factor to scale this


    // it makes more sense atm to scale the base->stats.maxhp with 0.25f, means a lvl 1 start ant is around 10hp
    // remember early players starting with 20+ hp and more hp for mobs would only lead to early "boss" fighting lvl 1 ants
#define MONSTER_MAXHP_FAKTOR 0.25
    // op->stats.maxhp = MONSTER_MAXHP_FAKTOR * base->stats.maxhp * level_we_want_calc_for;
    // for lvl 127 with 40 hp base this would be 5080 or 3810 with the 0.75 factor or 2540 with 0.5 factor or 1270 with 0.25
    // original formula would be around 915,4 hp for lvl 127 with 40 hp base
    op->stats.maxhp = (sint32)(MONSTER_MAXHP_FAKTOR * base->stats.maxhp * level_we_want_calc_for);

    // we catch possible base->stats.maxsp < 1 definition with this min cap
    if (op->stats.maxhp < 1)
        op->stats.maxhp = 1;

    // do same logic now for maxsp and maxgrace, could be also adjusted more by monster stats
    // but atm we use monsterstats more wild, like wisdom value is agro range and hear/see range
    // int is now spelldamage for mages AND priests
    op->stats.maxsp = base->stats.maxsp * level_we_want_calc_for;
    if (op->stats.maxsp < 1)
        op->stats.maxsp = 1;

    op->stats.maxgrace = base->stats.maxgrace * level_we_want_calc_for;
    if (op->stats.maxgrace < 1)
        op->stats.maxgrace = 1;

    /* remember: -1 is a place holder - if == -1, we fill in max value.
     * if the value is != -1, object has explicit set to a different value
     * (for example to simulate on a map a injured target) or its previous
     * damaged and saved */

    if (op->stats.hp == -1)
        op->stats.hp = op->stats.maxhp;
    if (op->stats.sp == -1)
        op->stats.sp = op->stats.maxsp;
    if (op->stats.grace == -1)
        op->stats.grace = op->stats.maxgrace;

    /* cap the pools to <= max */
    if (op->stats.hp > op->stats.maxhp)
        op->stats.hp = op->stats.maxhp;
    if (op->stats.sp > op->stats.maxsp)
        op->stats.sp = op->stats.maxsp;
    if (op->stats.grace > op->stats.maxgrace)
        op->stats.grace = op->stats.maxgrace;

    arch_clone = &op->arch->clone;

    // can be used to find maps with unique mapmaker setting for ac, wc, dam
    /*if (base->stats.ac != arch_clone->stats.ac)
        printf("ac : %s base %d clone %d\n", op->name, base->stats.ac, arch_clone->stats.ac);
    if (base->stats.wc != arch_clone->stats.wc)
        printf("wc : %s base %d clone %d\n", op->name, base->stats.wc, arch_clone->stats.wc);
    if (base->stats.dam != arch_clone->stats.dam)
        printf("dmg : %s base %d clone %d\n", op->name, base->stats.dam, arch_clone->stats.dam);*/

    // if mapmaker made changes compared to the arch definitions use this
    // if not use the arches and scale it by the mob level
    // I removed the +26 ac/wc coming from the arches
    // and use a 0.75f for level scaling

    // we need also to watch our balance here, to be in range of current direct map maker settings.
    // for example mv ghastly soldiers around lvl 110 have 70+ ac/wc

    // players don't like to miss, so keep monster ac low
    // but monsters missing again and again in late game is also boring
    // so keep monster wc higher?
    // sadly we have to much direct map maker ac/wc adjustment
    // for example a ghostly warrior in mv has 70+ ac/wc and that should be somehow good
    // so I keep the scaling here with 0.75f if mobs have no mapmaker settings
    // attack_ob in attack.c tries a new weakening factor, to make mobs hitting a little better also if they have 75 wc against players 200 ac builds
    if (base->stats.ac == arch_clone->stats.ac)
        op->stats.ac = (sint16)(0.75f * op->level - ac_mali); // +arch_clone->stats.ac
    else
        op->stats.ac = base->stats.ac - ac_mali;

    if (base->stats.wc == arch_clone->stats.wc)
        op->stats.wc = (sint16)(0.75f * op->level - wc_mali); // +arch_clone->stats.wc
    else
        op->stats.wc = base->stats.wc - wc_mali;

    /* adjust swing speed and move speed by slow penalty */
    if (QUERY_FLAG(op, FLAG_FEARED))
    {
        int malus;

        malus = op->stats.wc / 8; /* 15% mali wc */
        if (!malus)
            malus = 1;
        op->stats.wc -= malus;

        malus = op->stats.ac / 8; /* 15% mali ac */
        if (!malus)
            malus = 1;
        op->stats.ac -= malus;

        slow_penalty += 15; /* add a 15% slowness factor to swing & movement */
    }

    set_mobile_speed(op, 0);

    /* first, we cap slow effects to 80% */
    if (slow_penalty > 80)
        slow_penalty = 80;

    if (slow_penalty)
    {
        snare_penalty += slow_penalty;
        op->weapon_speed *= 0.01f * (100 + slow_penalty);
    }

    /* we don't cap snare effects - if >= 100% we set root flag */
    if (snare_penalty)
    {
        if (snare_penalty >= 100)
        {
            SET_FLAG(op, FLAG_ROOTED);
            op->speed = 0.0075f;
        }
        else
        {
            op->speed *= 0.01f * (100 - snare_penalty);
        }
    }

    /* post adjust */

    // monsters base damage is the raw damage, the real damage needs always a shift to 1 point behind commata
    // means a raw damage 10 is a real 1.0 damage

    // looks like we need to do the same rule breaking on stats.dam like in fix_player
    // we are coming from arches and mapdefinitions means stats.dam is raw value and here we shift / 10 to real value
    // so the living monster has now the real damage in op->stats.dam, where spawn mobs have it in raw

    // ! values coming from mapmaker needs also the scaling
    // so dam coming from mapmaker need to be handled in relation to level 1, where ac/wc for example is absolut
    float raw_base_dam = (float)base->stats.dam;

    // add the linear level based damage (early game, mid game)
    float linear_damage = raw_base_dam * DAMAGE_NORMALIZATION_FACTOR * DAMAGE_LEVEL_LINEAR_FACTOR * op->level;

    // add the square level based damage bonus (late game, scales also by mob typ)
    // scales also by base damage, 50 is factor 1.0f
    float base_multiplier = raw_base_dam / BASE_DMG_NORMALIZER;
    float square_damage = base_multiplier * DAMAGE_LEVEL_SQUARE_FACTOR * op->level * op->level;

    float final_damage = linear_damage + square_damage;

    op->stats.dam = (sint32)final_damage;

    /* Set up AI in op->custom_attrset */
    if (!MOB_DATA(op))
    {
        SETUP_MOB_DATA(op);
    }

    /* insert a quick jump in the MOB_DATA(() to its spawn info
     * Wonderful, i can skip the spawn point info loop now.
     * Thats a nice speed increase! MT */
    MOB_DATA(op)->spawn_info = spawn_info;
}

/* insert and initialize base info object in object op
 * Return: ptr to inserted base_info */
object_t * insert_base_info_object(object_t *op)
{
    object_t     *tmp, *head;
    objectlink_t *ol;
    object_t     *env;

    if (op->type == PLAYER)
    {
        LOG(llevBug, "insert_base_info_object() Try to inserting base_info in player %s!\n", STRING_OBJ_NAME(op));
        return NULL;
    }

    // op->head != NULL ? (head = op->head) : (head = op);
    if (op->head)
        head = op->head;
    else
        head = op;

    if ((tmp = find_base_info_object(head)))
        return tmp;

    tmp = get_object();
    tmp->arch = head->arch;
    /* we don't need to trigger the
     * treasurelist link/unlink stuff here.
     * IF we ever need the original treasurelist
     * in the baseinfo, just removes this lines,
     * it will do no harm and copy_object will link it in. */
    ol = head->randomitems;
    head->randomitems = NULL;
    copy_object_data(head, tmp); /* copy without put on active list */
    head->randomitems = ol;
    ol = head->abilities;
    head->abilities = NULL;
    copy_object_data(head, tmp);
    head->abilities = ol;
    tmp->type = TYPE_BASE_INFO;
    tmp->speed_left = tmp->speed;
    tmp->speed = 0.0f; /* ensure this object will not be active in any way */
    tmp->face = archetype_global._base_info->clone.face;
    SET_FLAG(tmp, FLAG_NO_DROP);
    CLEAR_FLAG(tmp, FLAG_ANIMATE);
    CLEAR_FLAG(tmp, FLAG_FRIENDLY);
    CLEAR_FLAG(tmp, FLAG_IN_ACTIVELIST);
    insert_ob_in_ob(tmp, head); /* and put it in the mob */

    /* Store position (for returning home after aggro is lost...) */
    /* Has to be done after insert_ob_in_ob() */
    env = head;
    while (env != NULL)
    {
        if (env->map)
        {
            tmp->x = env->x;
            tmp->y = env->y;
            SHSTR_FREE_AND_ADD_REF(tmp->slaying, env->map->path);
            break;
        }
        env = env->env;
    }
    if (env == NULL)
    {
        SHSTR_FREE(tmp->slaying);
        LOG(llevDebug, "insert_base_info_object(): Can't set up home location for '%s' - not even close to a map.\n", STRING_OBJ_NAME(head));
    }

    return tmp;
}

/* find base_info in *op
 * Return: ptr to inserted base_info
 */
object_t * find_base_info_object(object_t *op)
{
    object_t *tmp,
           *next;

    FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
    {
        if (tmp->type == TYPE_BASE_INFO)
            return tmp;
    }

    return NULL; /* no base_info in this object found */
}

/** Set set the movement speed of a mobile.
 *
 * The base speed of a mob is stored in base->speed_left.
 * The actual speed is stored in op->speed as base->speed_left * factor.
 *
 * Possible factors:
 * 1 = mob is slowed (by magic) (minimum factor)
 * 2 = normal mob speed - moving normal
 * 3 = mob is moving fast
 * 4 = mob is running/attack speed
 * 5 = mob is hasted and moving full speed (maximum factor)
 *
 * @input op mob object to set speed for
 * @input factor a speed factor for forcing a speed, or 0 to automatically
 * compute a factor based on the AI state, spells etc.
 */
void set_mobile_speed(object_t *op, int factor)
{
    object_t *base;
    float   old_speed;
    int actual_factor;

    base = insert_base_info_object(op); /* will insert or/and return base info */

    old_speed = op->speed;

    if (factor) /* if factor != 0, we force a setting of this speed */
        actual_factor = factor;
    else /* we will generate the speed by setting of the mobile */
    {
        /* TODO: more logic when we add haste/slow spells */

        if(op->type == MONSTER && MOB_DATA(op))
            actual_factor = MOB_DATA(op)->move_speed_factor; /* AI-selected speed */
        else if (OBJECT_VALID(op->enemy, op->enemy_count))
            actual_factor = 4; /* Attack speed */
        else
            actual_factor = 2; /* Backup */
    }

    op->speed = base->speed_left * CLAMP(actual_factor, 1, 5);

     //LOG(llevNoLog,"SET SPEED: %s ->%f (=%d*%f) o:%f\n", STRING_OBJ_NAME(op), op->speed, actual_factor, base->speed_left, old_speed);
    /* update speed if needed */
    if ((old_speed && !op->speed) || (!old_speed && op->speed))
        update_ob_speed(op);
}

/* Leeches a health indicator (that is takes some off leechee and gives a
 * proportion to leecher). */
void leech_hind(object_t *leecher, object_t *leechee, uint8 attack, sint16 plose,
                sint16 pmod, uint8 chance)
{
    sint16 pgain = 0;
    char   buf[TINY_BUF];

    /* Sanity -- no damage, nothing to do. */
    if (plose <= 0)
    {
        return;
    }

    /* First do the damage/leech. */
    if (attack == ATNR_CORRUPTION && // Corruption on player
        leechee->type == PLAYER)
    {
        /* Sanity -- no hind to leech, nothing to do. */
        if (leechee->stats.grace <= 0)
        {
            return;
        }

        if ((leechee->stats.grace -= plose) < 0)
        {
            leechee->stats.grace = 0;
        }

        pgain = RANDOM_ROLL(1, (int)(plose / 100.0f * chance));

        if (leecher->type == PLAYER)
        {
            if ((leecher->stats.grace += pgain) > leecher->stats.maxgrace)
            {
                leecher->stats.grace = leecher->stats.maxgrace;
            }
        }
        /* mobs only have sp ATM */
        else
        {
            if ((leecher->stats.sp += pgain) > leecher->stats.maxsp)
            {
                leecher->stats.sp = leecher->stats.maxsp;
            }
        }
    }
    else if (attack != ATNR_LIFESTEAL) // Psionic or corruption on mob
    {
        /* Sanity -- no hind to leech, nothing to do. */
        if (leechee->stats.sp <= 0)
        {
            return;
        }

        if ((leechee->stats.sp -= plose) < 0)
        {
            leechee->stats.sp = 0;
        }

        pgain = RANDOM_ROLL(1, (int)(plose / 100.0f * chance));

        if ((leecher->stats.sp += pgain) > leecher->stats.maxsp)
        {
            leecher->stats.sp = leecher->stats.maxsp;
        }
    }
    else // Lifesteal
    {
        /* Sanity -- no hind to leech, nothing to do. */
        if (leechee->stats.hp <= 0)
        {
            return;
        }

        /* FIXME: not 100% sure it is wise to directly lower hp like this
         * rather than calling damage_ob(). */
        if ((leechee->stats.hp -= plose) < 0)
        {
            leechee->stats.hp = 0;
        }

        pgain = RANDOM_ROLL(1, (int)(plose / 100.0f * chance));

        if ((leecher->stats.hp += pgain) > leecher->stats.maxhp)
        {
            leecher->stats.hp = leecher->stats.maxhp;
        }
    }

    /* Then say what has happened. */
    sprintf(buf, "%s",
            (attack == ATNR_PSIONIC) ? "mana" :
            ((attack == ATNR_CORRUPTION) ? "grace" : "damage"));

    if (leechee->type == PLAYER)
    {
        ndi(NDI_PURPLE, 0, leechee, "%s hits you for %d (%d) %s. It is a leech attack!",
                      leecher->name, (int)plose, ((int)plose) - pmod, buf);
    }

    /* i love C... ;) */
    if ((leecher->type == PLAYER ||
         ((leecher = get_owner(leecher)) &&
         leecher->type == PLAYER)))
    {
        ndi(NDI_ORANGE, 0, leecher, "You hit %s for %d (%d) %s with %s. It is a leech attack!",
                      leechee->name, (int)plose, ((int)plose) - pmod, buf,
                      attack_name[attack].name);
    }
}
