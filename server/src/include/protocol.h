/*
    Daimonin, the Massive Multiuser Online Role Playing Game
    Server Applicatiom

    Copyright (C) 2008 Michael Toennies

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

#ifndef __PROTOCOL_H
#define __PROTOCOL_H

#define DAI_VERSION_RELEASE 0
#define DAI_VERSION_MAJOR 12
#define DAI_VERSION_MINOR 0

/* min & max length of player & account names & password
* important - for a login server this must snyced up with it too
*/
#define MIN_PLAYER_NAME        3
#define MAX_PLAYER_NAME        16

#define MIN_ACCOUNT_NAME        3
#define MAX_ACCOUNT_NAME        24
#define MIN_ACCOUNT_PASSWORD    6
#define MAX_ACCOUNT_PASSWORD    16

// 32 is the size of the output of our SHA256 implementation, plus add a null
#define SALT_LEN                32 + 1

/* When reclaiming a pre-account (=B4) player, the user must enter the correct
 * password. This is a default that will be used the first time (when the
 * sever is just checking to see if the player exists to be reclaimed at all).
 *
 * By sending this dummy password we avoid inidicating password guessing.
 *
 * If a client does not send exactly this string, password guessing will be
 * indicated, although (ATM) this has no effect other than a false positive in
 * the server logs. */
#define RECLAIM_NOPASS "NOPASS" // must be >= 6 characters

/* The embedded character codes are used to markup text, mainly in the textwindows
 * and GUIs. */
/* 0x00-0x1f are internal. Some are genuine remaps, some are simply meaningful
 * names for a number, and some are both. */
#define ECC_CHAROFFSET    0x00
#define ECC_LINEHEIGHT    0x01
#define ECC_NEWCOLR       0x02
#define ECC_DEFCOLR       0x03
#define ECC_TAB           0x09
#define ECC_NEWLINE       0x0a
#define ECC_ARROWUP       0x1c
#define ECC_ARROWDOWN     0x1d
#define ECC_ARROWLEFT     0x1e
#define ECC_ARROWRIGHT    0x1f
/* 0x80-0x95 are smileys. */
#define ECC_SMILE         0x80
#define ECC_FROWN         0x81
#define ECC_GRIN          0x82
#define ECC_POKERFACE     0x83
#define ECC_OOH           0x84
#define ECC_RASPBERRY     0x85
#define ECC_WINK          0x86
#define ECC_COOL          0x87
/* No idea what 0x88 is meant to be and it's unused anyway. */
#define ECC_WINKRASPBERRY 0x89
#define ECC_CRY           0x8a
#define ECC_PERPLEXITY    0x8b
#define ECC_SUCKALEMON    0x8c
#define ECC_NAUGHTY       0x8d
#define ECC_WICKED        0x8e
/* The rest are 'normal'. These are easily typeable, but seldom used,
 * characters so players/scripters can use them.
 *
 * Underline has extra meaning in the NPC GUI (and eventually also the book
 * GUI). Here it will render a so-called intertitle, basically a sub-title.
 *
 * Hypertext is only available in the NPC GUI (and eventually probably the book
 * GUI too). Otherwise it will just print the character.
 *
 * Emphasis, strong, and underline can be combined to apply any combination of
 * two or three markups to the text. Hypertext negates any existing strong,
 * emphasis, or underline. */
#define ECC_STRONG              '|'
#define ECC_EMPHASIS            '~'
#define ECC_UNDERLINE           '`'
#define ECC_HYPERTEXT           '^'

/* List of client to server (cs) binary command tags */
typedef enum client_cmd {
    /* start of pre-processed cmds */
    CLIENT_CMD_PING,
    /* Ns_Login mode only commands */
    CLIENT_CMD_SETUP,
    CLIENT_CMD_REQUESTFILE,
    CLIENT_CMD_CHECKNAME,
    CLIENT_CMD_LOGIN,
    /* Ns_Account mode only commands */
    CLIENT_CMD_NEWCHAR,
    CLIENT_CMD_DELCHAR,
    CLIENT_CMD_ADDME,
    /* Ns_Playing mode only commands */
    CLIENT_CMD_FACE, /* special case: Allowed since Ns_Login for face sending servers */
    CLIENT_CMD_MOVE,
    /* end of pre-processed cmds */
    CLIENT_CMD_APPLY,
    CLIENT_CMD_EXAMINE,
    CLIENT_CMD_INVMOVE,
    CLIENT_CMD_GUITALK,
    CLIENT_CMD_LOCK,
    CLIENT_CMD_MARK,
    CLIENT_CMD_FIRE,
    CLIENT_CMD_GENERIC,
    CLIENT_CMD_DYNAMIC_INTERFACE,
    CLIENT_CMD_MOVETO,

    CLIENT_CMD_MAX_NROF
} _client_cmd;


/* Important define: we don't allow bigger data tail blocks as this max! */
#define MAX_DATA_TAIL_LENGTH 255


/* helper defines for calculating the data tail size of binary commands */
#define PARM_SIZE_CHAR     1
#define PARM_SIZE_SHORT    2
#define PARM_SIZE_INT      4


/* List of server to client (sc) binary command tags */
typedef enum server_client_cmd {
    SERVER_CMD_PING,
    SERVER_CMD_DRAWINFO,
    SERVER_CMD_ADDME_FAIL,
    SERVER_CMD_MAP2,
    SERVER_CMD_DRAWINFO2,
    SERVER_CMD_ITEMX,
    SERVER_CMD_SOUND,
    SERVER_CMD_TARGET,
    SERVER_CMD_UPITEM,
    SERVER_CMD_DELITEM,
    SERVER_CMD_STATS,
    SERVER_CMD_IMAGE,
    SERVER_CMD_FACE1,
    SERVER_CMD_SKILLRDY,
    SERVER_CMD_PLAYER,
    SERVER_CMD_SPELL_LIST,
    SERVER_CMD_SKILL_LIST,
    SERVER_CMD_GOLEMCMD,
    SERVER_CMD_ACCNAME_SUC,
    SERVER_CMD_SETUP,
    SERVER_CMD_DATA,
    SERVER_CMD_ITEMY,
    SERVER_CMD_GROUP,
    SERVER_CMD_INVITE,
    SERVER_CMD_GROUP_UPDATE,
    SERVER_CMD_INTERFACE,
    SERVER_CMD_BOOK,
    SERVER_CMD_MARK,
    SERVER_CMD_ACCOUNT,
#ifdef USE_CHANNELS
    SERVER_CMD_CHANNELMSG,
#endif
    SERVER_CMD_DYNAMIC_INTERFACE,

    BINAR_CMD /* last entry */
} _server_client_cmd;

/* number of chars one account can control */
#define ACCOUNT_MAX_PLAYER 6

/* define how much gender we have - needed to check client_settings gender entries */
#define MAX_RACE_GENDER 4

/* TODO: add start skill ids to client_settings including this define */
#define MAX_START_SKILLS 4

/* return values for account login */
typedef enum account_status_enum
{
    ACCOUNT_STATUS_OK,
    ACCOUNT_STATUS_UNKNOWN,
    ACCOUNT_STATUS_EXISTS,
    ACCOUNT_STATUS_CORRUPT,
    ACCOUNT_STATUS_NOSAVE,
    ACCOUNT_STATUS_BANNED,
    ACCOUNT_STATUS_DISCONNECT,
    ACCOUNT_STATUS_WRONGPWD
} account_status;

/* tell the main account login function what to do */
typedef enum account_mode_enum
{
    ACCOUNT_MODE_LOGIN,
    ACCOUNT_MODE_CREATE
} account_mode;

/* return values for addme commands */
typedef enum addme_login_msg_struct {
    ADDME_MSG_OK,
    ADDME_MSG_UNKNOWN,
    ADDME_MSG_CORRUPT,
    ADDME_MSG_ACCOUNT,
    ADDME_MSG_TAKEN,
    ADDME_MSG_INTERNAL,
    ADDME_MSG_BANNED,
    ADDME_MSG_DISCONNECT,
    ADDME_MSG_WRONGPWD
} addme_login_msg;

enum
{
    SRV_CLIENT_SOUNDS,
    SRV_CLIENT_SKILLS,
    SRV_CLIENT_SPELLS,
    SRV_CLIENT_SETTINGS,
    SRV_CLIENT_ANIMS,
    SRV_CLIENT_BMAPS,
    SRV_CLIENT_FILES /* last index */
};


/* list of requested files shared between server and client */
#define DATA_PACKED_CMD 0x80


enum
{
    DATA_CMD_NO,
    DATA_CMD_SOUND_LIST,
    DATA_CMD_SKILL_LIST,
    DATA_CMD_SPELL_LIST,
    DATA_CMD_SETTINGS_LIST,
    DATA_CMD_ANIM_LIST,
    DATA_CMD_BMAP_LIST
};


/* ID's for the various stats of the player char
 * Note: Not really a low level protocol part but
 * this must be 1:1 shared and changes will inflict
 * every time a protocol change too
 */
#define CS_STAT_HP          1
#define CS_STAT_MAXHP       2
#define CS_STAT_SP          3
#define CS_STAT_MAXSP       4
#define CS_STAT_STR         5
#define CS_STAT_INT         6
#define CS_STAT_WIS         7
#define CS_STAT_DEX         8
#define CS_STAT_CON         9
#define CS_STAT_CHA         10
#define CS_STAT_EXP         11
#define CS_STAT_LEVEL       12
#define CS_STAT_WC          13
#define CS_STAT_AC          14
#define CS_STAT_DAM         15
#define CS_STAT_ARMOUR      16
#define CS_STAT_SPEED       17
#define CS_STAT_FOOD        18
#define CS_STAT_WEAP_SP     19
#define CS_STAT_RANGE       20
#define CS_STAT_TITLE       21
#define CS_STAT_POW         22
#define CS_STAT_GRACE       23
#define CS_STAT_MAXGRACE    24
#define CS_STAT_FLAGS       25
#define CS_STAT_WEIGHT_LIM  26
#define CS_STAT_EXT_TITLE   27

#define CS_STAT_REG_HP      28
#define CS_STAT_REG_MANA    29
#define CS_STAT_REG_GRACE   30
#define CS_STAT_TARGET_HP   31
#define CS_STAT_SPELL_FUMBLE 32

#define CS_STAT_DIST_WC     33
#define CS_STAT_DIST_DPS    34
#define CS_STAT_DIST_TIME   35

#define CS_STAT_ACTION_TIME   36

/* Start & end of skill experience + skill level, inclusive. */
#define CS_STAT_SKILLEXP_START      118
#define CS_STAT_SKILLEXP_END        129
#define CS_STAT_SKILLEXP_AGILITY    118
#define CS_STAT_SKILLEXP_AGLEVEL    119
#define CS_STAT_SKILLEXP_PERSONAL   120
#define CS_STAT_SKILLEXP_PELEVEL    121
#define CS_STAT_SKILLEXP_MENTAL     122
#define CS_STAT_SKILLEXP_MELEVEL    123
#define CS_STAT_SKILLEXP_PHYSIQUE   124
#define CS_STAT_SKILLEXP_PHLEVEL    125
#define CS_STAT_SKILLEXP_MAGIC      126
#define CS_STAT_SKILLEXP_MALEVEL    127
#define CS_STAT_SKILLEXP_WISDOM     128
#define CS_STAT_SKILLEXP_WILEVEL    129

#define CS_STAT_RESERVED_HP         130
#define CS_STAT_RESERVED_SP         131
#define CS_STAT_RESERVED_GRACE      132

#define CS_STAT_RES_START           133
#define CS_STAT_RES_END             (133+NROFATTACKS-1)

#define UPD_LOCATION    (1 << 0)
#define UPD_FLAGS       (1 << 1)
#define UPD_WEIGHT      (1 << 2)
#define UPD_FACE        (1 << 3)
#define UPD_NAME        (1 << 4)
#define UPD_ANIM        (1 << 5)
#define UPD_ANIMSPEED   (1 << 6)
#define UPD_NROF        (1 << 7)
#define UPD_DIRECTION   (1 << 8)
#define UPD_QUALITY     (1 << 9)
#define UPD_SERVERFLAGS (1 << 15)
//#define UPD_ALL         0xffff

/* Item apply values -- only set if F_APPLIED */
#define A_READIED 1
#define A_WIELDED 2
#define A_WORN    3
#define A_ACTIVE  4
#define A_APPLIED 5

/* Item flags. */
/* Why the huge gap between F_APPLIED and F_ETHEREAL? F_ETHEREAL could be 1<<5 or 1<<6.
 * Then we could fit these flags into a uint16_t whereas now we need uint32_t. * -- Smacky 20130305 */
 // We should keep uint32_t, I have inserted F_IDENTIFIED on 1<<6 and this would mean we have mainly used all uint16_t space up.
 // Only implementing one more flag and we need to change this back to unit32.
 // Client is also not interested in F_NOPICK, I didn't found any logic in client in relation to this flag
#define F_APPLIED   ((1 << 4) - 1)
// NOTE that IDENTIFIED and UNIDENTIFIED are specifically separate here. This allows us to tell the client whether
// or not to expect the next bytes to be identified-only info, while also allowing us to hide the "unidentified" 
// client icon for uninteresting scenery objects which aren't identified.
#define F_IDENTIFIED (1 << 5)
#define F_UNIDENTIFIED (1 << 6)
#define F_ETHEREAL  (1 <<  7)
#define F_INVISIBLE (1 <<  8)
#define F_UNPAID    (1 <<  9)
#define F_MAGIC     (1 << 10)
#define F_CURSED    (1 << 11)
#define F_DAMNED    (1 << 12)
#define F_OPEN      (1 << 13)
#define F_NOPICK    (1 << 14)
#define F_LOCKED    (1 << 15)
#define F_TRAPED    (1 << 16)

/* Map flags for thing over and thing under. */
#define FFLAG_SLEEP     (1 << 0) // sleeping
#define FFLAG_CONFUSED  (1 << 1) // confused
#define FFLAG_PARALYZED (1 << 2) // paralyzed
#define FFLAG_SCARED    (1 << 3) // scared - it will run away
#define FFLAG_EATING    (1 << 4) // eating
#define FFLAG_INVISIBLE (1 << 5) // invisible (normal or gmaster)
#define FFLAG_ETHEREAL  (1 << 6) // ethereal
#define FFLAG_BLINDED   (1 << 7) // blinded
#define FFLAG_PROBE     (1 << 8) // probed !Flag is set by map2 cmd!

/* maximum reachable level */
#define MAXLEVEL 110

typedef enum _gui_npc_mode
{
    GUI_NPC_MODE_NO,
    GUI_NPC_MODE_NPC,
    GUI_NPC_MODE_RHETORICAL,
    GUI_NPC_MODE_QUEST,
    GUI_NPC_MODE_END
}
_gui_npc_mode;

typedef enum altact_mode_t
{
    ALTACT_MODE_ARCHERY,
    ALTACT_MODE_SPELL,
    ALTACT_MODE_SKILL,
    ALTACT_MODE_PRAYER,
    ALTACT_MODE_DEVICE,
    ALTACT_MODE_THROWING,

    ALTACT_NROF // must be last entry
}
altact_mode_t;

////////////////////////////////////////////////
// I have moved the object struct to protocol.h. This allows us to synchronize
// much more with the client, which gives the ability for the client to control
// how information is displayed. This means examining items or mobs no longer 
// needs to be a huge text dump, and items can even be compared side-by-side.
// 
// There is a drawback though - changes to this struct could now cause the client
// to misinterpret commands, and likely crash. This is partially mitigated by 
// separating the struct into sections and marking the first var in each section.
// This allows the use of 'offsetof' to send only parts of the object which the
// client should know about.
//
// It is still important to remember a full protocol update is needed any time 
// object fields which are sent to the client are added, removed, or changed in type.
//
// The first section (unlabeled) contains server-only vars which are not copied by 
// copy_object(). This section ends at OB_FIRST_COPIED_FIELD.
//
// CLIENT_A fields are always synched with the client
// CLIENT_I fields are synched if the object is identified
// CLIENT_E fields are synched if the object is identified, only when the player
//          examines the item.
// CLIENT_S fields cannot be sent with a simple memcpy, since the server uses 
// shared strings while the client uses fixed buffers. So any time those need to
// be sent to the client they will be handled specially. 
//
// After the CLIENT_S section nothing is synched with the client.
//
// -- _people_ 20240327
////////////////////////////////////////////////

#define CLIENT_A
#define CLIENT_I
#define CLIENT_E
#define CLIENT_S

// Client only gets the first 32 bits of flags. Server has this set elsewhere.
#ifdef DAIMONIN_CLIENT
#  define NROF_ATTACKS NROFATTACKS
#else
#  include "typedefs.h"
#endif

typedef int8_t          stat_t;
typedef uint32_t        tag_t;
typedef struct living_t living_t;

#ifndef NUM_FLAGS_32
#  define NUM_FLAGS_32 1
#  define NUM_FLAGS_32_OVERRIDE
#endif

/* Unaligned: 37/37
 * Internal padding: 0/0
 * Trailing padding: 3/3
 * A proposal below was to save 2 bytes by changing ac and wc from int16_t to
 * uint8_t which would decrease the footprint to 35 unaligned + 1 trailing = 36
 * aligned.
 *
 * -- Smacky 20140822 */
struct living_t
{
    int32_t exp;      // experience
    int32_t hp;       // current hit points
    int32_t maxhp;    // max hit points
    int16_t sp;       // current mana
    int16_t maxsp;    // max mana
    int16_t grace;    // current grace
    int16_t maxgrace; // max grace
    int16_t food;     // how much food in stomach NOT USED IN THIS WAY
    int16_t dam;      // how much damage this object does when hitting
    int16_t wc;       // we can safe here 2 bytes by setting wc/ac to uint8_t
    int16_t ac;       // i had tested it for all uses until now.
    int8_t  thac0;    // every roll >= thac0 is a hit, despite of target ac
    int8_t  thacm;    // every roll < thacm is a miss, despite of target ac
    stat_t  Str;
    stat_t  Dex;
    stat_t  Con;
    stat_t  Wis;
    stat_t  Cha;
    stat_t  Int;
    stat_t  Pow;
};

struct object_t
{
#ifndef DAIMONIN_CLIENT
    // Variables from here until OB_FIRST_COPIED_FIELD are not copied by copy_object()
    object_t *active_next;    /* Next & previous object in the 'active' */
    object_t *active_prev;    /* List.  This is used in process_events
                               * so that the entire object list does not
                               * need to be gone through.
                               */
    object_t *below;          /* Pointer to the object stacked below this one */
    object_t *above;          /* Pointer to the object stacked above this one
                               * Note: stacked in the *same* environment
                               */
    object_t *inv;            /* Pointer to the first object in the inventory */
    object_t *env;            /* Pointer to the object which is the environment.
                               * This is typically the container that the object is in.
                               * if env == NULL then the object is on a map or in the nirvana.
                               */
    object_t *more;         /* Pointer to the rest of a large body of objects */
    object_t *head;         /* Points to the main object of a large body */
    map_t *map;          /* Pointer to the map in which this object is present */
#endif

// First always-synched field
#define FIRST_CLIENT_A  count
    CLIENT_A tag_t      count;              /* Which nr. of object created this is. */

// Variables above here are not copied in copy_object()
#define OB_FIRST_COPIED_FIELD item_condition
    CLIENT_A uint8_t    item_condition;     /* condition of repair of an item - from 0 to 100% item_quality */
    CLIENT_A int64_t    value;              /* How much money it is worth (or contains) */
    CLIENT_A int32_t    weight;             /* Attributes of the object - the weight */
    CLIENT_A int32_t    carrying;           /* How much weight this object contains (of objects in inv) */
    CLIENT_A uint32_t   nrof;               /* How many of the objects */
    CLIENT_E uint8_t    type;               /* PLAYER, BULLET, etc.  See define.h - must be < ARCH_MAX_TYPES */
    CLIENT_E uint8_t    subtype;            /* sub type definition - this will be send to client too */

// First field sent to the client only on examine.
#define FIRST_CLIENT_E  stats
    CLIENT_E living_t   stats;            /* object stats like hp, sp, grace ... */

    CLIENT_E int8_t     deflect_castable;   // % of castable damage deflected
    CLIENT_E int8_t     deflect_missile;    // % of missile damage deflected

    CLIENT_E int32_t    weight_limit;       // Weight-limit of object. Used primarily on players, containers, and triggers

    CLIENT_E uint16_t   path_attuned;       /* Paths the object is attuned to */
    CLIENT_E uint16_t   path_repelled;      /* Paths the object is repelled from */
    CLIENT_E uint16_t   path_denied;        /* Paths the object is denied access to */

    CLIENT_E uint16_t   material;           /* What materials this object consist of */
    CLIENT_E int16_t    material_real;      /* This hold the real material value like what kind of steel */

    // TODO: look through last_* to see if these actually warrant being sent to the client
    CLIENT_E int16_t    last_heal;          /* Last healed. Depends on constitution */
    CLIENT_E int16_t    last_sp;            /* As last_heal, but for spell points */
    CLIENT_E int16_t    last_grace;         /* as last_sp, except for grace */
    CLIENT_E int16_t    last_eat;           /* How long since we last ate */

    CLIENT_E int8_t     glow_radius;        /* object is a light source */
    CLIENT_E int8_t     magic;              /* Any magical bonuses to this item */
    CLIENT_E int8_t     level;              /* the level of this object (most used for mobs & player) */

    CLIENT_E uint8_t    item_quality;       /* quality of a item in range from 0-100 */
    CLIENT_E uint8_t    item_race;          /* item crafted from race x. "orcish xxx", "dwarven xxxx" */
    CLIENT_E uint8_t    item_level;         /* level needed to use or apply this item */
    CLIENT_E uint8_t    item_skill;         /* if set and item_level, item_level in this skill is needed */

    CLIENT_E int8_t     resist[32];         /* Intrinsic resist against damage - range from -125 to +125 */
    CLIENT_E uint8_t    attack[32];         /* our attack values (only positiv ones */

    CLIENT_E float      speed;              /* The overall speed of this object_t */
    CLIENT_E float      weapon_speed;       /* new weapon speed system. swing of weapon */

#ifdef DAIMONIN_CLIENT
#define CLIENT_OBJ_STR_LEN 128
#define CLIENT_OBJ_MSG_LEN 1024

    CLIENT_S char name[CLIENT_OBJ_STR_LEN];
    CLIENT_S char egoname[CLIENT_OBJ_STR_LEN];
    CLIENT_S char title[CLIENT_OBJ_STR_LEN];
    CLIENT_S char race[CLIENT_OBJ_STR_LEN];
    CLIENT_S char slaying[CLIENT_OBJ_STR_LEN];
    CLIENT_S char msg[CLIENT_OBJ_MSG_LEN];
};
#else

    // Strings must be a separate category because the client does not use the same strings as the server
#define FIRST_CLIENT_S name
    /* These get an extra shstr_add_refcount(), after having been copied by memcpy().
     * All fields beow this point are automatically copied by memcpy.  If
     * adding something that needs a refcount updated, make sure you modify
     * copy_object to do so.  Everything below here also gets cleared
     * by free_object_data()
     */
    CLIENT_S shstr_t *name;         /* The name of the object, obviously... */
    CLIENT_S shstr_t *egoname;      // the name of the ego to whom we are bound
    CLIENT_S shstr_t *title;        /* Of foo, etc */
    CLIENT_S shstr_t *race;         /* human, goblin, dragon, etc */
    CLIENT_S shstr_t *slaying;      // Item deals extra damage to this race. Used as map path for exits.
    CLIENT_S shstr_t *msg;          /* If this is a book/sign/magic mouth/etc */


    // Objects from here on are all server-only.

// The client needs only the first 32 bits, which will be sent separately from the bulk of the object
#ifdef __CLIENT_H
    uint32_t          flags;
#else
    uint32_t          flags[NUM_FLAGS_32]; // Used with QUERY_FLAG, etc. to control object flags
#endif

    archetype_t *arch;           /* Pointer to archetype */
    objectlink_t *randomitems;    /* thats now a linked list of treasurelist */
    objectlink_t *abilities;      // Same thing as randomitems, but generated at spawn rather than death.
    objectlink_t *masks;          // Masks applied to objects, such as artifact masks or monster modifiers

    void *custom_attrset; // Type-dependant extra data.

    /* we can remove chosen_skill & skillgroup by drop here a uint8_t with a list of skill
     * numbers. Mobs has no skill and player can grap it from player struct. For exp,
     * i will use skill numbers in golems/ammo and spell objects. So, this can be removed.
     */
    object_t *chosen_skill;   /* the skill chosen to use */
    object_t *skillgroup;     /* the exp. obj (category) assoc. w/ this object_t */

    /* now "real" object releated data */
    archetype_t *other_arch;     /* Pointer used for various things */
    face_t *face;           /* struct ptr to the 'face' - the picture(s) */
    face_t *inv_face;       /* struct ptr to the inventory 'face' - the picture(s) */

    tag_t           enemy_count;    /* What count the enemy has */
    object_t *enemy;          /* Monster/player to follow even if not closest */

    /* (only used by containers now =) */
    tag_t           attacked_by_count;  /* the tag of attacker, so we can be sure */
    object_t *attacked_by;    /* This object start to attack us! only player & monster */
    tag_t           owner_count;    /* What count the owner had (in case owner has been freed) */
    object_t *owner;          /* Pointer to the object which controls this one
                                     * Owner should not be referred to directly
                                     * - get_owner() should be used instead.
                                     */

    object_t *original;       /* Used to store the original, unbuffed version of an item. A buffed
                                     * item will revert to this state when it is saved. */
    uint8_t         buffed;         // Whether or not the object should contain any BUFF_FORCEs
    int8_t          max_buffs;      // How many buffs can this item support?

    /* *map is part of "object head" but this not? hmm */
    int16_t         x;              /* X-Position in the map for this object_t */
    int16_t         y;              /* Y-Position in the map for this object_t */
#ifdef USE_TILESTRETCHER
    int16_t         z;              /* Z-Position in the map (in pixels) for this object_t */
#endif
    uint8_t         layer;          /* the layer in a map, this object will be sorted in */

    int8_t          anim_enemy_dir;       /* special shadow variable: show dir to targeted enemy
                                             for mobs: activate attack animation for the given direction unless == -1 */
    int8_t          anim_moving_dir;      /* sic: shows moving dir or -1 when object do something else */

    int8_t          anim_enemy_dir_last;  /* if we change facing in movement, we must test for update the anim*/
    int8_t          anim_moving_dir_last; /* sic:*/
    int8_t          anim_last_facing;     /* the last direction this monster was facing */
    int8_t          anim_last_facing_last;/* the last direction this monster was facing backbuffer*/
    uint8_t         anim_speed;           /* animation speed in ticks */
    uint8_t         anim_speed_last;      /* ticks between animation-frames */

    /* TODO: get rid of this one with AI system change */
    uint8_t         run_away;           /* Monster runs away if it's hp goes below this percentage. */
    int8_t          egomode;            // 0=not bindable, -n=unbound, 1=player, 2=guild, 3=clan, 4 account, 5=player(fun)
    uint32_t        event_flags;        /* flags matching events of event objects inside object ->inv */
    float           speed_left;         /* How much speed is left to spend this round */
    float           weapon_speed_left;

    uint32_t        damage_round_tag;   /* needed for the damage info for client in map2 */
    uint32_t        update_tag;         /* this is used from map2 update! */

    uint16_t        terrain_type;       /* type flags for different enviroment (tile is under water, firewalk,...)
                                         * A object which can be applied GIVES this terrain flags to his owner
                                         */
    uint16_t        terrain_flag;       /* The object can move over/is unaffected from this terrain type */
    uint16_t        block_movement;     /* The object blocks objects moving in this direction from it's tile */

    int8_t          direction;          /* Means the object is moving that way. */
    int8_t          facing;             /* Object is oriented/facing that way. */
    uint8_t         quick_pos;          /* quick pos is 0 for single arch, xxxx0000 for a head
                                         * or x/y offset packed to 4 bits for a tail
                                         * warning: change this when include > 15x15 monster
                                         */

    uint16_t        animation_id;       /* An index into the animation array */
    uint16_t        inv_animation_id;   /* An index into the animation array for the client inv */
    uint8_t         state;              // Current frame of animation

    uint16_t        last_damage;        /* thats the damage send with map2 */

#ifdef POSITION_DEBUG
    int16_t         ox, oy;             /* For debugging: Where it was last inserted */
#endif
};
#endif

#ifdef NUM_FLAGS_32_OVERRIDE
#  undef NUM_FLAGS_32
#endif

#undef CLIENT_A
#undef CLIENT_I
#undef CLIENT_E
#undef CLIENT_S

extern int account_name_valid(char *cp);
extern int account_char_valid(char c);
extern int password_valid(char *cp);
extern int password_char_valid(char c);
extern int player_name_valid(char *cp);
extern int player_char_valid(char c);
extern int transform_account_name_string(char *name);
extern int transform_player_name_string(char *name);

#endif /* ifndef __PROTOCOL_H */
