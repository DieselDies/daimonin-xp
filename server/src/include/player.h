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

#ifndef __PLAYER_H
#define __PLAYER_H

/* used for item damage system */
enum
{
    PLAYER_EQUIP_MAIL = 0, /* First entry should always be 0 */
    PLAYER_EQUIP_GAUNTLET,
    PLAYER_EQUIP_BRACER,
    PLAYER_EQUIP_HELM,
    PLAYER_EQUIP_SHOULDER,
    PLAYER_EQUIP_LEGS,
    PLAYER_EQUIP_BOOTS,
    PLAYER_EQUIP_CLOAK,
    PLAYER_EQUIP_GIRDLE,
    PLAYER_EQUIP_SHIELD,
    PLAYER_EQUIP_RRING,
    /* this must 1 entry before LRING! */
    // I removed some of this hardcoded index+x adressing and used PLAYER_EQUIP_RRING and PLAYER_EQUIP_LRING directly
    // but better keep rings in this order
    PLAYER_EQUIP_LRING,
    PLAYER_EQUIP_AMULET,
    PLAYER_EQUIP_WEAPON1,
    PLAYER_EQUIP_BOW, // shared slot wand, rod, horn, bow, throwing weapon
    PLAYER_EQUIP_AMUN, // ammo slot
    // there is some unclean code handling, when using ->subtype to differentiate ammo from throwing weapons
    // here is the correct logic
    // SUBTYPE_MISSILE_THROW is defined as BIT 128 and first impact throwing weapon is 0 (+128) = 128
    // so checking for ammo is: if ->subtype < SUBTYPE_MISSILE_THROW
    // checking for throwing weapons is: if ->subtype >= SUBTYPE_MISSILE_THROW
    // normally the BIT 128 check would be cleanest, but other is faster comparison, without the need of an extra bit operation
    // also could be better to define PLAYER_EQUIP_THROWING_WEAPON
    // but that would need also fixing maps and player data or build a compatible loader logic with version control
    PLAYER_EQUIP_ITEM, // shared slot light sources and items
    PLAYER_EQUIP_MAX
    /* last index */
};

/* we can include more flags here... */

#define PLAYER_AFLAG_NO       0
#define PLAYER_AFLAG_FIGHT    1 /* if this flag is set, show player fight animation */
#define PLAYER_AFLAG_ENEMY    2 /* if this flag is set at END of a animation,
                                 * set fight flag and clear this flag. It is set in hit_player()
                                 * when the player swings to an enemy
                                 */
#define PLAYER_AFLAG_ADDFRAME 4 /* intern */

/* mute engine */

#define MUTE_MODE_SHOUT 1
#define MUTE_MODE_SAY   2

#define MUTE_FLAG_SHOUT         0x01
#define MUTE_FLAG_SHOUT_WARNING 0x02
#define MUTE_FLAG_SAY           0x04
#define MUTE_FLAG_SAY_WARNING   0x08
#define MUTE_FLAG_SILENCE       0x16

#define MUTE_FREQ_SHOUT     16
#define MUTE_FREQ_SAY       16
#define MUTE_AUTO_NORMAL    (8*10)
#define MUTE_AUTO_HARD      (8*30)
#define MUTE_MSG_FREQ       (8*5)

#define PLAYER_HPGEN_DELAY 10

/* QUCKHACK - can be removed for 1.0 */
#define PLAYER_FILE_VERSION_DEFAULT 0
#define PLAYER_FILE_VERSION_BETA4   2

/* Macro to save the player file and the instance or unique map he is on. This
 * goes some way to preventing item duping. */
/* This is an anti-duping measure: when a player leaves an instance or
 * unique map, save the player file. The map is then also saved below,
 * meaning that the two object list should not get out of sync. Also,
 * save on logout always. */
/* When there are still players or (TODO) permanently loading mobs on
 * the map, mark it as still in memory. */
#define PLAYER_SAVE(_PL_, _OLD_, _NEW_) \
    if ((_NEW_) == NULL || \
        (((_OLD_)->status & (MAP_STATUS_INSTANCE | MAP_STATUS_UNIQUE)))) \
     { \
        (void)player_save((_PL_)->ob); \
    } \
    if (((_OLD_)->status & MAP_STATUS_MULTI) || \
        map_save((_OLD_))) \
    { \
        if ((_OLD_)->player_first || \
            (_OLD_)->perm_load) \
        { \
            (_OLD_)->in_memory = MAP_MEMORY_ACTIVE; \
        } \
    }

/* slowly reworking this struct - some old values in - MT2003 */
struct player_t
{
    /* this is not cleared with memset - seek for offsetof((....,maplevel) */

    player_t   *prev;               /* Pointer to the prev player. if NULL, this is the first one */
    player_t   *next;               /* Pointer to next player, NULL if this is last */

    NewSocket   socket;             /* Socket information for this player */

    /* WARNING!: maplevel MUST be the first struct member after socket! */
    /* start of hash strings ptr... */
    const char         *maplevel;              /* Name of the map the player is on */

    const char         *instance_name;         /* Name of the map the player is on */
    const char         *group_invite_name;     /* GROUP_BIT_INVITE: This player name can invite you */
    const char         *savebed_map;           /* map where player will respawn after death */
    const char         *orig_savebed_map;      /* map where player will respawn after death (original map) */
    const char         *orig_map;              /* Name of the map the player is on (original map) */
    const char         *temp_removal_map;      /* map the player is 'on', but temp removed from */
    /* we store the account name here too so we can later load player from dm accounts */
    const char         *account_name;          /* name of the account this player is part of */
    /* hash strings end*/

    uint32              name_changed        : 1;   /* If true, the player has set a name. */
    uint32              update_los          : 1;   /* If true, update_los() in draw(), and clear */
    uint32              combat_mode         : 1;   /* if true, player is in combat mode, attacking with weapon */
    uint32              rest_mode           : 1;   /* if true, player is going "resting" - resting mode will be interrupted when player moves or get hit */
    uint32              rest_sitting        : 1;   /* if true, player is sitting - sitting + rest mode = regeneration */

    uint8               gmaster_wizpass     : 1;   // 1= pass through walls, over move apply objects, etc
    uint8               gmaster_matrix      : 4;   // 1-15= see first system object on square and show clayers
    uint8               gmaster_stealth     : 1;   // 1= player undetectable to mobs
    uint8               gmaster_invis       : 1;   // 1= is invisible, only SAs can see

    uint32              personal_light      : 3;   /* must be enough bits to hold MAX_DARKNESS */
    uint32              known_spell         : 1;   /* True if you know the spell of the wand */
    uint32              last_known_spell    : 1;   /* What was last updated with draw_stats() */
    uint32              update_skills       : 1;   /* update skill list when set */
    uint32              privacy             : 1;

    /* Instance system */
    long                instance_id;            /* instance_id is unique per server restart */
    int                 instance_num;           /* instance_num is unique per instance */
    uint32              instance_flags;         /* status info of the instance */
    uint16              instance_difficulty;    // Used for maps with dynamic difficulty via instances

    int                 map_update_cmd;         /* for server->client protocol */
    int                 map_update_tile;        /* for server->client protocol */
    map_t              *last_update;            /* when moving on tiled maps, player can change
                                                 * map without triggering mapevents and new_map_cmd.
                                                 * This will break client cache and script events.
                                                 * This value will used as control value.*/

    object_t           *ob;                   /* The object representing the player */
    object_t           *selected_weapon;      /* thats the weapon in our hand */
    object_t           *skill_weapon;         /* thats the hth skill we use when we not use a weapon (like karate) */
    // todo rename to pl->unarmed_skill or pl->hth_skill

    object_t           *target_ob;
    tag_t               target_tag;
    sint16              target_index;
    uint8               target_mode;
    sint8               target_level;
    sint8               target_colr;
    object_t           *equipment[PLAYER_EQUIP_MAX];    /* pointers to applied items in the players inventory */
    object_t           *skill_ptr[NROFSKILLS];          /* quick jump table to skill objects in the players inv. */

    int                 base_skill_group[3];            /* guild/base exp skill groups for default exp gain */
    int                 base_skill_group_exp[3];        /* % adjustment for exp gain */
    object_t           *guild_force;
    object_t           *highest_skill[NROFSKILLGROUPS]; /* highest skill of every skill group */

    object_t           *skillgroup_ptr[NROFSKILLGROUPS];        /* skill exp groups ptr (agility, mental,..) */
    int                 last_skillgroup_exp[NROFSKILLGROUPS];   /* shadow variables for client updating */
    int                 last_skillgroup_level[NROFSKILLGROUPS]; /* sic */

    object_t           *mark;                   /* marked object_t */
    object_t           *age_force;              /* quick jump to our age force */

    object_t           *map_below;              /* ptr used from local map player chain */
    object_t           *map_above;
    object_t           *container;              /* Current container being used. */
    uint32              container_count;        /* the count of the container */
    object_t           *container_above;        /* that points to a PLAYER ob, accessing this container too!
                                                 * if this is NULL, we are the "last" one looking in ->container.
                                                 */
    object_t           *container_below;        /* same as above - if this is NULl, we are "last" looking the container */

    int                 state;                  /* player system state... PLAYING, LOGIN IN... */
    int                 dist_dps;
    int                 dist_last_dps;
    int                 dist_wc;
    int                 dist_last_wc;
    int                 dist_action_time;
    int                 dist_last_action_time;

    sint8               speed_bonus;
    int                 dam_bonus;              /* damage bonus from equipment (additional to the weapons) */
    int                 wc_bonus;
    int                 dps;                    /* damage per second value from fix_player() for client and info */
    int                 last_dps;
    int                 target_hp;              /* for the client target HP marker - special shadow*/
    char                target_hp_p;            /* for the client target HP real % value*/
    int                 set_skill_weapon;       /* skill number of used weapon skill for fast access */
    // todo rename to pl->equipped_weapon_skill_id

    int                 set_skill_archery;      /* same for archery */
    // todo rename to pl->equipped_ranged_skill_id

    int                 bed_x;                  /* x,y - coordinates of respawn (savebed) */
    int                 bed_y;
    int                 map_x;                  /* x,y - coordinates of login/start map */
    int                 map_y;
    int                 gmaster_mode;
    objectlink_t       *gmaster_node;

    /* mute and "communication" frequency control */
    uint32              mute_flags;
    unsigned long       mute_freq_shout;
    unsigned long       mute_freq_say;
    unsigned long       mute_msg_count; /* tell only all x seconds the player "you are still muted" */
    unsigned long       mute_counter;   /* must "mutes" all except "talk".
                                         * So, don't get muted when on a map with magic mouth
                                         */

    int                 action_timer;               /* weapon_speed_left * 1000 and cast from float to int for client */
    int                 last_action_timer;          /* previous value sent to the client */
    int                 guild_updated;              /* See login.c */
    object_t           *quest_one_drop;
    object_t           *quests_done;
    object_t           *quests_type_normal;
    object_t           *quests_type_kill;

    tag_t               quest_one_drop_count;
    tag_t               quests_done_count;
    tag_t               quests_type_normal_count;
    tag_t               quests_type_kill_count;

    uint32              exp_calc_tag;               /* used from aggro.c/exp.c */
    object_t           *exp_calc_obj;
    uint32              mark_count;                 /* count or mark object_t */
    sint32              skill_exp[NROFSKILLS];      /* shadow register for updating skill values to client */
    uint32              mode;                       /* Mode of player for pickup. */
    sint32              group_id;                   /* unique group id number - this is a unique number like the object count */
    int                 exp_bonus;                  /* extra exp bonus */
    int                 weapon_sp;                  /* weapon speed - float *1000 for the client */
    int                 map_tile_x, map_tile_y;     /* these is our last position of map we send to client */
    int                 map_off_x, map_off_y;       /* scroll offset between 2 maps of client update */

    int                 speed_enc_base;             /* calculated in fix_player to recalc speed with changed weight */
    int                 speed_enc_limit;
    int                 speed_reduce_from_disease;
    int                 speed_enc;                  /* fix_player(): % of the weight & armour encumbrance effecting speed. */
    int                 last_speed_enc;             /* last speed_enc value send to client */

    int                 spell_fumble;               /* fix_player(): chance to fumble a spell (armour effects or others) */
    int                 last_spell_fumble;          /* last value send to client */
    uint32              weight_limit;               /* real weight limit from fix_player(): weight + str stats add */
    /* we don't need here the count of group object links- because the game will explicit
     * link/unlink party members when their player object change.
     * exception is group leader - its only used to confirm a invite
     */
    object_t           *group_leader;               /* pointer to group leader or invite */
    uint32              group_leader_count;         /* for invite... */
    object_t           *group_prev;                 /* previous member of group */
    object_t           *group_next;                 /* next member of group */

    uint32              update_ticker;              /* global_round tick where player was updated */
    float               speed;                      /* shadow speed value, set in fix_player() to cover flag effects */

    sint16              age;         /* the age of our player */
    sint16              age_add;     /* unnatural changes to our age - can be removed by restoration */
    sint16              age_changes; /* permanent changes .... very bad (or good when younger) */
    sint16              age_max;     /* the age of our player */
    sint16              skill_level[NROFSKILLS]; /* shadow register for updint skill levels to client */
    sint16              encumbrance;             /*  How much our player is encumbered  */
    uint16              anim_flags;              /* some anim flags for special player animation handling */

    uint16              nrofknownspells;              /* Index in the above array */
    sint16              known_spells[NROFREALSPELLS]; /* Spells known by the player */

    int                 gen_hp;                     /* Bonuses to regeneration speed of hp in % */
    int                 gen_sp;                     /* Bonuses to regeneration speed of sp in % */
    int                 gen_grace;                  /* Bonuses to regeneration speed of grace in % */
    int                 last_gen_hp;                /* used for client update */
    int                 last_gen_sp;
    int                 last_gen_grace;

    sint32              reserved_hp; // Amount of HP reserved from skill/spell effects. This reduces "effective max HP"
    sint16              reserved_sp;
    sint16              reserved_grace;
    sint32              last_reserved_hp;
    sint16              last_reserved_sp;
    sint16              last_reserved_grace;

    int                 reg_hp_num;                 /* thats how much every reg tick we get in points */
    int                 reg_sp_num;
    int                 reg_grace_num;
    int                 reg_timer;                  /* used to call regeneration functions */
    int                 damage_timer;               /* hp recovery timer for last hp */
    int                 resting_reg_timer;          /* when resting this timer manages the pre waiting time */
    int                 normal_reg_timer;           /* we handle normal regeneration all x seconds */

    int                 food_status;                /* show regeneration status to client */
    int                 last_food_status;

    sint16              status;                     /* type of map we have saved */

    uint8               bed_status;
    uint8               group_mask;                 /* group mask use GROUP_BIT_XX */
    uint8               group_nrof;                 /* number of players in group */
    uint8               group_nr;                   /* player is #group_nr in his group - used for fast update */


    int                 last_weapon_sp;
    int                 p_ver;


    /* for smaller map sizes, only the the first elements are used (ie, upper left) */
    uint32              los_array[MAP_CLIENT_X][MAP_CLIENT_Y]; /* in fact we only need char size, but use int for faster access */

    /* we should really rethink this concept

    level bonus hp, sp and grace
    each bonus has an array from index 0 to index MAXLEVEL
    each index stores the bonus rolled for this level
    I don't like this concept, but I reworked the code, I removed several bugs and lots of inefficiency around this logic.
    index 0 is now used as kind of flag, to order fixplayer to recalc the sums of this array.
    in combination with levelsum index means: 0 recalc the sum, not 0 use the cached value
    index 1 is used to store the start values for level 1, old logic stored there invalid not used values
    index 1 need to be saved to be compatible to old player saves
    the initial level 1 calculation is now done once in player init and no more on each fix_player call
    level bonuses are stored from index 2 to max level(main, skillgroup)
    0 is no bonus (mostly for the indexes players have not reached the levels)
    not 0 means its a bonus for this level, also pois adjust this index,
    where a cursed poi sets it to 1 (lowest bonus) and a real poi sets it to max (see apply_potion)
    each levelup players get a bonus roll or a fixed bonus, depends on their level (see exp_adjust)
    these bonuses coming from the arches (races arch/intern/player/...) and are currently max hp = 8, maxsp = 3, maxgrace = 3
    at runtime these bonus are stored in
    ->arch->clone.stats.maxhp
    ->arch->clone.stats.maxsp
    ->arch->clone.stats.maxgrace

    // these arrays are saved/loaded in player files, where perfect veteran players with 110 in magic, prayer and main
    // have 3*109=327 lines with only one diggit +x line + three lines for the lev_hp/sp/grace, that's total 330 lines,
    // each player load/save need to handle
    lev_hp 110
    24
    8
    8
    ...
    lev_sp 110
    21
    3
    3
    ...
    lev_grace 110
    21
    3
    3
    ...
    would be technically cleaner to define this as sint8 instead of char */
    char                levhp[MAXLEVEL + 1];
    char                levsp[MAXLEVEL + 1];
    char                levgrace[MAXLEVEL + 1];

    // caches the sum of the above arrays for fixplayer
    // if fix_player finds a levhp[0], levsp[0], levgrace[0] == 0 it recalcs the sum and set these flags to 1
    // initial player load and exp_adjust toogle this flag to 0
    sint32              levhp_sum;
    sint16              levsp_sum;
    sint16              levgrace_sum;

    sint8               last_resist[NROFATTACKS]; /* shadow register for client update resist table */

    char                quick_name[SMALL_BUF];    /* thats rank + name +" the xxxx" */
    char                ext_title[SMALL_BUF];     /* for client: <Rank> <Name>\n<Gender> <Race> <Profession> */

    uint16              last_flags;        /* fire/run on flags for last tick */
    uint32              count;             /* Any numbers typed before a command */

    unsigned char       listening;         /* Which priority will be used in info_all */
    uint32              last_weight_limit; /* Last weight limit transmitted to client */
    living_t            orig_stats;        /* Can be less in case of poisoning */
    living_t            last_stats;        /* Last stats drawn with draw_stats() */
    long                last_weight;
    unsigned char       last_level;        /* client data: level player */

    uint32              last_activity_tick; // time stamped BEFORE the skill is processed in
                                            // process_players2 main.c and check_skill_action_time skill_util.c
    uint32              last_save_tick;
    uint32              last_death_tick;
    uint32              last_skill_tick;    // time stamped AFTER the skill is full processed in set_action_time skill_util.c

#ifdef USE_CHANNELS
    struct player_channel *channels;    /*channels player is 'on' */
    int                 channels_on;    /*temp disable all channels */
    unsigned int        channel_count;  /*channel count */
#endif

    /* i disabled this now - search for last_used in the code.
     * perhaps we need this in the future.
     */

    /*object_t *last_used;*/   /* Pointer to object last picked or applied */
    /*long last_used_id;*/     /* Safety measures to be sure it's the same */

    /* All pets owned by this player */
    objectlink_t   *pets;
    sint32          tadoffset; // offset of the last visited map

    msp_t *path_dest; // player's current pathfinding destination
    struct path_segment *path_start; // start node of player's pathfinding
    struct path_segment *path_at; // current node of player's pathfinding
};

extern player_t *find_player(char *plname);
extern player_t *find_player_hash(const char *plname);
extern void      display_motd(object_t *op);
uint8            player_leave_map(player_t * pl, map_t * newmap);
void             player_leave_game(player_t * pl);
void             player_free(player_t * pl);
extern void      destroy_player_struct(player_t *pl);
extern object_t *get_nearest_player(object_t *mon);
extern int       path_to_player(object_t *mon, object_t *pl, int mindiff);
extern void      give_initial_items(object_t *pl, struct objectlink_t *items);
extern void      flee_player(object_t *op);
extern int       move_player(object_t *const op, int dir, const int flag);
extern void      move_player_forced(object_t *const op, int dir);
extern void      do_some_living(object_t *op);
extern void      cast_dust(object_t *op, object_t *throw_ob, int dir);
extern int       stand_near_hostile(object_t *who);
extern void      reset_instance_data(player_t *pl);
extern char     *get_online_players_info(player_t *who, player_t *diff, uint8 force);
extern void      increment_pvp_counter(object_t *op, int counter);
extern int       command_pvp_stats(object_t *op, char *params);
extern void      player_fire_command(player_t *pl, altact_mode_t mode, int dir, char *params);
extern void      player_path_update(player_t *pl, msp_t *destination);
extern void      player_path_navigate(player_t *pl);

#endif /* ifndef __PLAYER_H */
