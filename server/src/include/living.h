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

#ifndef __LIVING_H
#define __LIVING_H

/* defines the stat range for strength and such for PLAYERS
 * to avoid the signed 8 bit border, we should assume to
 * mirror the with fix_player() altered stats to player struct */
/* TODO: The plan is to make MAX_STAT 200 or 250 (because a larger potential
 * range is good, and doubling the max allows plenty of progression in play
 * without makine current item+s, creation values, etc meaningless). This
 * will need stat_t increased from sint8 to sint16 which requires much more
 * testing then I am prepared to invest ATM.
 *
 * -- Smacky 20150714 */
#define MIN_STAT        1   /* The minimum legal value of any stat */
#define MAX_STAT        125  /* The maximum legal value of any stat */

enum stat_nr_t
{
    STAT_STR,
    STAT_DEX,
    STAT_CON,
    STAT_INT,
    STAT_WIS,
    STAT_POW,
    STAT_CHA,

    STAT_NROF,

    STAT_NONE = 99
};

extern const char  *attacks[NROFATTACKS];
extern const char  *spellpathnames[NRSPELLPATHS];
extern const float  stat_bonus[MAX_STAT + 1];
extern const char  *lose_msg[STAT_NROF];
extern const char  *restore_msg[STAT_NROF];
extern const char  *stat_name[STAT_NROF];
extern const char  *short_stat_name[STAT_NROF];

/* Unaligned: 37/37
 * Internal padding: 0/0
 * Trailing padding: 3/3
 * A proposal below was to save 2 bytes by changing ac and wc from sint16 to
 * uint8 which would decrease the footprint to 35 unaligned + 1 trailing = 36
 * aligned.
 *
 * -- Smacky 20140822 */
// we have light sabre and priest killrin gear, its easy to jump in negative range and easy to reach >255
// so better keep ac/wc as sint16

// Unaligned: 35
// Internal padding: 0
// Trailing padding: 1

// Str - Pow 7x stat_t (7 Bytes) is creating one trailing padding

// there is a lot of double usage here. descriptions down is only a small part of how these stats are used

struct living_t
{
    sint32 exp;      // experience
    // exp on items is used for speed

    sint32 hp;       // current hit points
    sint32 maxhp;    // max hit points
    sint16 sp;       // current mana
    sint16 maxsp;    // max mana
    sint16 grace;    // current grace
    sint16 maxgrace; // max grace
    sint16 food;     // used as fuel for example on torches
    sint32 dam;      // we overflow here. this value must also include one decimal place behind comma, MAX is 3276.7 atm
    // I changed dam to sint32, we are overflowing to hard now with sint16
    // this value must also hold the raw damage value, where we have a /10 shift to get one decimal place behind comma
    // so sint16 overflows on 32767 raw and 3276.7 real
    // 3k+ real damage is in range of players
    // some traps out of control triggered also 30k+ real damage
    // eleminating this raw/real double interpreting would be one way, but atm its to deep integrated everywhere
    // so "easiest" way is to change dam from sint16 to sint32

    sint16 wc;
    sint16 ac;

    // atm capped to min 1, max 125
    // but items/effects can also define negative changes
    // so interpret hybrid uint8/sint8 would save 1 byte each stat, but would make the code more spaghetti
    // cleaner would be to go to sint16
    stat_t Str;
    stat_t Dex;
    stat_t Con;
    stat_t Wis;
    // used for monster agro range and listen range
    stat_t Cha;
    stat_t Int;
    // used as buff stats for monster spells and prayers
    stat_t Pow;
};

extern void         set_stat_value(living_t *stats, stat_nr_t stat, sint16 value);
extern stat_t       get_stat_value(const living_t *const stats, const stat_nr_t stat);
extern void         check_stat_bounds(living_t *stats);
extern object_t    *check_obj_stat_buffs(object_t *ob, object_t *pl);
extern void         drain_stat(object_t *op);
extern void         drain_specific_stat(object_t *op, int deplete_stats);
extern void         drain_level(object_t *op, int level, int mode, int ticks);
extern int          find_equipment_pointer_number_by_type(object_t *ob);
extern int          find_equipment_pointer_number_by_object(player_t *pl, object_t *ob);
extern void         fix_player_equipment_pointers(player_t *pl);
extern void         fix_player_weight(object_t *op);
extern void         fix_player_light(player_t *pl);
#ifdef DEBUG_FIX_OBJECT
extern void         fix_object(object_t *what, object_t *where, char *msg);
#else
extern void         fix_object(object_t *what, object_t *where);
#endif
#ifdef DEBUG_FIX_PLAYER
extern void         fix_player(object_t *op, char *msg);
#else
extern void         fix_player(object_t *op);
#endif
#ifdef DEBUG_FIX_MONSTER
extern void         fix_monster(object_t *op, char *msg);
#else
extern void         fix_monster(object_t *op);
#endif
extern object_t    *insert_base_info_object(object_t *op);
extern object_t    *find_base_info_object(object_t *op);
extern void         set_mobile_speed(object_t *op, int factor);
extern void         leech_hind(object_t *leecher, object_t *leechee, uint8 attack, sint16 plose, sint16 pmod, uint8 chance);

#endif /* ifndef __LIVING_H */
