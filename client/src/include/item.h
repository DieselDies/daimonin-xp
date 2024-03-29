/*
    Daimonin SDL client, a client program for the Daimonin MMORPG.


  Copyright (C) 2003 Michael Toennies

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

#ifndef __ITEM_H
#define __ITEM_H

/*
 *  These should probably be in a separate file
 */

/*
 *  Use static buffer for object names. Item names are changing so
 *  often that mallocing them it just a waste of time. Also there is
 *  probably some upper limits for names that client can show, Note
 *  that total number of items is small (<100) so this don't even
 *  waste too much memory
 */
#define NAME_LEN    128
#define copy_name(t,f) do { strncpy((t), (f), NAME_LEN-1); (t)[NAME_LEN-1] = '\0'; } while(0)

/*
 *  item structure keeps all information what player
 *  (= client) knows about items in its inventory
 */
typedef struct item_struct
{
    struct item_struct *next;             /* next item in inventory */
    struct item_struct *prev;             /* previous item in inventory */
    struct item_struct *env;              /* which items inventory is this item */
    struct item_struct *inv;              /* items inventory */
    char                d_name[NAME_LEN]; /* item's full name w/o status information */
    char                s_name[NAME_LEN]; /* item's singular name as sent to us */
    char                p_name[NAME_LEN]; /* item's plural name as sent to us */
    char                flags[NAME_LEN];  /* item's status information */
    uint32_t              tag;              /* item identifier (0 = free) */
    int32_t              nrof;             /* number of items */
    int32_t              weight;           /* how much item weights */
    int16_t              face;             /* index for face array */
    struct anim_list    *anim;

    unsigned int        applied      : 1; /* item is applied */
    unsigned int        unidentified : 1; /* item is unidentified */
    unsigned int        unpaid       : 1; /* item is unpaid */
    unsigned int        magical      : 1; /* item is magical */
    unsigned int        cursed       : 1; /* item is cursed */
    unsigned int        damned       : 1; /* item is damned */
    unsigned int        open         : 1; /* container is open */
    unsigned int        locked       : 1; /* item is locked */
    unsigned int        traped       : 1; /* item is traped */
    unsigned int        inv_updated  : 1; /* item's inventory is updated, this is set
                                             when item's inventory is modified, draw
                                             routines can use this to redraw things */
    uint8_t               apply_type;       /* how item is applied (worn/wield/etc) */
    uint32_t              flagsval;         /* unmodified flags value as sent from the server*/
    uint8_t               type;             /* Item type for ordering */
    uint8_t               itype;
    uint8_t               stype;
    uint8_t               item_qua;
    uint8_t               item_con;
    uint8_t               item_skill;
    uint8_t               item_level;
    uint8_t               direction;
}
item;

// synchronized 02.10.23 see server define.h
#define TYPE_PLAYER                 1
#define TYPE_BULLET                 2
#define TYPE_ROD                    3
#define TYPE_TREASURE               4
#define TYPE_POTION                 5
#define TYPE_FOOD                   6
#define TYPE_POISON                 7
#define TYPE_BOOK                   8
/* 9 is free. */
#define TYPE_FBULLET                10  // R
#define TYPE_FBALL                  11  // R
#define TYPE_LIGHTNING              12
#define TYPE_ARROW                  13
#define TYPE_BOW                    14
#define TYPE_WEAPON                 15
#define TYPE_ARMOUR                 16
#define TYPE_PEDESTAL               17
#define TYPE_ALTAR                  18
#define TYPE_BUFF_FORCE             19
#define TYPE_DOOR                   20
#define TYPE_KEY                    21
#define TYPE_MAP                    22  // R
/* 23 is free. */
#define TYPE_SPARKLY                24
#define TYPE_MMISSILE               25  // R
#define TYPE_TIMED_GATE             26
#define TYPE_TRIGGER                27  /* triggered when applied, resets after interval */
#define TYPE_FLOORMASK              28
#define TYPE_MAGIC_EAR              29
#define TYPE_TRIGGER_BUTTON         30
#define TYPE_TRIGGER_ALTAR          31
#define TYPE_TRIGGER_PEDESTAL       32
#define TYPE_SHIELD                 33
#define TYPE_HELMET                 34
#define TYPE_HORN                   35
#define TYPE_MONEY                  36
#define TYPE_LOOT                   37
/* 38 is free. */
#define TYPE_AMULET                 39
#define TYPE_PLAYERMOVER            40
#define TYPE_TELEPORTER             41
#define TYPE_CREATOR                42
#define TYPE_SKILL                  43
#define TYPE_SKILLGROUP             44
#define TYPE_EARTHWALL              45  // R
#define TYPE_ROYAL_EXPERIENCE       46
#define TYPE_BOMB                   47
#define TYPE_THROWN_OBJ             48
#define TYPE_BLINDNESS              49  // R
#define TYPE_GOD                    50
/*  peterm:  detector is an object which notices the presense of
     another object and is triggered like buttons.  */
#define TYPE_DETECTOR               51
#define TYPE_SPEEDBALL              52  // R
#define TYPE_DEAD_OBJECT            53
#define TYPE_DRINK                  54
#define TYPE_MARKER                 55  /* inserts an invisible, weightless force into a player with a specified string. */
#define TYPE_HOLY_ALTAR             56
#define TYPE_PLAYER_CHANGER         57
/* 58 is free */
#define TYPE_PEACEMAKER             59  // R
#define TYPE_GEM                    60  // R
#define TYPE_FIRECHEST              61
#define TYPE_FIREWALL               62
#define TYPE_ANVIL                  63
#define TYPE_CHECK_INV              64  /* by b.t. thomas@nomad.astro.psu.edu */
/* 65 is free. */
#define TYPE_EXIT                   66
#define TYPE_AGE_FORCE              67  /* this object is a age force */
#define TYPE_SHOP_FLOOR             68
#define TYPE_SHOP_MAT               69
#define TYPE_RING                   70
#define TYPE_FLOOR                  71  /* this is a floor tile -> native layer 0 */
/* 72 is free. */
#define TYPE_INORGANIC              73  /* metals and minerals */
#define TYPE_LIGHT_APPLY            74  /* new apply item: light source for players */
#define TYPE_ITEM                   75  /* special items, handled same slot than light items */
#define TYPE_TRAP_PART              76  // R
#define TYPE_WALL                   77  /* this is a wall. put it always in layer 1 if not set is_floor */
#define TYPE_LIGHT_SOURCE           78  /* torches, lamps, etc. *outdated* */
#define TYPE_MISC_OBJECT            79  /* misc. objects are for objects without a function
                                           in the engine. Like statues, clocks, chairs,...
                                           If perhaps we create a function where we can sit
                                           on chairs, we create a new type and remove all
                                           chairs from here. */
#define TYPE_MONSTER                80  /* yes, thats a real, living creature */
#define TYPE_SPAWN_POINT            81  /* a spawn point or monster generator object */
#define TYPE_LIGHT_REFILL           82  /* refilling item for TYPE_LIGHT_APPLY */
#define TYPE_SPAWN_POINT_MOB        83  /* inactive default mob inside spawn point inv.
                                         * This object is somewhat special because its generated
                                         * ITS IS ONLY A COPY AND NOT A REAL MONSTER NOR A ACTIVE OBJECT.
                                         */
#define TYPE_SPAWN_POINT_INFO       84  /* this is put inside a mob, created from a spawn point.
                                         * It is used to track back the mob to the spawn point.
                                         */
#define TYPE_SPELLBOOK              85
#define TYPE_ORGANIC                86  /* body parts which can't be eaten - dragon scales for example */
#define TYPE_CLOAK                  87
#define TYPE_CONE                   88
#define TYPE_AURA                   89  // R
#define TYPE_SPINNER                90
#define TYPE_GATE                   91
#define TYPE_BUTTON                 92
#define TYPE_CF_HANDLE              93  /* Only triggered when applied */
#define TYPE_PIT                    94  /* PIT are called HOLE in crossfire) - normal hole is type EXIT */
#define TYPE_TRAPDOOR               95
#define TYPE_WORD_OF_RECALL         96  // R
#define TYPE_PARAIMAGE              97  // R
#define TYPE_SIGN                   98
#define TYPE_BOOTS                  99
#define TYPE_GLOVES                 100
#define TYPE_BASE_INFO              101 /* This object holds the real base stats of mobs or other active objects */
#define TYPE_RANDOM_DROP            102 /* only true for spawn points atm: if found, there is a random check against
                                         * carrying. If greater as carrying - all ->inv is droped.
                                         */
/* 103 is free. */
#define TYPE_BRACERS                104
#define TYPE_HOMESTONE              105
#define TYPE_SAVEBED                106
#define TYPE_POISONCLOUD            107
#define TYPE_FIREHOLES              108 // R
#define TYPE_WAND                   109
#define TYPE_ABILITY                110
#define TYPE_SCROLL                 111
#define TYPE_DIRECTOR               112
#define TYPE_GIRDLE                 113
#define TYPE_FORCE                  114
/* 115 is free (POTION_EFFECT in 0.10.6). */
#define TYPE_JEWEL                  116 /* to make it different from GEM - thats needed to have a better */
#define TYPE_NUGGET                 117 /* use from the artifacts file */
#define TYPE_EVENT_OBJECT           118 /* event/script object_t */
#define TYPE_WAYPOINT_OBJECT        119 /* waypoint object_t */
#define TYPE_QUEST_CONTAINER        120 /* used to store quest infos in players */
/* 121 is free. */
#define TYPE_CONTAINER              122
/* 123 is free. */
/* 124 is free. */
#define TYPE_WEALTH                 125 /* this is a "raw" (abstract) wealth object. When generated
                                         * its tranformed in real money depending on the enviroment
                                         * where its generated. (most times by treasure list and
                                         * tranformed to money by using level of mob or map to generating
                                         * a fitting amount of money basing on the base setting).
                                         */
#define TYPE_AI                     126 /* MOB AI definition object_t */
#define TYPE_AGGRO_HISTORY          127 /* aggro history - core base object for aggro handling. */
#define TYPE_DAMAGE_INFO            128 /* info object for aggro, group damage, exp sharing and DOT handling */
#define TYPE_QUEST_TRIGGER          129 /* a quest trigger describes & interact with quests & other quest things */
/* 130 is free. */
#define TYPE_QUEST_OBJECT           131 /* a quest object - it will be set to what we need. Its better & cleaner to
                                         * use a own type for it instead of marking "real" object with fancy flags
                                         */
#define TYPE_TIMER                  132 /* Trigger a connection after a time period */
#define TYPE_ENV_SENSOR             133 /* Triggers depending on environment (TOD, brightness etc) */
#define TYPE_CONN_SENSOR            134 /* Triggers on other connections */
#define TYPE_PEARL                  135 /* gem/jewel type pearl */
#define TYPE_QUEST_INFO             136
#define TYPE_BEACON                 137 /* Beacons are used mostly to locate objects by scripts */
#define TYPE_DEEP_SWAMP             138 // R
/* 139 is free. */
#define TYPE_GUILD_FORCE            140
#define TYPE_CANCELLATION           141 // R
#define TYPE_SHOULDER               142
#define TYPE_LEGS                   143
#define TYPE_FOOD_FORCE             144
#define TYPE_FOOD_BUFF_FORCE        145
#define TYPE_QUEST_UPDATE           146
#define TYPE_SHOP_CONTAINER         147
/* 148 is free. */
/* 149 is free. */
/* 150 is free. */
#define TYPE_BALL_LIGHTNING         151 // R
/* 152 is free. */
#define TYPE_SWARM_SPELL            153 // R
#define TYPE_RUNE                   154
/* 155 is free. */
#define TYPE_POWER_CRYSTAL          156
#define TYPE_CORPSE                 157
#define TYPE_DISEASE                158
#define TYPE_SYMPTOM                159
                                      /* END TYPE DEFINE */

                                      /*
                                       *  A few macros to make clear interface
                                       *  These will change (especially update_item and add_new_item)
                                       */
#define delete_item(tag) remove_item(locate_item(tag))
#define delete_item_inventory(tag) remove_item_inventory(locate_item(tag))

extern void         init_item_types(void);
extern int          locate_item_nr_from_tag(item *op, int tag);
extern int          locate_item_tag_from_nr(item *op, int nr);
extern item        *locate_item_from_nr(item *op, int nr);
extern int          locate_item_tag_from_name (char *name);
extern item        *locate_item_from_inv(item *op, int32_t tag);
extern item        *locate_item_from_item(item *op, int32_t tag);
extern item        *locate_item_from_item_name (item *op, char *name);
extern uint8_t        get_type_from_name(const char *name);
extern void         update_item_sort(item *it);
extern char        *get_number(int i);
extern void         free_all_items(item *op);
extern item        *locate_item(int32_t tag);
extern void         remove_item(item *op);
extern void         remove_item_inventory(item *op);
extern item        *create_new_item(item *env, int32_t tag, int bflag);

extern void         set_item_values(item *op, char *name, int32_t weight, uint16_t face, int flags, uint16_t anim, uint16_t animspeed,
                                        int32_t nrof, uint8_t itype, uint8_t stype, uint8_t qual, uint8_t cond, uint8_t skill,
                                        uint8_t level, uint8_t direction);
extern void         toggle_locked(item *op);
extern void         send_mark_obj(item *op);
extern item        *player_item(void);
extern item        *map_item(void);
extern void         update_item(int tag, int loc, char *name, int32_t weight, uint16_t face, int flags, uint16_t anim, uint16_t animspeed,
                                    int32_t nrof, uint8_t itype, uint8_t stype, uint8_t qual, uint8_t cond, uint8_t skill,
                                    uint8_t level, uint8_t direction, int bflag);
extern void         print_inventory(item *op);

extern void         dump_inv(item *);

#endif /* ifndef __ITEM_H */
