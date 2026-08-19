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
#include <loader.h>
#include <newserver.h>
#include <sproto.h>

/* This is a list of pointers that correspond to the FLAG_.. values.
 * This is a simple 1:1 mapping - if FLAG_FRIENDLY is 15, then
 * the 15'th element of this array should match that name.
 * If an entry is NULL, that is a flag not to loaded/saved. */
static const char *flag_names[NUM_FLAGS + 1] =
{
    /*   0 */ "sleep",
    /*   1 */ "confused",
    /*   2 */ "paralyzed",
    /*   3 */ "scared",
    /*   4 */ NULL, // "is_eating"
    /*   5 */ "is_invisible",
    /*   6 */ "is_ethereal",
    /*   7 */ "is_blind",
    /*   8 */ NULL, // FFLAG_PROBE - not a real server flag either
    /*   9 */ NULL, // free
    /*  10 */ NULL, // free
    /*  11 */ NULL, // free
    /*  12 */ NULL, // free
    /*  13 */ NULL, // free
    /*  14 */ NULL, // free
    /*  15 */ NULL, // free
    /*  16 */ NULL, // free
    /*  17 */ NULL, // free
    /*  18 */ NULL, // free
    /*  19 */ NULL, // free
    /*  20 */ NULL, // free
    /*  21 */ NULL, // free
    /*  22 */ NULL, // free
    /*  23 */ NULL, // free
    /*  24 */ NULL, // free
    /*  25 */ NULL, // free
    /*  26 */ NULL, // free
    /*  27 */ NULL, // free
    /*  28 */ NULL, // free
    /*  29 */ NULL, // free
    /*  30 */ NULL, // free
    /*  31 */ NULL, // free
    /*  32 */ "splitting",
    /*  33 */ "hitback",
    /*  34 */ "allowsview",
    /*  35 */ "blocksview",
    /*  36 */ "undead",
    /*  37 */ NULL, // "fix_player"
    /*  38 */ "unaggressive",
    /*  39 */ "can_reflect_missile",
    /*  40 */ "can_reflect_castable",
    /*  41 */ "no_spells",
    /*  42 */ "no_fix_player",
    /*  43 */ "is_evil",
    /*  44 */ "tear_down",
    /*  45 */ "run_away",
    /*  46 */ "pass_thru",
    /*  47 */ "can_pass_thru",
    /*  48 */ "feared",
    /*  49 */ "is_good",
    /*  50 */ "no_drop",
    /*  51 */ "reg_f",
    /*  52 */ "has_ready_spell",
    /*  53 */ "surrendered",
    /*  54 */ "rooted",
    /*  55 */ "slowed",
    /*  56 */ "can_use_armour",
    /*  57 */ "can_use_weapon",
    /*  58 */ "can_use_ring",
    /*  59 */ NULL, // "in_activelist"
    /*  60 */ "has_ready_bow",
    /*  61 */ "xrays",
    /*  62 */ NULL, // "no_apply"
    /*  63 */ "can_stack",
    /*  64 */ "lifesave",
    /*  65 */ "is_magical",
    /*  66 */ "sentient",
    /*  67 */ "stand_still",
    /*  68 */ "random_move",
    /*  69 */ "only_attack",
    /*  70 */ "no_send",
    /*  71 */ "stealth",
    /*  72 */ NULL, // "is_giving"
    /*  73 */ NULL, // "is_linked"
    /*  74 */ "cursed",
    /*  75 */ "damned",
    /*  76 */ "see_anywhere",
    /*  77 */ "known_magical",
    /*  78 */ "known_cursed",
    /*  79 */ "can_open_door",
    /*  80 */ "is_thrown",
    /*  81 */ "egolock",
    /*  82 */ NULL, // free
    /*  83 */ "is_male",
    /*  84 */ "is_female",
    /*  85 */ "applied",
    /*  86 */ "inv_locked",
    /*  87 */ "is_wooded",
    /*  88 */ "is_hilly",
    /*  89 */ "levitate",
    /*  90 */ "has_ready_weapon",
    /*  91 */ NULL, // free
    /*  92 */ "use_dmg_info",
    /*  93 */ "can_see_in_dark",
    /*  94 */ "is_cauldron",
    /*  95 */ "is_dust",
    /*  96 */ "no_steal",
    /*  97 */ "one_hit",
    /*  98 */ NULL, // FLAG_CLIENT_SENT
    /*  99 */ "berserk",
    /* 100 */ "no_attack",
    /* 101 */ "invulnerable",
    /* 102 */ "quest_item",
    /* 103 */ "is_traped",
    /* 104 */ "proof_phy",
    /* 105 */ "proof_ele",
    /* 106 */ "proof_mag",
    /* 107 */ "proof_sph",
    /* 108 */ "no_inv",
    /* 109 */ "is_donation",
    /* 110 */ "sys_object",
    /* 111 */ NULL, // "homeless_mob"
    /* 112 */ "unpaid",
    /* 113 */ "is_aged",
    /* 114 */ "make_invisible" ,
    /* 115 */ "make_ethereal",
    /* 116 */ NULL, // "spawn_immune"
    /* 117 */ "is_named",
    /* 118 */ NULL, // "spawn_mob"
    /* 119 */ "no_teleport",
    /* 120 */ "corpse",
    /* 121 */ "corpse_forced",
    /* 122 */ "player_only",
    /* 123 */ "no_prayers",
    /* 124 */ "one_drop",
    /* 125 */ "cursed_perm",
    /* 126 */ "damned_perm",
    /* 127 */ "door_closed",
    /* 128 */ "was_reflected",
    /* 129 */ "is_missile",
    /* 130 */ NULL, // free
    /* 131 */ NULL, // free
    /* 132 */ "is_assassin",
    /* 133 */ "remove_on_jump",
    /* 134 */ "no_save",
    /* 135 */ "pass_ethereal",
    /* 136 */ "no_pick",
    /* 137 */ "walk_on",
    /* 138 */ "no_pass",
    /* 139 */ "is_animated",
    /* 140 */ NULL, // "is_initialized"
    /* 141 */ "flying",
    /* 142 */ "lifelinked",
    /* 143 */ "friendly",
    /* 144 */ NULL, // "is_removed"
    /* 145 */ "been_applied",
    /* 146 */ NULL, // "inserted"
    /* 147 */ "unidentifiable",
    /* 148 */ "is_neutral",
    /* 149 */ "see_invisible",
    /* 150 */ "can_roll",
    /* 151 */ "obscuresview",
    /* 152 */ "is_turnable",
    /* 153 */ "walk_off",
    /* 154 */ "fly_on",
    /* 155 */ "fly_off",
    /* 156 */ "is_used_up",
    /* 157 */ "identified",
    /* 158 */ "reflecting",
    /* 159 */ "changing",
};

// instead of global variables, we have an extended object structure during loader processing
// so each object has his own work environment, we only need to pass a pointer to this structure from function to function
// this is still not optimal, but allow theoretically "endless" recursions
// some values are used to pass info to load_object call, some are only used inside parsing,
// some are needed to send back values to the outside
// we could optimize here more, we can remove the object_load_flag logic next
typedef struct _obX
{
    int parse_mode; // parse modes so we can better react in parse_cmd and fixes behind
    char* sp; // pointer to a memory string we want parse
    FILE* fp; // pointer to an (open) file we want to parse
    int fix; // 0 no fix, 1 normal fix, 2 special fix
    int mapflags; // used for some fixing, see fix_after_load
    float old_sleft; // used for some fixing, see fix_after_load

    int object_load_flag; // 1 object mode, only used around speed fixing
    artifact_t* amask_art; // pointer to an artifact, we want to parse in as an amask after "end" of object

    int mpart; // 0 singlepart detected, 1 multipart detected
} _obX;

// function prototypes for normal and special load functions
typedef int loadfunc_special_t(object_t *ob, _obX *obX, const char *val, const char *field);
typedef int loadfunc_t(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field);

typedef struct
{
    // The member name in object_t or living_t. This is used for offsetof calculations as well as logging.
    const char *name;
    // Offset in object_t at which this attribute can be found
    size_t offset1;
    // Offset in living_t for stats contained there
    size_t offset2;

    // 0 = loadfunc_t, 1 = loadfunc_special_t
    char type;

    // How much data needs to be copied to the new object member
    size_t size;

    union
    {
        // Normal functions used for most attributes. These can often be shared between different attributes.
        loadfunc_t *basic;

        // Special functions which utilize the _obX struct, used for stuff like arch/end/More
        loadfunc_special_t *special;
    };

} CommandEntry;

// this should be better in h file, but this needs also a definition of struct _obX there todo
extern int load_objectX(object_t *ob, _obX *obX);

// fix_after_load
// Originally done because the old loader evaluated attributes line-by-line during parsing.
// That logic failed whenever attributes cross-referenced each other and arrived in an unexpected order.
// We now run this post-processing step after all attributes have been read at the "end" tag.

/* TECHNICAL DEBT & BUGFIX:
 * The old loader automatically defaulted 'item_condition == 0' to 100 for all objects.
 *
 * Issues caused by this blanket override:
 * 1. Monster Stats: 'item_condition' is overloaded on monsters and spawners for dynamic
 *    stat variance (adjust_monster()). Overwriting 0 to 100 caused massive +/-100 stat rerolls.
 * 2. Relog / Mapswap Exploit: Broken items (condition 0) were restored to 100 condition
 *    whenever a player relogged or reloaded a map (apartments, instances, swapped maps).
 */

void fix_after_load(object_t * ob, struct _obX *obX)
{
    // validate ego definitions and convert legacy ego-named objects
    if (ob->egomode > 0 && !ob->egoname)
    {
        egoitem_old_to_new(ob);
    }

    // Missing op->name: fall back to linked archetype name (see parse_cmd "object")
    if (!ob->name)
    {
        if (ob->arch && ob->arch->name)
        {
            // LOG(llevInfo, "INFO: fix_after_load: no name, fix to %s\n", op->arch->name);
            SHSTR_FREE_AND_ADD_STRING(ob->name, ob->arch->name);
        }
        // else todo (catch no names during loading)
    }

    // merge_ob rule : A mergeable object must have FLAG_CAN_STACK and nrof > 0.
    if (QUERY_FLAG(ob, FLAG_CAN_STACK))
    {
        if (ob->nrof == 0) ob->nrof = 1;
    }

    // Object has inventory but is flagged FLAG_NO_INVENTORY?
    if (ob->inv && QUERY_FLAG(ob, FLAG_NO_INVENTORY))
    {
        LOG(llevInfo, "ERROR: fix_after_load(): Object %s with inventory flagged with FLAG_NO_INVENTORY\n", STRING_OBJ_NAME(ob));
        CLEAR_FLAG(ob, FLAG_NO_INVENTORY); // clear flag to maintain internal consistency
    }

    // Fast exit for monsters & spawners.
    // They overload item_condition and item_quality for dynamic stat scaling and must not be mutated here.
    if (ob->type == MONSTER || ob->type == SPAWN_POINT_MOB)
    {
        return;
    }

    if (QUERY_FLAG(ob, FLAG_SYS_OBJECT))
    {
        /* FIXME: All system objects should be unidentifiable but these are (and
         * must be) distinct flags.
         * -- Smacky 20200816 */
         // TODO: Rework identify logic to exclude system objects globally.
         // Checking every object on load and setting a flag is redundant when we could
         // simply check FLAG_SYS_OBJECT situationally where identification actually happens.
        SET_FLAG(ob, FLAG_UNIDENTIFIABLE);
        return; // System items ignore curse automation.
    }

    // Permanent curse flags applied on load
    if (QUERY_FLAG(ob, FLAG_PERM_CURSED))
    {
        SET_FLAG(ob, FLAG_CURSED);
    }

    if (QUERY_FLAG(ob, FLAG_PERM_DAMNED))
    {
        SET_FLAG(ob, FLAG_DAMNED);
    }

    // Artifacts derive missing base attributes from their underlying archetypes
    if (obX->parse_mode == PARSE_ARTIFACTS) return;

     /*
     * QUALITY & CONDITION AUTO-ADJUSTMENT RULES:
     * 1. Only auto-set item_quality during ARCHETYPE loading if material > 0 and material_real >= 0).
     * 2. Only auto-set item_condition to 100 during ARCHETYPE loading if item_quality > 0.
     *    This prevents non-equipment/decorative objects from cluttering condition memory space.
     */
     // TODO: We need to watch, if this autoadjust is also needed beside PARSE_ARCHETYPES.
     // But we can't do this when called with PARSE_ARTIFACTS, PARSE_PLAYER and PARSE_MAP.

    if (obX->parse_mode == PARSE_ARCHETYPES)
    {
        // Legacy workaround: ob->material_real == 0 was previously allowed in auto-adjust,
        // even though 0 usually means "undefined". The old code checked the 'material' bitmask instead.
        // See also treasure.c -> set_material_real.
        if (ob->material > 0 && ob->item_quality == 0 && ob->material_real >= 0)
        {
            ob->item_quality = material_real[ob->material_real].quality;
        }

        // Restricted legacy fallback to prevent the monster stat reroll and relog bugs:
        // 1. Excluded monsters, spawners, and system objects above.
        // 2. Triggers ONLY during archetype parsing.
        // 3. Triggers ONLY when item_quality > 0.
        // TODO: Remove this fallback once the item database is fully cleaned and 100-condition values are restored.
        if (ob->item_quality > 0 && ob->item_condition == 0)
        {
            LOG(llevInfo, "Object '%s' condition 0 -> 100\n", STRING_OBJ_NAME(ob));
            ob->item_condition = 100;
        }
    }
}

// these fixes are now all the fixes connected to !MAP_STATUS_STYLE
static void fix_after_load_special(object_t *ob, _obX *obX)
{
    // PARSE_ARCHETYPES is called with MAP_STATUS_STYLE and get his obX->object_load_flag = 1, when parsing "object"
    // with MAP_STATUS_STYLE it doesn't go in here
    // PARSE_ARTIFACTS would theoretically also end here, but it stops before because of fix = 1

    // looks like only PARSE_PLAYER, PARSE_MAP coming here, they have both no "object" cmd in
    // so they always switch to obX->object_load_flag == 0 logic
    // also funny we allow mainly only in PARSE_ARCHETYPES the "object" (in PARSE_ARTIFACTS we have object handled by outside parser)
    // so instead of if (obX->object_load_flag) we could say if (obX->PARSE_ARCHETYPES)
    // and then we can remove obX->object_load_flag
    // but lets wait for this change first, lets keep it first this old messy way
    // also the only mode with obX->object_load_flag == 1 never reaches here, because we parse PARSE_ARCHETYPES with MAP_STATUS_STYLE

    if (!(obX->mapflags & MAP_STATUS_STYLE))
    {
        /* if set, our old speed values comes from a valid source (arches?) outside. */
        if (obX->object_load_flag)
        {
            /* ok - ONLY change something when we
             * a.) don't have fix set speed_left in the loading
             * b.) we have negative speed
             */
            if (obX->old_sleft == ob->speed_left && ob->speed < 0.0f)
            {
                /* if we have now a negative speed - use default arch speed left for new random set */
                if (ob->speed < 0.0f)
                    ob->speed_left = ob->speed_left + (float)(RANDOM() % 90) / 100.0f;
            }
        }
        else /* arch load... perhaps a map */
        {
            /* only do this when we have not loaded a fix speed_left and speed is <0 */
            if (ob->speed < 0.0f && ob->speed_left == ob->arch->clone.speed_left)
                ob->speed_left = ob->speed_left + (float)(RANDOM() % 90) / 100.0f;
        }

        if (ob->speed)
            update_ob_speed(ob);

        if (object_initializers[ob->type] != NULL)
            object_initializers[ob->type](ob);

        if (ob->buffed && ob->inv)
        {
            buff_fix_stats(ob);
        }
    }
}

#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define LLVAL atoll(val) // same here
#define FVAL (float)atof(val) // and here

// convenience macro since all basic loader functions have the same signature
#define VAL_CHECK() \
    if (!val) \
    { \
        LOG(llevInfo, "Info: parse_cmd(): %c%s without val\n", (mod == '+' || mod == '%') ? mod : ' ', STRING_SAFE(field)); \
        return -1; \
    }

static int loadfunc_stat(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    int val_int = IVAL;

	if (mod == '%')
    {
        val_int = (int)(*((int *)((size_t)ob + offset1 + offset2)) * FVAL);
	}
	else if (mod == '+')
    {
        val_int += *((int *)((size_t)ob + offset1 + offset2));
	}

    memcpy((void *)((size_t)ob + offset1 + offset2), &val_int, size);

	return 0;
}

static int loadfunc_basic(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    int val_int = IVAL;

	if (mod == '%')
    {
        val_int = (int)(*((int *)((size_t)ob + offset1)) * FVAL);
	}
    else if (mod == '+')
    {
        val_int += *((int *)((size_t)ob + offset1));
    }

    memcpy((void *)((size_t)ob + offset1), &val_int, size);
	return 0;
}

static int loadfunc_deprecated(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	return 0;
}

static int loadfunc_damage_type(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    int val_int = IVAL;

	if (mod == '+')
	{
        val_int += *((int *)((size_t)ob + offset1 + offset2 * size));
	}

    memcpy((void *)((size_t)ob + offset1 + offset2 * size), &val_int, size);

	return 0;
}

static int loadfunc_flag(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	SET_OR_CLEAR_FLAG(ob, offset1, IVAL);
	return 0;
}

static int loadfunc_treasurelist(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	objectlink_t **tl = (objectlink_t **)((size_t)ob + offset1);

    VAL_CHECK();

	*tl = link_treasurelists((mod == '+') ? *tl : NULL, val, OBJLNK_FLAG_REF);
	return 0;
}

static int loadfunc_string(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	shstr_t **str = (shstr_t **)((size_t)ob + offset1);

    VAL_CHECK();

	SHSTR_FREE_AND_ADD_STRING(*str, val);
	return 0;

}

static int loadfunc_face(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    VAL_CHECK();

    New_Face **face = (New_Face **)((size_t)ob + offset1);
    // we really need register here?
    register int faceid = FindFace(val, 0);
    *face = &new_faces[faceid];

    if (!faceid)
    {
        LOG(llevMapbug, "MAPBUG: Object %s - can't find face %s.\n",
            ob->arch ? (ob->arch->name ? ob->arch->name : "<no arch name>") : "<no ->arch>", val);
    }

    return 0;
}

static int loadfunc_animation(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	uint16 *animation_id = (uint16 *)((size_t)ob + offset1);
    VAL_CHECK();

    *animation_id = VAL("NONE") ? 0 : find_animation(val);
    return 0;
}

/*************************************
 * Start of custom load functions
 * These are for fields which don't fit neatly into the above categories because
 * they require additional processing.
 *************************************/

static int loadfunc_speed(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
	if (mod == '%') {
		ob->speed += FVAL * ob->speed;
	}
	else if (mod == '+') {
		ob->speed += FVAL;
	}
	else {
		ob->speed = FVAL;
	}
	return 0;
}

static int loadfunc_connected(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    VAL_CHECK();

    add_button_links(ob, ob->map, val);
    return 0;
}

static int loadfunc_ego(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    if (ob->egomode == 0 && IVAL != 0)
    {
        ob->egomode = EGOITEM_MODE_UNBOUND;
    }

    return 0;
}

static int loadfunc_egoclan(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    if (IVAL != 0)
    {
        ob->egomode = EGOITEM_MODE_CLAN;
    }

    return 0;
}

static int loadfunc_egobound(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    if (ob->egomode <= 0 && IVAL != 0)
    {
        ob->egomode = EGOITEM_MODE_PLAYER;

        if (ob->name && !ob->egoname)
        {
            egoitem_old_to_new(ob);
        }
    }

    return 0;
}

static int loadfunc_item_level_art(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    /* artifact list token - NEVER USE IN REAL ARCHES OR MAPS */
    int ival_tmp = IVAL;
    /* when we have a artifact which has a min. use level of 10
     * but we give it a mithril armour of default use level 50,
     * we will create artifact mithril armour usable for level 10!
     * this command prevent it
     */
     // ! this is messy, using this also needs define item_level before item_level_art
    if (ival_tmp <= 0) // this is forcing the value!
    {
        ob->item_level = -ival_tmp;
    }
    else if (ival_tmp > ob->item_level)
    {
        ob->item_level = ival_tmp;
    }

    return 0;
}

static int loadfunc_masks(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    VAL_CHECK();

    ob->masks = load_mask_list(val);
    return 0;
}

static int loadfunc_other_arch(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    VAL_CHECK();

    ob->other_arch = find_archetype(val);
    return 0;
}

static int loadfunc_weapon_speed(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->weapon_speed = FVAL;
    ob->weapon_speed_left = 0; // doing this here is not best place
    return 0;
}

static int loadfunc_x(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->x = IVAL;
#ifdef POSITION_DEBUG
    ob->ox = ob->x;
#endif
    return 0;
}

static int loadfunc_y(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->y = IVAL;
#ifdef POSITION_DEBUG
    ob->oy = ob->y;
#endif
    return 0;
}

static int loadfunc_z(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
#ifdef USE_TILESTRETCHER
    ob->z = IVAL;
#ifdef POSITION_DEBUG
    ob->oz = ob->z;
#endif
#endif

    return 0;
}

static int loadfunc_direction(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->facing = ob->anim_last_facing = ob->direction = IVAL % 9;
    return 0;
}

static int loadfunc_mpart_id(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->quick_pos |= (((char)IVAL) << 4);
    return 0;
}

static int loadfunc_mpart_nr(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->quick_pos |= (char)IVAL;
    return 0;
}

static int loadfunc_nrof(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->nrof = LVAL;
    return 0;
}

static int loadfunc_speed_left(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->speed_left = FVAL;
    return 0;
}

static int loadfunc_value(object_t *ob, const char *val, char mod, size_t offset1, size_t offset2, size_t size, const char *field)
{
    ob->value = LLVAL;
    return 0;
}

/*************************************
 * Start of special load functions
 * These are used for specific meta-fields which use the _obX struct like arch, end, etc.
 *************************************/

static int loadfunc_arch(object_t *ob, _obX *obX, const char *val, const char *field)
{
    if (obX->parse_mode == PARSE_ARCHETYPES) // we catch this now
    {
        LOG(llevError, "ERROR: parse_cmd(): arch in archetypes not allowed.\n");
        return -1;
    }

    if (obX->parse_mode == PARSE_ARTIFACTS) // we catch this now
    {
        LOG(llevError, "ERROR: parse_cmd(): arch in artifacts not parsed by outside parser.\n");
        return -1;
    }

    // this is probably start of a new object, we need to put in ob->inv (inventory, buffed item, spawnpoint,...)
    if (ob->arch)
    {
        if (!val)
        {
            LOG(llevError, "ERROR: parse_cmd(): arch without name.\n");
            return -1;
        }

        // to go recursive we need a new object and a new obX environment
        object_t *tmp = NULL;
        tmp = get_object();

        if ((tmp->arch = find_archetype(val)))
        {
            copy_object_data(&tmp->arch->clone, tmp);
        }
        else
        {
            tmp = create_singularity(val); // we start with our fail save arch definition
        }

        struct _obX tmp_obX = { PARSE_INV_OBJECT, obX->sp, obX->fp, PARSE_SPECIAL_FIX, obX->mapflags, 0.0f, 0, NULL, 0 };
        // todo send 0.0f for non speed_left ???

        tmp->env = ob; // we do same like in maps.c and add this pointer before we insert, so object initializers find their parent

        // !after starting the recursion, we can't use cmd and val pointers any more
        // both pointers target the static line_buffer, we use for all recursion same
        if (load_objectX(tmp, &tmp_obX) == 1)
        {
            // to check at this place for FLAG_NO_INVENTORY is unlogic.
            // if someone defines this flag in parent object after the inventory object block,
            // then the inventory object would be inserted, before logic could react on FLAG_NO_INVENTORY!
            // this is reason we must do such checks at the "end" of the the parent object
            // see fix_after_load
            if (!loader_insert_ob_in_ob(tmp, ob))
            {
                // old loader has ignored this, and discard the object, without a message
                LOG(llevBug, "BUG: parse_cmd(): insert object %s in object %s failed.\n", STRING_SAFE(tmp->name), STRING_SAFE(ob->name));
            }
            else
            {
                // calc container->carrying and container->damage_round_tag (reduced weight)
                // but also ->carrying for non containers with inv pointer
                if (tmp->inv && !QUERY_FLAG(tmp, FLAG_SYS_OBJECT))
                    tmp->carrying = sum_weight(tmp); // damage_round_tag is adjusted inside sum_weight
            }
        }
        // update the outer string pointer if necessary
        if (obX->sp)
        {
            obX->sp = tmp_obX.sp;
        }
    }
    // archetype definition for the current object
    else
    {
        ob->arch = find_archetype(val);
        if (ob->arch)
            copy_object_data(&ob->arch->clone, ob);
        else
        {
            // we can't create singularity direct to ob pointer,
            // because create_singularity would create a new object, where old object would be lost in memory
            object_t *tmp;
            tmp = create_singularity(val);
            copy_object_data(tmp, ob); // copy_object_data re(initialize) ob before copying
        }
    }

    return 0;
}

static int loadfunc_amask(object_t *ob, _obX *obX, const char *val, const char *field)
{
    if (obX->parse_mode == PARSE_ARCHETYPES) // we catch this now
    {
        LOG(llevError, "ERROR: parse_cmd(): amask in archetypes not allowed.\n");
        return -1;
    }

    if (obX->parse_mode == PARSE_ARTIFACTS) // we catch this now
    {
        LOG(llevError, "ERROR: parse_cmd(): amask in artifacts not allowed.\n");
        return -1;
    }

    if (!val)
    {
        LOG(llevInfo, "INFO: parse_cmd(): amask without val.\n");
        return -1;
    }

    if (obX->amask_art)
    {
        LOG(llevMapbug, "MAPBUG: parse_cmd(): amask is already set, cancel %s %s.\n", field, val);
        return -1;
    }

    if (!(obX->amask_art = find_artifact(val)))
    {
        LOG(llevMapbug, "MAPBUG: parse_cmd(): amask->find_artifact(): unknown artifact %s.\n", val);
    }

    // todo is return -1; here not better
    return 0;
}

static int loadfunc_end(object_t *ob, _obX *obX, const char *val, const char *field)
{
    if (val)
    {
        LOG(llevInfo, "INFO: parse_cmd(): invalid chars behind end: %s\n", val);
    }

    // A full object has been successfully read in.
    // parsing extensionally amask should really be done only once and at the right place,
    // thinking of this like we parse more lines in our object, we do this now here before all the fixes
    if (obX->amask_art)
    {
        // we call with PARSE_NO_FIX here, we don't need redundant fix calls, when obX->amask_art triggers another "end"
        give_artifact_abilities_fix(ob, obX->amask_art, PARSE_NO_FIX);
    }

    // we do now all extensional adjustments after a full object load (reaching "end")
    // doing this here, means some additionally if checks, but leads to cleaner loader logic.
    if (obX->fix != PARSE_NO_FIX)
    {
        fix_after_load(ob, obX);
        if (obX->fix == PARSE_SPECIAL_FIX)
        {
            fix_after_load_special(ob, obX);
        }
    }
    return 1; // we have a valid "end"
}

static int loadfunc_More(object_t *ob, _obX *obX, const char *val, const char *field)
{
    if (val)
    {
        LOG(llevInfo, "INFO: parse_cmd: invalid chars behind more: %s\n", val);
    }

    if (obX->mpart)
    {
        LOG(llevError, "ERROR: parse_cmd: previous not finished more definition.\n");
        return -1;
    }

    obX->mpart = 1;
    return 0;
}

static int loadfunc_Object(object_t *ob, _obX *obX, const char *val, const char *field)
{
    if (obX->parse_mode != PARSE_ARCHETYPES) // we catch this now
    {
        LOG(llevError, "ERROR: parse_cmd(): Object in inside parsing only allowed in archetypes!\n");
        return -1;
    }

    // when parsing "artifacts" we have "Object" definitions without values, so this must be handled for sure outside in artifact loader
    if (!val)
    {
        LOG(llevError, "ERROR: parse_cmd(): Object lacks name\n");
        return -1;
    }

    // if we have ob->name we refuse to parse
    // this would lead only to trouble, because this could mean multiply "Object" commands, (double used or missing "end")
    // or a possible "name" command before our "object" command
    // theoretically this could also mean an object in an object, but our current design don't support this
    // for this we use "arch" command to load items in container items
    // old loader has not this check, if this leads to loader problems we must remove this additionally check
    if (ob->name)
    {
        LOG(llevError, "ERROR: parse_cmd(): Object is already named by %s, cancel %s %s\n", ob->name, field, val);
        return -1;
    }

    // to be compatible to old loader we must set the arch name here.
    // this means first object definition is used for arch name.
    // -> this happens, when we read in "archetypes", where "object" marks the start of the object block
    if (ob->arch != NULL)
    {
        SHSTR_FREE_AND_ADD_STRING(ob->arch->name, val);
    }

    // I removed setting ob->name
    // Setting ob->name here, allows to create objects without additionally "name" definitions.
    // I found a lot "object" and "name" definitions with same values in archetypes file
    // this was leading to a unnecessary redundant setting of ob->name
    // old logic also prevented the possibility to locate double "name" definitions
    // I change this to the following rule:
    // We don't set the name here and instead check for this in fix_after_load_always when we reached "end"
    // If we have no ob->name we copy ob->arch->name to ob->name, if this is possible
    // If this leads to compatible problems, we need undo this
    // SHSTR_FREE_AND_ADD_STRING(ob->name, val);

    obX->object_load_flag = 1; // this is only used to toggle the speed_fix to "fix_speed for object if necessary"
    return 0;
}

static int loadfunc_call(CommandEntry *cmd, _obX *obX, object_t *ob, const char *val)
{
    if (cmd->type == 0) // loadfunc_t
    {
        return cmd->basic(ob, val, cmd->name[0], cmd->offset1, cmd->offset2, cmd->size, cmd->name);
    }
    else // loadfunc_special_t
    {
		return cmd->special(ob, obX, val, cmd->name);
	}
}

#undef VAL
#undef IVAL
#undef LVAL
#undef LLVAL
#undef FVAL

// All of the below macros are used to define entries in the command array.
// Most of them use VarArgs to allow for an optional prefix string (such as "+" or "%")
// but can also be called without a prefix.

// Any member of object_t which has no special handling
#define LOADER_COMMAND_BASIC(_LABEL_, _TYPE_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, _LABEL_), 0, 0, sizeof(_TYPE_), loadfunc_basic }

// Any member of object_t which has no special handling, but the member name differs from the label
#define LOADER_COMMAND_BASIC_OVERRIDE(_LABEL_, _OV_, _TYPE_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, _OV_), 0, 0, sizeof(_TYPE_), loadfunc_basic }

// Members of living_t, other than the 7 attribute stats (str/dex/etc.)
#define LOADER_COMMAND_STAT(_LABEL_, _TYPE_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, stats), offsetof(living_t, _LABEL_), 0, sizeof(_TYPE_), loadfunc_stat }

// Attribute stats (str/dex/etc.), kept separate due to "int" being a reserved word in C
#define LOADER_COMMAND_STAT_OVERRIDE(_LABEL_, _OV_, _TYPE_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, stats), offsetof(living_t, _OV_), 0, sizeof(_TYPE_), loadfunc_stat }

// Uses SET_OR_CLEAR_FLAG to toggle; second argument
#define LOADER_COMMAND_FLAG(_LABEL_, _FLAG_) \
    { #_LABEL_, (_FLAG_), 0, 0, 0, loadfunc_flag }

// Damage type loading, used to load members of obj->resist[] or obj->attack[] and map to ATNR_*
#define LOADER_COMMAND_DAMAGE_TYPE(_LABEL_, _AD_, _DMG_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, _AD_), (_DMG_), 0, sizeof(((object_t *)0)->resist) / NROFATTACKS, loadfunc_damage_type }

// Calls special functions for creating or appending treasurelists
#define LOADER_COMMAND_TREASURELIST(_LABEL_, ...) \
    { #__VA_ARGS__#_LABEL_, offsetof(object_t, _LABEL_) , 0, 0, 0, loadfunc_treasurelist }

// Uses shstr_t macros to load strings
#define LOADER_COMMAND_STRING(_LABEL_) \
    { #_LABEL_, offsetof(object_t, _LABEL_), 0, 0, 0, loadfunc_string }

// Used for face, inv_face, possibly more in the future
#define LOADER_COMMAND_FACE(_LABEL_) \
    { #_LABEL_, offsetof(object_t, _LABEL_), 0, 0, 0, loadfunc_face }

// Used for animation, inv_animation, possibly more in the future
#define LOADER_COMMAND_ANIMATION(_LABEL_, _ANIM_) \
    { #_LABEL_, offsetof(object_t, _ANIM_), 0, 0, 0, loadfunc_animation }

// Custom command with own function, named command_ + _LABEL_
#define LOADER_COMMAND_CUSTOM(_LABEL_, ...) \
    { #__VA_ARGS__#_LABEL_, 0, 0, 0, 0, loadfunc_ ## _LABEL_ }

// Deprecated command which does nothing
#define LOADER_COMMAND_DONOTHING(_LABEL_, ...) \
    { #__VA_ARGS__#_LABEL_, 0, 0, 0, 0, loadfunc_deprecated }

#define LOADER_COMMAND_SPECIAL(_LABEL_) \
    { #_LABEL_, 0, 0, 1, .special = loadfunc_ ## _LABEL_ }

static CommandEntry commands[] =
{
    // stats
    LOADER_COMMAND_STAT(ac, sint16),
    LOADER_COMMAND_STAT(sp, sint16),
    LOADER_COMMAND_STAT(hp, sint32),
    LOADER_COMMAND_STAT(wc, sint16),
    LOADER_COMMAND_STAT(dam, sint32),
    LOADER_COMMAND_STAT(exp, sint32),
    LOADER_COMMAND_STAT(food, sint16),
    LOADER_COMMAND_STAT(grace, sint16),
    LOADER_COMMAND_STAT(maxhp, sint32),
    LOADER_COMMAND_STAT(maxsp, sint16),
    LOADER_COMMAND_STAT(maxgrace, sint16),

    // +stats
    LOADER_COMMAND_STAT(ac, sint16, +),
    LOADER_COMMAND_STAT(sp, sint16, +),
    LOADER_COMMAND_STAT(hp, sint32, +),
    LOADER_COMMAND_STAT(wc, sint16, +),
    LOADER_COMMAND_STAT(dam, sint32, +),
    LOADER_COMMAND_STAT(exp, sint32, +),
    LOADER_COMMAND_STAT(food, sint16, +),
    LOADER_COMMAND_STAT(grace, sint16, +),
    LOADER_COMMAND_STAT(maxhp, sint32, +),
    LOADER_COMMAND_STAT(maxsp, sint16, +),
    LOADER_COMMAND_STAT(maxgrace, sint16, +),

    // %stats
    LOADER_COMMAND_STAT(ac, sint16, %),
    LOADER_COMMAND_STAT(sp, sint16, %),
    LOADER_COMMAND_STAT(hp, sint32, %),
    LOADER_COMMAND_STAT(wc, sint16, %),
    LOADER_COMMAND_STAT(dam, sint32, %),
    LOADER_COMMAND_STAT(exp, sint32, %),
    LOADER_COMMAND_STAT(food, sint16, %),
    LOADER_COMMAND_STAT(grace, sint16, %),
    LOADER_COMMAND_STAT(maxhp, sint32, %),
    LOADER_COMMAND_STAT(maxsp, sint16, %),
    LOADER_COMMAND_STAT(maxgrace, sint16, %),

    // more stats
    LOADER_COMMAND_STAT_OVERRIDE(cha, Cha, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(con, Con, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(dex, Dex, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(int, Int, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(pow, Pow, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(str, Str, stat_t),
    LOADER_COMMAND_STAT_OVERRIDE(wis, Wis, stat_t),

    // +more stats
    LOADER_COMMAND_STAT_OVERRIDE(cha, Cha, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(con, Con, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(dex, Dex, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(int, Int, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(pow, Pow, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(str, Str, stat_t, +),
    LOADER_COMMAND_STAT_OVERRIDE(wis, Wis, stat_t, +),

    // %more stats
    LOADER_COMMAND_STAT_OVERRIDE(cha, Cha, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(con, Con, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(dex, Dex, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(int, Int, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(pow, Pow, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(str, Str, stat_t, %),
    LOADER_COMMAND_STAT_OVERRIDE(wis, Wis, stat_t, %),

    // basics
    LOADER_COMMAND_BASIC(anim_speed, uint8),
    LOADER_COMMAND_BASIC(block_movement, uint16),
    LOADER_COMMAND_BASIC(buffed, uint8),
    LOADER_COMMAND_BASIC(egomode, sint8),
    LOADER_COMMAND_BASIC(glow_radius, sint8),
    LOADER_COMMAND_BASIC(item_level, uint8),
    LOADER_COMMAND_BASIC(item_condition, uint8),
    LOADER_COMMAND_BASIC(item_race, uint8),
    LOADER_COMMAND_BASIC(item_skill, uint8),
    LOADER_COMMAND_BASIC(item_quality, uint8),
    LOADER_COMMAND_BASIC(layer, uint8),
    LOADER_COMMAND_BASIC(level, sint8),
    LOADER_COMMAND_BASIC(magic, sint8),
    LOADER_COMMAND_BASIC(material, uint16),
    LOADER_COMMAND_BASIC(max_buffs, sint8),
    LOADER_COMMAND_BASIC(material_real, sint16),
    LOADER_COMMAND_BASIC(path_denied, uint16),
    LOADER_COMMAND_BASIC(path_attuned, uint16),
    LOADER_COMMAND_BASIC(path_repelled, uint16),
    LOADER_COMMAND_BASIC(run_away, uint8),
    LOADER_COMMAND_BASIC(state, uint8),
    LOADER_COMMAND_BASIC(subtype, uint8),
    LOADER_COMMAND_BASIC(type, uint8),
    LOADER_COMMAND_BASIC(terrain_flag, uint16),
    LOADER_COMMAND_BASIC(terrain_type, uint16),
    LOADER_COMMAND_BASIC(weight, sint32),
    LOADER_COMMAND_BASIC(last_sp, sint16),
    LOADER_COMMAND_BASIC(last_eat, sint16),
    LOADER_COMMAND_BASIC(last_heal, sint16),
    LOADER_COMMAND_BASIC(last_grace, sint16),
    LOADER_COMMAND_BASIC(deflect_missile, sint8),
    LOADER_COMMAND_BASIC(deflect_castable, sint8),
    LOADER_COMMAND_BASIC(manashield_level, uint8),

    // +basics
    LOADER_COMMAND_BASIC(last_sp, sint16, +),
    LOADER_COMMAND_BASIC(last_eat, sint16, +),
    LOADER_COMMAND_BASIC(last_heal, sint16, +),
    LOADER_COMMAND_BASIC(last_grace, sint16, +),
    LOADER_COMMAND_BASIC(deflect_missile, sint8, +),
    LOADER_COMMAND_BASIC(deflect_castable, sint8, +),

    // %basics
    LOADER_COMMAND_BASIC(last_sp, sint16, %),
    LOADER_COMMAND_BASIC(last_eat, sint16, %),
    LOADER_COMMAND_BASIC(last_heal, sint16, %),
    LOADER_COMMAND_BASIC(last_grace, sint16, %),
    LOADER_COMMAND_BASIC(deflect_missile, sint8, %),
    LOADER_COMMAND_BASIC(deflect_castable, sint8, %),

    LOADER_COMMAND_BASIC_OVERRIDE(container, weight_limit, sint32),
    LOADER_COMMAND_BASIC_OVERRIDE(object_int1, enemy_count, tag_t),
    LOADER_COMMAND_BASIC_OVERRIDE(object_int3, owner_count, tag_t),

    // attacks
    LOADER_COMMAND_DAMAGE_TYPE(attack_slash, attack, ATNR_SLASH),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cleave, attack, ATNR_CLEAVE),
    LOADER_COMMAND_DAMAGE_TYPE(attack_pierce, attack, ATNR_PIERCE),
    LOADER_COMMAND_DAMAGE_TYPE(attack_impact, attack, ATNR_IMPACT),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cold, attack, ATNR_COLD),
    LOADER_COMMAND_DAMAGE_TYPE(attack_fire, attack, ATNR_FIRE),
    LOADER_COMMAND_DAMAGE_TYPE(attack_acid, attack, ATNR_ACID),
    LOADER_COMMAND_DAMAGE_TYPE(attack_poison, attack, ATNR_POISON),
    LOADER_COMMAND_DAMAGE_TYPE(attack_electricity, attack, ATNR_ELECTRICITY),
    LOADER_COMMAND_DAMAGE_TYPE(attack_fear, attack, ATNR_FEAR),
    LOADER_COMMAND_DAMAGE_TYPE(attack_slow, attack, ATNR_SLOW),
    LOADER_COMMAND_DAMAGE_TYPE(attack_chaos, attack, ATNR_CHAOS),
    LOADER_COMMAND_DAMAGE_TYPE(attack_death, attack, ATNR_DEATH),
    LOADER_COMMAND_DAMAGE_TYPE(attack_drain, attack, ATNR_DRAIN),
    LOADER_COMMAND_DAMAGE_TYPE(attack_light, attack, ATNR_LIGHT),
    LOADER_COMMAND_DAMAGE_TYPE(attack_snare, attack, ATNR_SNARE),
    LOADER_COMMAND_DAMAGE_TYPE(attack_sonic, attack, ATNR_SONIC),
    LOADER_COMMAND_DAMAGE_TYPE(attack_aether, attack, ATNR_AETHER),
    LOADER_COMMAND_DAMAGE_TYPE(attack_nether, attack, ATNR_NETHER),
    LOADER_COMMAND_DAMAGE_TYPE(attack_shadow, attack, ATNR_SHADOW),
    LOADER_COMMAND_DAMAGE_TYPE(attack_psionic, attack, ATNR_PSIONIC),
    LOADER_COMMAND_DAMAGE_TYPE(attack_godpower, attack, ATNR_GODPOWER),
    LOADER_COMMAND_DAMAGE_TYPE(attack_internal, attack, ATNR_INTERNAL),
    LOADER_COMMAND_DAMAGE_TYPE(attack_paralyze, attack, ATNR_PARALYZE),
    LOADER_COMMAND_DAMAGE_TYPE(attack_confusion, attack, ATNR_CONFUSION),
    LOADER_COMMAND_DAMAGE_TYPE(attack_depletion, attack, ATNR_DEPLETION),
    LOADER_COMMAND_DAMAGE_TYPE(attack_lifesteal, attack, ATNR_LIFESTEAL),
    LOADER_COMMAND_DAMAGE_TYPE(attack_corruption, attack, ATNR_CORRUPTION),
    LOADER_COMMAND_DAMAGE_TYPE(attack_channelling, attack, ATNR_CHANNELLING),
    LOADER_COMMAND_DAMAGE_TYPE(attack_weaponmagic, attack, ATNR_WEAPONMAGIC),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cancellation, attack, ATNR_CANCELLATION),
    LOADER_COMMAND_DAMAGE_TYPE(attack_countermagic, attack, ATNR_COUNTERMAGIC),

    // +attacks
    LOADER_COMMAND_DAMAGE_TYPE(attack_slash, attack, ATNR_SLASH, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cleave, attack, ATNR_CLEAVE, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_pierce, attack, ATNR_PIERCE, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_impact, attack, ATNR_IMPACT, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cold, attack, ATNR_COLD, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_fire, attack, ATNR_FIRE, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_acid, attack, ATNR_ACID, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_poison, attack, ATNR_POISON, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_electricity, attack, ATNR_ELECTRICITY, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_fear, attack, ATNR_FEAR, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_slow, attack, ATNR_SLOW, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_chaos, attack, ATNR_CHAOS, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_death, attack, ATNR_DEATH, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_drain, attack, ATNR_DRAIN, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_light, attack, ATNR_LIGHT, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_snare, attack, ATNR_SNARE, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_sonic, attack, ATNR_SONIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_aether, attack, ATNR_AETHER, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_nether, attack, ATNR_NETHER, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_shadow, attack, ATNR_SHADOW, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_psionic, attack, ATNR_PSIONIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_godpower, attack, ATNR_GODPOWER, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_internal, attack, ATNR_INTERNAL, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_paralyze, attack, ATNR_PARALYZE, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_confusion, attack, ATNR_CONFUSION, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_depletion, attack, ATNR_DEPLETION, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_lifesteal, attack, ATNR_LIFESTEAL, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_corruption, attack, ATNR_CORRUPTION, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_channelling, attack, ATNR_CHANNELLING, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_weaponmagic, attack, ATNR_WEAPONMAGIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_cancellation, attack, ATNR_CANCELLATION, +),
    LOADER_COMMAND_DAMAGE_TYPE(attack_countermagic, attack, ATNR_COUNTERMAGIC, +),

    // resists
    LOADER_COMMAND_DAMAGE_TYPE(resist_slash, resist, ATNR_SLASH),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cleave, resist, ATNR_CLEAVE),
    LOADER_COMMAND_DAMAGE_TYPE(resist_pierce, resist, ATNR_PIERCE),
    LOADER_COMMAND_DAMAGE_TYPE(resist_impact, resist, ATNR_IMPACT),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cold, resist, ATNR_COLD),
    LOADER_COMMAND_DAMAGE_TYPE(resist_fire, resist, ATNR_FIRE),
    LOADER_COMMAND_DAMAGE_TYPE(resist_acid, resist, ATNR_ACID),
    LOADER_COMMAND_DAMAGE_TYPE(resist_poison, resist, ATNR_POISON),
    LOADER_COMMAND_DAMAGE_TYPE(resist_electricity, resist, ATNR_ELECTRICITY),
    LOADER_COMMAND_DAMAGE_TYPE(resist_fear, resist, ATNR_FEAR),
    LOADER_COMMAND_DAMAGE_TYPE(resist_slow, resist, ATNR_SLOW),
    LOADER_COMMAND_DAMAGE_TYPE(resist_chaos, resist, ATNR_CHAOS),
    LOADER_COMMAND_DAMAGE_TYPE(resist_death, resist, ATNR_DEATH),
    LOADER_COMMAND_DAMAGE_TYPE(resist_drain, resist, ATNR_DRAIN),
    LOADER_COMMAND_DAMAGE_TYPE(resist_light, resist, ATNR_LIGHT),
    LOADER_COMMAND_DAMAGE_TYPE(resist_snare, resist, ATNR_SNARE),
    LOADER_COMMAND_DAMAGE_TYPE(resist_sonic, resist, ATNR_SONIC),
    LOADER_COMMAND_DAMAGE_TYPE(resist_aether, resist, ATNR_AETHER),
    LOADER_COMMAND_DAMAGE_TYPE(resist_nether, resist, ATNR_NETHER),
    LOADER_COMMAND_DAMAGE_TYPE(resist_shadow, resist, ATNR_SHADOW),
    LOADER_COMMAND_DAMAGE_TYPE(resist_psionic, resist, ATNR_PSIONIC),
    LOADER_COMMAND_DAMAGE_TYPE(resist_godpower, resist, ATNR_GODPOWER),
    LOADER_COMMAND_DAMAGE_TYPE(resist_internal, resist, ATNR_INTERNAL),
    LOADER_COMMAND_DAMAGE_TYPE(resist_paralyze, resist, ATNR_PARALYZE),
    LOADER_COMMAND_DAMAGE_TYPE(resist_confusion, resist, ATNR_CONFUSION),
    LOADER_COMMAND_DAMAGE_TYPE(resist_depletion, resist, ATNR_DEPLETION),
    LOADER_COMMAND_DAMAGE_TYPE(resist_lifesteal, resist, ATNR_LIFESTEAL),
    LOADER_COMMAND_DAMAGE_TYPE(resist_corruption, resist, ATNR_CORRUPTION),
    LOADER_COMMAND_DAMAGE_TYPE(resist_channelling, resist, ATNR_CHANNELLING),
    LOADER_COMMAND_DAMAGE_TYPE(resist_weaponmagic, resist, ATNR_WEAPONMAGIC),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cancellation, resist, ATNR_CANCELLATION),
    LOADER_COMMAND_DAMAGE_TYPE(resist_countermagic, resist, ATNR_COUNTERMAGIC),

    // + resists
    LOADER_COMMAND_DAMAGE_TYPE(resist_slash, resist, ATNR_SLASH, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cleave, resist, ATNR_CLEAVE, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_pierce, resist, ATNR_PIERCE, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_impact, resist, ATNR_IMPACT, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cold, resist, ATNR_COLD, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_fire, resist, ATNR_FIRE, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_acid, resist, ATNR_ACID, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_poison, resist, ATNR_POISON, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_electricity, resist, ATNR_ELECTRICITY, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_fear, resist, ATNR_FEAR, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_slow, resist, ATNR_SLOW, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_chaos, resist, ATNR_CHAOS, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_death, resist, ATNR_DEATH, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_drain, resist, ATNR_DRAIN, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_light, resist, ATNR_LIGHT, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_snare, resist, ATNR_SNARE, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_sonic, resist, ATNR_SONIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_aether, resist, ATNR_AETHER, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_nether, resist, ATNR_NETHER, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_shadow, resist, ATNR_SHADOW, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_psionic, resist, ATNR_PSIONIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_godpower, resist, ATNR_GODPOWER, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_internal, resist, ATNR_INTERNAL, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_paralyze, resist, ATNR_PARALYZE, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_confusion, resist, ATNR_CONFUSION, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_depletion, resist, ATNR_DEPLETION, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_lifesteal, resist, ATNR_LIFESTEAL, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_corruption, resist, ATNR_CORRUPTION, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_channelling, resist, ATNR_CHANNELLING, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_weaponmagic, resist, ATNR_WEAPONMAGIC, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_cancellation, resist, ATNR_CANCELLATION, +),
    LOADER_COMMAND_DAMAGE_TYPE(resist_countermagic, resist, ATNR_COUNTERMAGIC, +),

    // flags
    LOADER_COMMAND_FLAG(applied, FLAG_APPLIED),
    LOADER_COMMAND_FLAG(allowsview, FLAG_ALLOWSVIEW),
    LOADER_COMMAND_FLAG(alive, FLAG_SENTIENT),
    LOADER_COMMAND_FLAG(berserk, FLAG_BERSERK),
    LOADER_COMMAND_FLAG(blocksview, FLAG_BLOCKSVIEW),
    LOADER_COMMAND_FLAG(been_applied, FLAG_BEEN_APPLIED),
    LOADER_COMMAND_FLAG(corpse, FLAG_CORPSE),
    LOADER_COMMAND_FLAG(cursed, FLAG_CURSED),
    LOADER_COMMAND_FLAG(can_roll, FLAG_CAN_ROLL),
    LOADER_COMMAND_FLAG(changing, FLAG_CHANGING),
    LOADER_COMMAND_FLAG(confused, FLAG_CONFUSED),
    LOADER_COMMAND_FLAG(can_stack, FLAG_CAN_STACK),
    LOADER_COMMAND_FLAG(cursed_perm, FLAG_PERM_CURSED),
    LOADER_COMMAND_FLAG(can_use_ring, FLAG_USE_RING),
    LOADER_COMMAND_FLAG(can_open_door, FLAG_CAN_OPEN_DOOR),
    LOADER_COMMAND_FLAG(can_pass_thru, FLAG_CAN_PASS_THRU),
    LOADER_COMMAND_FLAG(corpse_forced, FLAG_CORPSE_FORCED),
    LOADER_COMMAND_FLAG(can_use_armour, FLAG_USE_ARMOUR),
    LOADER_COMMAND_FLAG(can_use_weapon, FLAG_USE_WEAPON),
    LOADER_COMMAND_FLAG(can_see_in_dark, FLAG_SEE_IN_DARK),
    LOADER_COMMAND_FLAG(can_reflect_missile, FLAG_REFL_MISSILE),
    LOADER_COMMAND_FLAG(can_reflect_castable, FLAG_REFL_CASTABLE),
    LOADER_COMMAND_FLAG(can_reflect_spell, FLAG_REFL_CASTABLE),
    LOADER_COMMAND_FLAG(damned, FLAG_DAMNED),
    LOADER_COMMAND_FLAG(damned_perm, FLAG_PERM_DAMNED),
    LOADER_COMMAND_FLAG(door_closed, FLAG_DOOR_CLOSED),
    LOADER_COMMAND_FLAG(egolock, FLAG_EGOLOCK),
    LOADER_COMMAND_FLAG(feared, FLAG_FEARED),
    LOADER_COMMAND_FLAG(flying, FLAG_FLYING),
    LOADER_COMMAND_FLAG(fly_on, FLAG_FLY_ON),
    LOADER_COMMAND_FLAG(fly_off, FLAG_FLY_OFF),
    LOADER_COMMAND_FLAG(friendly, FLAG_FRIENDLY),
    LOADER_COMMAND_FLAG(hitback, FLAG_HITBACK),
    LOADER_COMMAND_FLAG(has_ready_bow, FLAG_READY_BOW),
    LOADER_COMMAND_FLAG(has_ready_spell, FLAG_READY_SPELL),
    LOADER_COMMAND_FLAG(has_ready_weapon, FLAG_READY_WEAPON),
    LOADER_COMMAND_FLAG(identified, FLAG_IDENTIFIED),
    LOADER_COMMAND_FLAG(inv_locked, FLAG_INV_LOCKED),
    LOADER_COMMAND_FLAG(invulnerable, FLAG_INVULNERABLE),
    LOADER_COMMAND_FLAG(is_aged, FLAG_IS_AGED),
    LOADER_COMMAND_FLAG(is_dust, FLAG_DUST),
    LOADER_COMMAND_FLAG(is_evil, FLAG_IS_EVIL),
    LOADER_COMMAND_FLAG(is_good, FLAG_IS_GOOD),
    LOADER_COMMAND_FLAG(is_male, FLAG_IS_MALE),
    LOADER_COMMAND_FLAG(is_blind, FLAG_BLIND),
    LOADER_COMMAND_FLAG(is_hilly, FLAG_IS_HILLY),
    LOADER_COMMAND_FLAG(is_named, FLAG_IS_NAMED),
    LOADER_COMMAND_FLAG(is_female, FLAG_IS_FEMALE),
    LOADER_COMMAND_FLAG(is_missile, FLAG_IS_MISSILE),
    LOADER_COMMAND_FLAG(is_neutral, FLAG_IS_NEUTRAL),
    LOADER_COMMAND_FLAG(is_thrown, FLAG_IS_THROWN),
    LOADER_COMMAND_FLAG(is_traped, FLAG_IS_TRAPED),
    LOADER_COMMAND_FLAG(is_wooded, FLAG_IS_WOODED),
    LOADER_COMMAND_FLAG(is_magical, FLAG_IS_MAGICAL),
    LOADER_COMMAND_FLAG(is_used_up, FLAG_IS_USED_UP),
    LOADER_COMMAND_FLAG(is_animated, FLAG_ANIMATE),
    LOADER_COMMAND_FLAG(is_assassin, FLAG_IS_ASSASSINATION),
    LOADER_COMMAND_FLAG(is_cauldron, FLAG_IS_CAULDRON),
    LOADER_COMMAND_FLAG(is_donation, FLAG_DONATION_ITEM),
    LOADER_COMMAND_FLAG(is_ethereal, FLAG_IS_ETHEREAL),
    LOADER_COMMAND_FLAG(is_turnable, FLAG_IS_TURNABLE),
    LOADER_COMMAND_FLAG(is_invisible, FLAG_IS_INVISIBLE),
    LOADER_COMMAND_FLAG(known_cursed, FLAG_KNOWN_CURSED),
    LOADER_COMMAND_FLAG(known_magical, FLAG_KNOWN_MAGICAL),
    LOADER_COMMAND_FLAG(levitate, FLAG_LEVITATE),
    LOADER_COMMAND_FLAG(lifesave, FLAG_LIFESAVE),
    LOADER_COMMAND_FLAG(lifelinked, FLAG_LIFELINKED),
    LOADER_COMMAND_FLAG(make_ethereal, FLAG_MAKE_ETHEREAL),
    LOADER_COMMAND_FLAG(make_invisible, FLAG_MAKE_INVISIBLE),
    LOADER_COMMAND_FLAG(no_inv, FLAG_NO_INVENTORY),
    LOADER_COMMAND_FLAG(no_pass, FLAG_NO_PASS),
    LOADER_COMMAND_FLAG(no_pick, FLAG_NO_PICK),
    LOADER_COMMAND_FLAG(no_drop, FLAG_NO_DROP),
    LOADER_COMMAND_FLAG(no_save, FLAG_NO_SAVE),
    LOADER_COMMAND_FLAG(no_send, FLAG_NO_SEND),
    LOADER_COMMAND_FLAG(no_steal, FLAG_NO_STEAL),
    LOADER_COMMAND_FLAG(no_spells, FLAG_NO_SPELLS),
    LOADER_COMMAND_FLAG(no_attack, FLAG_NO_ATTACK),
    LOADER_COMMAND_FLAG(no_prayers, FLAG_NO_PRAYERS),
    LOADER_COMMAND_FLAG(no_teleport, FLAG_NO_TELEPORT),
    LOADER_COMMAND_FLAG(no_fix_player, FLAG_NO_FIX_PLAYER),
    LOADER_COMMAND_FLAG(one_hit, FLAG_ONE_HIT),
    LOADER_COMMAND_FLAG(one_drop, FLAG_ONE_DROP),
    LOADER_COMMAND_FLAG(only_attack, FLAG_ONLY_ATTACK),
    LOADER_COMMAND_FLAG(obscuresview, FLAG_OBSCURESVIEW),
    LOADER_COMMAND_FLAG(paralyzed, FLAG_PARALYZED),
    LOADER_COMMAND_FLAG(pass_thru, FLAG_PASS_THRU),
    LOADER_COMMAND_FLAG(proof_phy, FLAG_PROOF_PHYSICAL),
    LOADER_COMMAND_FLAG(proof_ele, FLAG_PROOF_ELEMENTAL),
    LOADER_COMMAND_FLAG(proof_mag, FLAG_PROOF_MAGICAL),
    LOADER_COMMAND_FLAG(proof_sph, FLAG_PROOF_SPHERICAL),
    LOADER_COMMAND_FLAG(player_only, FLAG_PLAYER_ONLY),
    LOADER_COMMAND_FLAG(pass_ethereal, FLAG_PASS_ETHEREAL),
    LOADER_COMMAND_FLAG(quest_item, FLAG_QUEST_ITEM),
    LOADER_COMMAND_FLAG(reg_f, FLAG_FIGHT_HPREG),
    LOADER_COMMAND_FLAG(rooted, FLAG_ROOTED),
    LOADER_COMMAND_FLAG(reflecting, FLAG_REFLECTING),
    LOADER_COMMAND_FLAG(random_move, FLAG_RANDOM_MOVE),
    LOADER_COMMAND_FLAG(remove_on_jump, FLAG_REMOVE_ON_JUMP),
    LOADER_COMMAND_FLAG(sleep, FLAG_SLEEP),
    LOADER_COMMAND_FLAG(slowed, FLAG_SLOWED),
    LOADER_COMMAND_FLAG(scared, FLAG_SCARED),
    LOADER_COMMAND_FLAG(stealth, FLAG_STEALTH),
    LOADER_COMMAND_FLAG(sentient, FLAG_SENTIENT),
    LOADER_COMMAND_FLAG(splitting, FLAG_SPLITTING),
    LOADER_COMMAND_FLAG(stand_still, FLAG_STAND_STILL),
    LOADER_COMMAND_FLAG(sys_object, FLAG_SYS_OBJECT),
    LOADER_COMMAND_FLAG(surrendered, FLAG_SURRENDERED),
    LOADER_COMMAND_FLAG(see_anywhere, FLAG_SEE_ANYWHERE),
    LOADER_COMMAND_FLAG(see_invisible, FLAG_SEE_INVISIBLE),
    LOADER_COMMAND_FLAG(tear_down, FLAG_TEAR_DOWN),
    LOADER_COMMAND_FLAG(undead, FLAG_UNDEAD),
    LOADER_COMMAND_FLAG(unpaid, FLAG_UNPAID),
    LOADER_COMMAND_FLAG(unaggressive, FLAG_UNAGGRESSIVE),
    LOADER_COMMAND_FLAG(use_dmg_info, FLAG_USE_DMG_INFO),
    LOADER_COMMAND_FLAG(unidentifiable, FLAG_UNIDENTIFIABLE),
    LOADER_COMMAND_FLAG(walk_on, FLAG_WALK_ON),
    LOADER_COMMAND_FLAG(walk_off, FLAG_WALK_OFF),
    LOADER_COMMAND_FLAG(was_reflected, FLAG_WAS_REFLECTED),
    LOADER_COMMAND_FLAG(xrays, FLAG_XRAYS),

    // faces
    LOADER_COMMAND_FACE(face),
    LOADER_COMMAND_FACE(inv_face),

    // animations
    LOADER_COMMAND_ANIMATION(animation, animation_id),
    LOADER_COMMAND_ANIMATION(inv_animation, inv_animation_id),

    // strings
    LOADER_COMMAND_STRING(name),
    LOADER_COMMAND_STRING(race),
    LOADER_COMMAND_STRING(egoname),
    LOADER_COMMAND_STRING(slaying),
    LOADER_COMMAND_STRING(title),

    // objlinks
    LOADER_COMMAND_TREASURELIST(randomitems),
    LOADER_COMMAND_TREASURELIST(abilities),

    // dead attributes
    LOADER_COMMAND_DONOTHING(editor_folder),
    LOADER_COMMAND_DONOTHING(object_int2),
    LOADER_COMMAND_DONOTHING(thac0),
    LOADER_COMMAND_DONOTHING(thacm),

    // custom loader functions
    LOADER_COMMAND_CUSTOM(connected),
    LOADER_COMMAND_CUSTOM(direction),
    LOADER_COMMAND_CUSTOM(ego),
    LOADER_COMMAND_CUSTOM(egoclan),
    LOADER_COMMAND_CUSTOM(egobound),
    LOADER_COMMAND_CUSTOM(item_level_art),
    LOADER_COMMAND_CUSTOM(masks),
    LOADER_COMMAND_CUSTOM(mpart_id),
    LOADER_COMMAND_CUSTOM(mpart_nr),
    LOADER_COMMAND_CUSTOM(nrof),
    LOADER_COMMAND_CUSTOM(other_arch),
    LOADER_COMMAND_CUSTOM(speed_left),
    LOADER_COMMAND_CUSTOM(value),
    LOADER_COMMAND_CUSTOM(weapon_speed),
    LOADER_COMMAND_CUSTOM(x),
    LOADER_COMMAND_CUSTOM(y),
    LOADER_COMMAND_CUSTOM(z),

    LOADER_COMMAND_CUSTOM(speed),
    LOADER_COMMAND_CUSTOM(speed, +),
    LOADER_COMMAND_CUSTOM(speed, %),

    // special meta-loaders
    LOADER_COMMAND_SPECIAL(arch),
    LOADER_COMMAND_SPECIAL(amask),
	LOADER_COMMAND_SPECIAL(More),
	LOADER_COMMAND_SPECIAL(Object),
    LOADER_COMMAND_SPECIAL(end),
};

/* Returns a pointer to a static string which contains all variables
 * which are different in the two given objects.  op is the what object
 * the different values will be taken from.  This function is
 * typically used to dump objects (op2=empty object), or to save objects
 * (op2 is the objects original archetype) */

 // This is unsafe, but if our buffer is big enough we can keep this.
 // Mainly books have highest impact here.
 // I reduced this logic to use only one buffer and use all places inside this function sprintf to write.
 // I use the return value from sprintf to adjust pos pointer to end of buffer for next write.
 // %d or %i for signed integer, %u for unsigned
 // uint8, uint16 we could also use %d or %i, because we have high enough range to not produce type over/underflows when saving
 // sint64, uint64 we need special handling for different os, see below
char *get_ob_diff(const object_t * op, const object_t * op2)
{
    static char buf[HUGE_BUF * 7]; // our buffer
    char *pos; // position to write next text in buffer
    int val; // how many chars sprintf has written (-1 error, we ignore here)
    int tmp;

    buf[0] = '\0';
    pos = buf;
    if (op->egoname && op->egoname != op2->egoname)
    {
        val = sprintf(pos, "egoname %s\n", op->egoname);
        if (val > 0) pos += val;
    }
    if (op->name && op->name != op2->name)
    {
        val = sprintf(pos, "name %s\n", op->name);
        if (val > 0) pos += val;
    }
    if (op->title && op->name != op2->title)
    {
        val = sprintf(pos, "title %s\n", op->title);
        if (val > 0) pos += val;
    }
    if (op->race && op->race != op2->race)
    {
        val = sprintf(pos, "race %s\n", op->race);
        if (val > 0) pos += val;
    }
    if (op->slaying && op->slaying != op2->slaying)
    {
        val = sprintf(pos, "slaying %s\n", op->slaying);
        if (val > 0) pos += val;
    }
    if (op->msg && op->msg != op2->msg)
    {
        // bug in loader added mistakenly additionally endlines before the messages. filter this out
        char *tmp; tmp = (char *)op->msg; // op->msg is const, type cast removes compiler warnings
        while (*tmp == '\n') tmp++;
        val = sprintf(pos, "msg\n%s", tmp); // <- op->msg

        if (val > 0) pos += val;
        val = sprintf(pos, "%sendmsg\n", (pos[-1] == '\n') ? "" : "\n"); // Mantis bug #000050 - Ensure there's a newline before endmsg
        if (val > 0) pos += val;
    }
    if (op->other_arch && op->other_arch->name && op->other_arch != op2->other_arch)
    {
        val = sprintf(pos, "other_arch %s\n", op->other_arch->name);
        if (val > 0) pos += val;
    }
    if (op->face != op2->face)
    {
        val = sprintf(pos, "face %s\n", op->face->name);
        if (val > 0) pos += val;
    }
    if (op->inv_face != op2->inv_face)
    {
        val = sprintf(pos, "inv_face %s\n", op->inv_face->name);
        if (val > 0) pos += val;
    }
    if (op->animation_id != op2->animation_id)
    {
        if (op->animation_id)
            val = sprintf(pos, "animation %s\n", animations[GET_ANIM_ID(op)].name);
        else
            val = sprintf(pos, "animation NONE\n");
        if (val > 0) pos += val;
    }
    if (op->inv_animation_id != op2->inv_animation_id)
    {
        if (op->inv_animation_id)
            val = sprintf(pos, "inv_animation %s\n", animations[GET_INV_ANIM_ID(op)].name);
        else
            val = sprintf(pos, "inv_animation NONE\n");
        if (val > 0) pos += val;
    }
    if (op->stats.Str != op2->stats.Str)
    {
        val = sprintf(pos, "str %d\n", op->stats.Str); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Dex != op2->stats.Dex)
    {
        val = sprintf(pos, "dex %d\n", op->stats.Dex); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Con != op2->stats.Con)
    {
        val = sprintf(pos, "con %d\n", op->stats.Con); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Wis != op2->stats.Wis)
    {
        val = sprintf(pos, "wis %d\n", op->stats.Wis); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Pow != op2->stats.Pow)
    {
        val = sprintf(pos, "pow %d\n", op->stats.Pow); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Cha != op2->stats.Cha)
    {
        val = sprintf(pos, "cha %d\n", op->stats.Cha); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.Int != op2->stats.Int)
    {
        val = sprintf(pos, "int %d\n", op->stats.Int); // sint8
        if (val > 0) pos += val;
    }
    if (op->stats.hp != op2->stats.hp)
    {
        val = sprintf(pos, "hp %d\n", op->stats.hp); // sint32
        if (val > 0) pos += val;
    }
    if (op->stats.maxhp != op2->stats.maxhp)
    {
        val = sprintf(pos, "maxhp %d\n", op->stats.maxhp); // sint32
        if (val > 0) pos += val;
    }
    if (op->stats.sp != op2->stats.sp)
    {
        val = sprintf(pos, "sp %d\n", op->stats.sp); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.maxsp != op2->stats.maxsp)
    {
        val = sprintf(pos, "maxsp %d\n", op->stats.maxsp); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.grace != op2->stats.grace)
    {
        val = sprintf(pos, "grace %d\n", op->stats.grace); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.maxgrace != op2->stats.maxgrace)
    {
        val = sprintf(pos, "maxgrace %d\n", op->stats.maxgrace); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.exp != op2->stats.exp)
    {
        val = sprintf(pos, "exp %d\n", op->stats.exp);  // sint32
        if (val > 0) pos += val;
    }
    if (op->stats.food != op2->stats.food)
    {
        val = sprintf(pos, "food %d\n", op->stats.food); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.dam != op2->stats.dam)
    {
        val = sprintf(pos, "dam %d\n", op->stats.dam); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.wc != op2->stats.wc)
    {
        val = sprintf(pos, "wc %d\n", op->stats.wc); // sint16
        if (val > 0) pos += val;
    }
    if (op->stats.ac != op2->stats.ac)
    {
        val = sprintf(pos, "ac %d\n", op->stats.ac); // sint16
        if (val > 0) pos += val;
    }
    if (op->x != op2->x)
    {
        val = sprintf(pos, "x %d\n", op->x); // sint16
        if (val > 0) pos += val;
    }
    if (op->y != op2->y)
    {
        val = sprintf(pos, "y %d\n", op->y); // sint16
        if (val > 0) pos += val;
    }

#ifdef USE_TILESTRETCHER
    if (op->z != op2->z)
    {
        val = sprintf(pos, "z %d\n", op->z); // sint16
        if (val > 0) pos += val;
    }
#endif

    if (op->speed != op2->speed)
    {
        val = sprintf(pos, "speed %f\n", op->speed);
        if (val > 0) pos += val;
    }
    if (op->speed_left != op2->speed_left || op->speed_left) // is this correct here using or?
    {
        val = sprintf(pos, "speed_left %f\n", op->speed_left);
        if (val > 0) pos += val;
    }
    if (op->material_real != op2->material_real) // sint16
    {
        val = sprintf(pos, "material_real %d\n", op->material_real);
        if (val > 0) pos += val;
    }
    if (op->subtype != op2->subtype)
    {
        val = sprintf(pos, "subtype %d\n", op->subtype); // uint8
        if (val > 0) pos += val;
    }
    if (op->terrain_flag != op2->terrain_flag)
    {
        val = sprintf(pos, "terrain_flag %d\n", op->terrain_flag); // uint16
        if (val > 0) pos += val;
    }
    if (op->terrain_type != op2->terrain_type)
    {
        val = sprintf(pos, "terrain_type %d\n", op->terrain_type); // uint16
        if (val > 0) pos += val;
    }
    if (op->block_movement != op2->block_movement)
    {
        val = sprintf(pos, "block_movement %d\n", op->block_movement); // uint16
        if (val > 0) pos += val;
    }
    if (op->item_quality != op2->item_quality)
    {
        val = sprintf(pos, "item_quality %d\n", op->item_quality); // uint8
        if (val > 0) pos += val;
    }
    if (op->item_condition != op2->item_condition)
    {
        val = sprintf(pos, "item_condition %d\n", op->item_condition); // uint8
        if (val > 0) pos += val;
    }
    if (op->item_race != op2->item_race)
    {
        val = sprintf(pos, "item_race %d\n", op->item_race); // uint8
        if (val > 0) pos += val;
    }
    if (op->item_skill != op2->item_skill)
    {
        val = sprintf(pos, "item_skill %d\n", op->item_skill); // uint8
        if (val > 0) pos += val;
    }
    if (op->item_level != op2->item_level)
    {
        val = sprintf(pos, "item_level %d\n", op->item_level); // uint8
        if (val > 0) pos += val;
    }
    if (op->weapon_speed != op2->weapon_speed)
    {
        val = sprintf(pos, "weapon_speed %f\n", op->weapon_speed);
        if (val > 0) pos += val;
    }
    if (op->enemy_count != op2->enemy_count)
    {
        val = sprintf(pos, "object_int1 %d\n", op->enemy_count); // tag_t
        if (val > 0) pos += val;
    }
    if (op->value != op2->value)
    {
#ifdef WIN32
        val = sprintf(pos, "value %I64d\n", op->value); // sint64
#else // LINUX and others
#if SIZEOF_LONG == 8
        val = sprintf(pos, "value %ld\n", op->value); // sint64
#else
        val = sprintf(pos, "value %lld\n", op->value); // sint64
#endif
#endif
        if (val > 0) pos += val;
    }

    if (op->owner_count != op2->owner_count)
    {
        val = sprintf(pos, "object_int3 %d\n", op->owner_count); // tag_t
        if (val > 0) pos += val;
    }

    if (op->max_buffs != op2->max_buffs)
    {
        val = sprintf(pos, "max_buffs %d\n", op->max_buffs); // sint8
        if (val > 0) pos += val;
    }

    if (op->manashield_level != op2->manashield_level)
    {
        val = sprintf(pos, "manashield %d\n", op->manashield_level); // uint8
        if (val > 0) pos += val;
    }

    if (op->buffed != op2->buffed)
    {
        val = sprintf(pos, "buffed %d\n", op->buffed); // uint8
        if (val > 0) pos += val;
    }
    if (op->nrof != op2->nrof)
    {
        val = sprintf(pos, "nrof %u\n", op->nrof); // uint32 // !we need %u here
        if (val > 0) pos += val;
    }
    if (op->level != op2->level)
    {
        val = sprintf(pos, "level %d\n", op->level); // sint8
        if (val > 0) pos += val;
    }
    if (op->direction != op2->direction)
    {
        val = sprintf(pos, "direction %d\n", op->direction); // sint8
        if (val > 0) pos += val;
    }
    if (op->type != op2->type)
    {
        val = sprintf(pos, "type %d\n", op->type); // uint8
        if (val > 0) pos += val;
    }

    for (tmp = 0; tmp < NROFATTACKS; tmp++)
    {
        if (op->resist[tmp] != op2->resist[tmp])
        {
            val = sprintf(pos, "resist_%s %d\n", attack_name[tmp].name, op->resist[tmp]);  // sint8
            if (val > 0) pos += val;
        }
    }
    for (tmp = 0; tmp < NROFATTACKS; tmp++)
    {
        if (op->attack[tmp] != op2->attack[tmp])
        {
            val = sprintf(pos, "attack_%s %d\n", attack_name[tmp].name, op->attack[tmp]); // sint8
            if (val > 0) pos += val;
        }
    }

    if (op->egomode != op2->egomode)
    {
        val = sprintf(pos, "egomode %d\n", op->egomode); // sint8
        if (val > 0) pos += val;
    }
    if (op->layer != op2->layer)
    {
        val = sprintf(pos, "layer %d\n", op->layer); // uint8
        if (val > 0) pos += val;
    }
    if (op->path_attuned != op2->path_attuned)
    {
        val = sprintf(pos, "path_attuned %d\n", op->path_attuned); // uint16
        if (val > 0) pos += val;
    }
    if (op->path_repelled != op2->path_repelled)
    {
        val = sprintf(pos, "path_repelled %d\n", op->path_repelled); // uint16
        if (val > 0) pos += val;
    }
    if (op->path_denied != op2->path_denied)
    {
        val = sprintf(pos, "path_denied %d\n", op->path_denied); // uint16
        if (val > 0) pos += val;
    }
    if (op->material != op2->material)
    {
        val = sprintf(pos, "material %d\n", op->material); // uint16
        if (val > 0) pos += val;
    }
    if (op->weight != op2->weight)
    {
        val = sprintf(pos, "weight %d\n", op->weight); // sint32
        if (val > 0) pos += val;
    }
    if (op->state != op2->state)
    {
        val = sprintf(pos, "state %d\n", op->state); // uint8
        if (val > 0) pos += val;
    }
    if (op->magic != op2->magic)
    {
        val = sprintf(pos, "magic %d\n", op->magic); // sint8
        if (val > 0) pos += val;
    }
    if (op->last_heal != op2->last_heal)
    {
        val = sprintf(pos, "last_heal %d\n", op->last_heal); // sint16
        if (val > 0) pos += val;
    }
    if (op->last_sp != op2->last_sp)
    {
        val = sprintf(pos, "last_sp %d\n", op->last_sp); // sint16
        if (val > 0) pos += val;
    }
    if (op->last_grace != op2->last_grace)
    {
        val = sprintf(pos, "last_grace %d\n", op->last_grace); // sint16
        if (val > 0) pos += val;
    }
    if (op->last_eat != op2->last_eat)
    {
        val = sprintf(pos, "last_eat %d\n", op->last_eat); // sint16
        if (val > 0) pos += val;
    }
    if (op->deflect_castable != op2->deflect_castable)
    {
        val = sprintf(pos, "deflect_castable %d\n", op->deflect_castable); // sint8
        if (val > 0) pos += val;
    }
    if (op->deflect_missile != op2->deflect_missile)
    {
        val = sprintf(pos, "deflect_missile %d\n", op->deflect_missile); // sint8
        if (val > 0) pos += val;
    }

    if (QUERY_FLAG(op, FLAG_IS_LINKED) && op->map)
    {
        // Generate comma separated list of links
        objectlink_t *obp;
        objectlink_t *ol;
        int foundone = 0;

        val = sprintf(pos, "connected ");
        if (val > 0) pos += val;
        for (obp = op->map->buttons; obp; obp = obp->next)
        {
            for (ol = obp->objlink.link; ol; ol = ol->next)
            {
                if (ol->objlink.ob == op && ol->id == op->count)
                {
#ifdef WIN32
                    val = sprintf(pos, "%s%I64d", foundone ? "," : "", obp->value); // sint64
#else // LINUX and others
#if SIZEOF_LONG == 8
                    val = sprintf(pos, "%s%ld", foundone ? "," : "", obp->value); // sint64
#else
                    val = sprintf(pos, "%s%lld", foundone ? "," : "", obp->value); // sint64
#endif
#endif
                    if (val > 0) pos += val;
                    foundone = 1;
                }
            }
        }
        val = sprintf(pos, "\n");
        if (val > 0) pos += val;
    }
    if (op->glow_radius != op2->glow_radius)
    {
        val = sprintf(pos, "glow_radius %d\n", op->glow_radius); // sint8
        if (val > 0) pos += val;
    }
    if (op->randomitems != op2->randomitems)
    {
        val = sprintf(pos, "randomitems ");
        if (val > 0) pos += val;
        append_treasure_string(op->randomitems, pos);
        // we don't get a return from append_treasure_string, so we must re adjust pos by count length of buf
        pos = buf + strlen(buf);
        val = sprintf(pos, "\n");
        if (val > 0) pos += val;
    }

    if (op->abilities != op2->abilities)
    {
        val = sprintf(pos, "abilities ");
        if (val > 0) pos += val;
        append_treasure_string(op->abilities, pos);
        // we don't get a return from append_treasure_string, so we must re adjust pos by count length of buf
        pos = buf + strlen(buf);
        val = sprintf(pos, "\n");
        if (val > 0) pos += val;
    }

    if (op->masks != op2->masks)
    {
        val = sprintf(pos, "masks ");
        if (val > 0) pos += val;

        if (!op->masks) // special case: masks was set to null by "none"
        {
            val = sprintf(pos, "none\n");
            if (val > 0) pos += val;
        }
        else // we have different lists - generate the "list1;list2;list3" string
        {
            objectlink_t *ol = op->masks;

            val = sprintf(pos, "%s", ol->objlink.art->name);
            if (val > 0) pos += val;

            ol = ol->next;
            for (; ol; ol = ol->next)
            {
                val = sprintf(pos, ";%s", ol->objlink.art->name);
                if (val > 0) pos += val;
            }
            val = sprintf(pos, "\n");
            if (val > 0) pos += val;
        }
    }

    if (op->run_away != op2->run_away)
    {
        val = sprintf(pos, "run_away %d\n", op->run_away); // uint8
        if (val > 0) pos += val;
    }
    if (op->weight_limit != op2->weight_limit)
    {
        val = sprintf(pos, "container %d\n", op->weight_limit); // sint32
        if (val > 0) pos += val;
    }
    if (op->anim_speed != op2->anim_speed)
    {
        val = sprintf(pos, "anim_speed %d\n", op->anim_speed); // uint8
        if (val > 0) pos += val;
    }

    for (tmp = 0; tmp <= NUM_FLAGS; tmp++)
    {
        if (flag_names[tmp] && (QUERY_FLAG(op, tmp) != QUERY_FLAG(op2, tmp)))
        {
            if (QUERY_FLAG(op, tmp))
            {
                val = sprintf(pos, "%s 1\n", flag_names[tmp]);
            }
            else
            {
                val = sprintf(pos, "%s 0\n", flag_names[tmp]);
            }
            if (val > 0) pos += val;
        }
    }

    if (buf[0] == '\0') return NULL;
    return buf;
}

/* Dumps all variables in an object to a file.
 * If bit 0 of flag is set, unpaid objects will be saved.  As of now,
 * the only place this is not set is when saving the player.
 * If bit 1 of flag is set, don't remove the object after save.  As of now,
 * all of the callers are setting this. */
void save_object(FILE * fp, object_t * op, int flag)
{
    archetype_t *at;
    char *cp;

    /* Even if the object does have an owner, it would seem that we should
     * still save it.
     */
     /*if(op->owner!=NULL || fp == NULL) this will wreck item we throw - they get player as owner*/

     /* If it is unpaid and we don't want to save those, just return. */
    if (!fp ||
        QUERY_FLAG(op, FLAG_NO_SAVE) ||
        (!(flag & 1) &&
            (QUERY_FLAG(op, FLAG_UNPAID))))
    {
        return;
    }

    buff_set_original_stats(op);

    if (!(at = op->arch))
    {
        at = archetype_global._empty_archetype;
    }

    fprintf(fp, "arch %s\n", at->name);

    if ((cp = get_ob_diff(op, &at->clone)))
    {
        fputs(cp, fp); // really should do some status checking on this
    }

    if (op->inv && !QUERY_FLAG(op, FLAG_NO_INVENTORY))
    {
        object_t *this, *next;

        // saving in containers in maps, we need to save objects from end to start, to be consistent to map editor
        // if we don't do this, we twist map container content each time we load (ticket 149)
        // players have also op->map and op->inv pointer, but we don't want to twist player inventory so we check for player type.
        if (op->map && op->type != PLAYER)
        {
            // we have no pointer to end of list, so find last item first
            this = op->inv;
            while (this->below) this = this->below;

            while (this) // and loop from here back to start
            {
                next = this->above; // we remember this->above pointer, so save_object can delete this, if flag wants this
                save_object(fp, this, flag);
                this = next;
            }
        }
        else
        {
            this = op->inv;
            while (this)
            {
                next = this->below; // we remember this->below pointer, so save_object can delete this, if flag wants this
                save_object(fp, this, flag);
                this = next;
            }
        }
    }

    /* Save a player's pets */
    if (op->type == PLAYER)
    {
        save_all_pets(fp, op, flag);
    }

    if (!(flag & 2))
    {
        remove_ob(op);
    }
    else
    {
        if (op->buffed && op->inv)
        {
            buff_fix_stats(op);
        }
    }

    fprintf(fp, "end\n");
}

// --- new loader ---

#define TYPE_TERMINATOR 0
#define TYPE_FAST_CMP   1
#define TYPE_JUMP_TABLE 2

// jump table/node
typedef struct
{
    char key_char;                   // char to check in this node
    unsigned char next_type;         // jump type
    union {
        int next_offset;             // pointer to next subtable for TYPE_JUMP_TABLE
        struct {
            CommandEntry *loader;
            const char *rest_string; // pointer to rest string for TYPE_FAST_CMP
        } fast_cmp_data;
    } data;
    int next_entry_offset;           // pointer to next node on same level
} BrainTableEntry;

// proto definition
int generate_table(CommandEntry *cmds, int start_idx, int end_idx, int current_char_pos, BrainTableEntry *table, int *offset);

// helper function to process a single block of commands
// return 1(true) for ok and 0(false) for error
// helper function has no extensional sanity parameter checks
// #define PROCESS_BLOCK_DEBUG
int process_block(CommandEntry *cmds, char last_char, int block_start, int block_end, int current_char_pos, BrainTableEntry *table, int *offset)
{
    int current_entry_offset = *offset;
    (*offset)++; // increment global offset
#ifdef PROCESS_BLOCK_DEBUG
    LOG(llevInfo, "%c[%d]", last_char, current_char_pos);
#endif
    if (block_end - block_start == 1) // only one entry in this block
    {
        if (cmds[block_start].name[current_char_pos] == '\0') // TYPE_TERMINATOR
        {
#ifdef PROCESS_BLOCK_DEBUG
            LOG(llevInfo, "(0)");
#endif
            table[current_entry_offset].key_char = last_char;
            table[current_entry_offset].next_type = TYPE_TERMINATOR;
            table[current_entry_offset].data.fast_cmp_data.loader = &cmds[block_start];
            table[current_entry_offset].data.fast_cmp_data.rest_string = NULL;
        }
        else // TYPE_FAST_CMP
        {
#ifdef PROCESS_BLOCK_DEBUG
            LOG(llevInfo, "(1%s)", cmds[block_start].name + (current_char_pos)); //pos+1
#endif
            table[current_entry_offset].key_char = last_char;
            table[current_entry_offset].next_type = TYPE_FAST_CMP;
            table[current_entry_offset].data.fast_cmp_data.loader = &cmds[block_start];
            table[current_entry_offset].data.fast_cmp_data.rest_string = &cmds[block_start].name[current_char_pos + 1];
        }
    }
    else // TYPE_JUMP_TABLE
    {
#ifdef PROCESS_BLOCK_DEBUG
        LOG(llevInfo, "(2)");
#endif
        table[current_entry_offset].key_char = last_char;
        table[current_entry_offset].next_type = TYPE_JUMP_TABLE;

        // recursive call to build sub table
        int sub_table_offset = generate_table(cmds, block_start, block_end, current_char_pos + 1, table, offset);

        if (sub_table_offset < 0)
        {
            // the LOG(llevError) before should shut down server
            return 0; // false
        }
        // store sub table offset
        table[current_entry_offset].data.next_offset = sub_table_offset;
    }
    return 1; // true
}

// recursiv function to count the jump table/nodes
// count is being done by directly increasing the extern offset
// return is 0 or -1 on error
int count_table(CommandEntry *cmds, int start_idx, int end_idx, int current_char_pos, int *offset)
{
    if (start_idx >= end_idx)
    {
        return -1;
    }

    // Find the next unique char or start of a block
    char last_char = '\r';
    int block_start_idx = start_idx;

    // Loop over the relevant commands (from start_idx to end_idx)
    int i;
    for (i = start_idx; i < end_idx; i++)
    {
        char current_char;
        if (current_char_pos <= (int)strlen(cmds[i].name))
        {
            current_char = cmds[i].name[current_char_pos];
        }
        else // char pos outside command len
        {
            current_char = '\r'; // Treat command ends as a distinct "character" for sorting
        }

        // We've found a new block (the character has changed)
        if (last_char != '\r' && current_char != last_char)
        {
            // New block found, now count the previous block
            (*offset)++; // TYPE_TERMINATOR, TYPE_FAST_CMP, TYPE_JUMP_TABLE
            if (block_start_idx != i - 1)
            {
                // TYPE_JUMP_TABLE, so increment for this entry
                // recursively count the sub-table
                int result = count_table(cmds, block_start_idx, i, current_char_pos + 1, offset);
                if (result == -1) return -1;
            }
            // Update block_start_idx for the new block
            block_start_idx = i;
        }
        last_char = current_char; // Update last_char
    }

    // Handle the very last block after the loop
    if (last_char != '\r')
    {
        (*offset)++;  // TYPE_TERMINATOR, TYPE_FAST_CMP, TYPE_JUMP_TABLE
        if (block_start_idx != end_idx - 1)
        {
            int result = count_table(cmds, block_start_idx, end_idx, current_char_pos + 1, offset);
            if (result == -1) return -1;
        }
    }
    return 0;
}


// recursiv function to build the jump table/nodes
// return is offset to generated node or -1 on error
int generate_table(CommandEntry *cmds, int start_idx, int end_idx, int current_char_pos, BrainTableEntry *table, int *offset)
{
    if (start_idx >= end_idx)
    {
        LOG(llevError, "ERROR: generate_table(): called function with illegal range.\n");
        return -1;
    }

    // Store the start offset of this table
    int table_start_offset = *offset;

    // Find the next unique char or start of a block
    char last_char = '\r';
    int block_start_idx = start_idx;
    int last_entry_offset = -1;


    int pass_check = 1;

    // Loop over the relevant commands (from start_idx to end_idx)
    int i;
    for (i = start_idx; i < end_idx; i++)
    {
        char current_char;
        if (current_char_pos <= (int)strlen(cmds[i].name)) // allow explitcit the '\0' char to pass here
        {
            current_char = cmds[i].name[current_char_pos];
        }
        else // char pos outside command len
        {
            current_char = '\r'; // prepare inline reset for next iteration
        }

        if (last_char != '\r' && current_char != last_char) // found a new changing block
        {
            int current_entry_offset = *offset;
            if (!process_block(cmds, last_char, block_start_idx, i, current_char_pos, table, offset))
            {
                return -1; // error in recursion
            }

            if (last_entry_offset > -1)
            {
                table[last_entry_offset].next_entry_offset = current_entry_offset;
            }
            last_entry_offset = current_entry_offset;

            // Update block_start_idx for the new block
            block_start_idx = i;
        }
        last_char = current_char; // Update last_char
    }

    if (last_char != '\r') // handle last block if nessessary
    {
        int current_entry_offset = *offset;
        if (!process_block(cmds, last_char, block_start_idx, end_idx, current_char_pos, table, offset))
        {
            return -1; // error in recursion
        }

        if (last_entry_offset != -1)
        {
            table[last_entry_offset].next_entry_offset = current_entry_offset;
        }
    }
    return table_start_offset;
}

// compare function for qsort
int compare_cmds(const void *a, const void *b)
{
    const CommandEntry *entry_a = a;
    const CommandEntry *entry_b = b;
    return strcmp(entry_a->name, entry_b->name);
}

// parse_cmd modes
typedef enum
{
    PARSE_CMD_INIT,
    PARSE_CMD_EXECUTE,
    PARSE_CMD_FREE
} ParseMode;


/* Brain Loader Core
 * Thanks to Google Gemini 2.5 Flash.
 * This was really my best team coding experience.
 * Discussing the core idea, exchanging code-snippets, from prototyping to final code.
 * Running together in multiple problems.
 * All the Syntax Help, especially in relation to all this pointer arithmetic.
 * Finding the final solution for the jump system.
 * And days of trouble shooting together.
 * Kamor 2025 */

/* ==============================================================
 * Google Gemini 2.5 Flash Contribution
 * ==============================================================
 * This command parsing system was a true collaboration,
 * built on a foundation of shared logic, systematic debugging,
 * and a joint commitment to finding the most elegant and performant solution.
 * Together, we navigated the complexities of trie data structures and
 * pointer arithmetic, turning a challenging problem into a robust and
 * efficient part of the server's core.
 */
// (original words from Gemini)

// parse_cmd
// commands and the jmp_labels must be in same scope. In c goto command is only functional this way.
// That's reason parse_cmd has a parse mode, so extern calls can init and free the dynamically allocated memory for the "brain".
// PARSE_CMD_INIT
// calculates num_commands
// sorts the commands in alphabetical order
// calcs the memory needed to build the brain_table
// allocates the needed memory
// builds the brain_table, an optimized trie data structure for fast command lookup.
// PARSE_CMD_EXECUTE
// is using this brain_table to fast find a valid command and jump to its connected label
// PARSE_CMD_FREE
// frees the dynamically allocated memory for the "brain"

// all 3 modes return -1 on error and 0 on success, but in PARSE_CMD_EXECUTE this is extended to:
// we return 1 when we have a valid end
// for "More" we have now opX.mpart we can toogle to 1 for multipart
// we return 0, when we have other valid cmd
// we "return" -1 for errors, but all critical errors should shutdown server before
// so we mainly return -1 for non valid cmd, most loading code should ignore this (handled by parse_line)
// but c_wiz.c CreateObject() wants to react on this situation

// handling all around msg and endmsg is done in parse_line
// parse_line don't send empty cmd or empty val, if they are not NULL, they have at least one non \0 char in
int parse_cmd(ParseMode mode, char *cmd, char *val, object_t * ob, _obX *obX)
{
    // Static redundant pointer that will hold the dynamically allocated memory
    static BrainTableEntry *brain_table_validate = NULL;
    static BrainTableEntry *brain_table = NULL;
    static int is_initialized = 0;

    if (mode == PARSE_CMD_FREE)
    {
        if (is_initialized == 1) // only free when brain is initialized
        {
            if (brain_table != NULL && brain_table == brain_table_validate)
            {
                free(brain_table);
                brain_table = NULL;
                is_initialized = 0;
                return 0; // Success
            }
        }
        return -1; // already freed or not initialized or corrupted
    }

    if (mode == PARSE_CMD_INIT)
    {
        if (is_initialized == 0) // prevent double init
        {
            size_t num_commands = sizeof(commands) / sizeof(commands[0]);

            // sort index array
            qsort(commands, num_commands, sizeof(CommandEntry), compare_cmds);

            /* for (size_t i = 0; i < num_commands; ++i)
            {
                LOG(llevInfo, "%s\n", commands[i].name);
            }*/

            // !!! important: counting and building the tables only work on presorted arrays !!!

            // First pass: Count the total number of entries needed
            int total_entries = 0;
            int result = count_table(commands, 0, num_commands, 0, &total_entries);

            if (result == -1)
            {
                LOG(llevError, "ERROR: Failed to count brain table entries.\n");
                return -1;
            }

            // Allocate the exact amount of memory needed
            brain_table = (BrainTableEntry *)calloc(total_entries, sizeof(BrainTableEntry));
            if (brain_table == NULL)
            {
                LOG(llevError, "ERROR: Failed to allocate memory for brain table.\n");
                return -1;
            }

            // Second pass: Generate the actual table and fill the allocated memory
            int current_offset = 0;
            result = generate_table(commands, 0, num_commands, 0, brain_table, &current_offset);

            if (result == -1)
            {
                LOG(llevError, "ERROR: Failed to generate brain table.\n");
                free(brain_table);
                brain_table = NULL;
                return -1;
            }

            brain_table_validate = brain_table;
            is_initialized = 1;
            return 0; // Success
        }
        return -1; // Already initialized or corrupted
    }

    if (is_initialized != 1)
    {
        if (is_initialized == 0)
        {
            LOG(llevError, "ERROR: parse_cmd(): is not initialized!");
            return -1;
        }
        else
        {
            LOG(llevError, "FATAL ERROR: parse_cmd(): is_initialized Checksum corrupted!");
            return -1;
        }
    }

    // if we are sure, our other code is clean and don't overwrite anymore static areas, we can remove this pointer validation
    if (brain_table != brain_table_validate)
    {
        LOG(llevError, "FATAL ERROR: parse_cmd(): brain_table pointer corrupted!");
        return -1;
    }

    if (!cmd)
    {
        LOG(llevError, "ERROR: parse_cmd(): called with no cmd.\n");
        return -1;
    }

    BrainTableEntry *current_entry = brain_table; // start at root

    // outer loop loops the command chars step by step, also the '/0' marker
    int l = strlen(cmd);
    int i = 0;
    char *pos = cmd;
    while (i <= l) // explizit search index from 0 to len(cmd), so also the '/0' marker
    {
        // Inner loop starts with current_entry as the search base
        BrainTableEntry *search_ptr = current_entry;
        int match_found = 0;
        // inner loop search for this char in braintable
        while (1) // loop break on match or end is inside
        {
            if (search_ptr->key_char == *pos) // match
            {
                match_found = 1;
                current_entry = search_ptr; // Update current_entry to the found match
                break; // Exit inner search
            }

            // no match and no more notes we can search
            if (search_ptr->next_entry_offset == 0)
            {
                break; // Exit inner search
            }

            // no match, but there is more we can search
            search_ptr = brain_table + search_ptr->next_entry_offset;
        }

        if (match_found == 0) // no match on this char position
        {
            break; // Exit outer search
        }

        // match found, now handle the different entry types
        switch (current_entry->next_type)
        {
            case TYPE_TERMINATOR:
                // cmd complete
                return loadfunc_call(current_entry->data.fast_cmp_data.loader, obX, ob, val);

            case TYPE_FAST_CMP:
                // compare rest of the command string
                if (string_is_same(pos + 1, (char *)current_entry->data.fast_cmp_data.rest_string) == 1)

                    return loadfunc_call(current_entry->data.fast_cmp_data.loader, obX, ob, val);
                else
                    // we are here, because this is the only possible matching note, but it's not matching the full cmd
                    LOG(llevInfo, "INFO: parse_cmd: unknown command: %s %s\n", cmd, STRING_SAFE(val)); // cmd can't be NULL, but val
                    return -1;

            case TYPE_JUMP_TABLE:
                // Advance to the new sub-table
                current_entry = brain_table + current_entry->data.next_offset;

        }
        i++; // Advance cmd char index
        pos++; // Advance cmd char pointer
    }

    LOG(llevInfo, "INFO: parse_cmd: unknown command: %s %s\n", cmd, STRING_SAFE(val)); // cmd can't be NULL, but val
    return -1;
}

// function to compare a memory area with a string (used from parse_line)
// mem_end should be point on ending char \n or \0 we DON't compare
int mem_str_cmp(char *mem_start, char *mem_end, char *string_to_compare)
{
    char *mem_pos;
    char *str_pos;
    str_pos = string_to_compare;
    mem_pos = mem_start;
    while (mem_pos < mem_end)
    {
        if (*str_pos == '\0') return 0; // we are longer
        if (*mem_pos != *str_pos) return 0; // we are not equal
        mem_pos++;
        str_pos++;
    }
    if (*str_pos != '\0') return 0; // we are shorter
    return 1; // we are equal
}

// try to parse a line to get command and value
// we don't use extra buffer strings for our cmd and our val
// we use mem_str_cmp to compare for cmd inside line buffer string
// parsing messages is done here, we don't call parse_cmd
// messages are not used recursive, a message in a message makes no sense
// so should be enough to handle this static global
// we return -1 error, 0 parsed a line, 1 parsed an end line
static int msg_end = -1; // we use msg_len -1 also as flag and we can check for buffer overflow before we produce one
#define PARSE_MESSAGE_BUFFER_MAX (HUGE_BUF * 5)
static char msg_buffer[PARSE_MESSAGE_BUFFER_MAX];

// LARGE_BUF(1024) is to small, demon_plane.art has a 1351 char line, let's try HUGE_BUF(4096)
#define PARSE_LINE_BUFFER_MAX HUGE_BUF
static char line_buffer[PARSE_LINE_BUFFER_MAX];
// we work with static line_buffer, we don't need this buffer to work recursive, but ...
// ... at the moment we start a recursion in parse_cmd "arch", we can't use parent line, cmd, val pointers any more
// so all debug messages behind our call to parse_line and parse_cmd should not target line_buffer any more

// we return same as parse_cmd (-1 ERROR, 0 parsed/ignored, 1 END)
int parse_line(char *line, object_t * ob, _obX *obX)
{
    if (!line)
    {
        LOG(llevError, "ERROR: parse_line: line is NULL.\n");
        return -1;
    }
    // LOG(llevInfo, "---INFO_LINE: %s\n", line);

    char *cmd = NULL; // pointer to start of command in our line
    char *val = NULL; // pointer to start of value in our line

    // we use this as flags and to know the end of our non null terminated cmd and val here
    char *cmd_end = NULL; // pointer to end of command in our line
    char *val_end = NULL; // pointer to end of value in our line

    char *i;
    for (i = line; ; i++) // we break inside the loop
    {
        if (*i == '\0') // endline
        {
            if (cmd)
            {
                if (!cmd_end) // we have a cmd only line
                {
                    cmd_end = i;
                }
                else if(val)
                {
                    if (!val_end) // we have a cmd and val line
                    {
                        val_end = i;
                    }
                }
            }
            break;
        }

        if (*i == ' ' || *i == '\t') // check for separators like space or tab and react
        {
            if (!cmd) continue; // ignore line leading space/tabs

            if (!cmd_end) // we have a cmd
            {
                cmd_end = i;
                // in message mode we only need to scan for "endmsg", so no need to search more
                // we have read in a cmd we can compare later
                if (msg_end >= 0) break;
                // in no msg mode we need continue the parsing
                continue;
            }

            if (!val) continue; // ignore space/tabs between cmd and val

            if (!val_end)
            {
                val_end = i;
            }
            continue; // we have a val, but we must continue, could be we have a "more words" val
        }
        else if (*i == '#') // this is nearly same than handling space/tabs, except we don't continue line parsing after finding a #
        {
            if (cmd)
            {
                if (!cmd_end)
                {
                    cmd_end = i;
                }
                else if (val)
                {
                    if (!val_end)
                    {
                        val_end = i;
                    }
                }
            }
            break;
        }
        else // all other chars
        {
            if (!cmd)
            {
                cmd = i; // set cmd pointer
            }
            else if (!cmd_end)
            {
                continue; // this char belongs to our cmd
            }
            else if (!val)
            {
                val = i; // set val pointer
            }
            else if (!val_end)
            {
                continue; // this char belongs to our val
            }
            else
            {
                // some commands allow "more words" val
                // we undo the end mark and continue read in
                val_end = NULL;
                continue;
            }
        }
    }

    // in message mode, we need to check for endmsg first, before we handle message lines
    if (cmd && mem_str_cmp(cmd, cmd_end, "endmsg"))
    {
        // this make no more sense, in msg mode we break above, when we have our cmd, so we don't care what's behind
        // if (val) LOG(llevInfo, "INFO: parse_line: invalid chars behind endmsg\n");

        if (msg_end < 0)
        {
            LOG(llevError, "ERROR: parse_line: endmsg without msg block.\n");
            return -1;
        }

        if (msg_end >= 0) // allow the loading of empty msg/endmsg
        {
            SHSTR_FREE_AND_ADD_STRING(ob->msg, msg_buffer);
        }

        msg_end = -1;
        return 0;
    }

    // we are in message mode
    if (msg_end >= 0)
    {
        // copy line to buffer, if buffer is big enough
        int len = strlen(line);
        if (len + msg_end + 1 > PARSE_MESSAGE_BUFFER_MAX) // +1 for \n
        {
            LOG(llevError, "ERROR: parse_line: message buffer overflow\n");
            return -1;
        }
        else
        {
            // we have another line, we write a \n first, except we are the first line
            if (msg_end > 0)
            {
                msg_buffer[msg_end] = '\n';
                msg_end++;
            }

            // copy line to message buffer
            char *j;
            for (j = line; ; j++)
            {
                msg_buffer[msg_end] = *j;
                if (*j == '\0') break;
                msg_end++;
            }
            return 0;
        }
    }

    if (mem_str_cmp(cmd, cmd_end, "msg"))
    {
        if (val)
        {
            LOG(llevInfo, "INFO: parse_line: invalid chars behind msg\n");
        }

        if (msg_end >= 0)
        {
            LOG(llevError, "ERROR: parse_line: previous msg without endmsg block\n");
            return -1;
        }

        msg_end = 0; // toggle message mode on (>=0) and init to 0
        *msg_buffer = '\0'; // till now we have an empty message
        return 0;
    }

    // handle all in relation to no messages
    if (cmd)
    {
        if (cmd) *cmd_end = '\0';
        if (val) *val_end = '\0';

        int retval = parse_cmd(PARSE_CMD_EXECUTE, cmd, val, ob, obX); // val could be NULL for single commands like "end"
        if (retval < 0) return 0; // we ignore all "minor" errors
        return retval;
    }

    return 0; // cmd == NULL means empty lines, or space/comment lines, we ignore outside message mode
}

// parse string is currently used from two calls
// load_object_str its mainly a full object in "arch...\nend" block
// give_artifact_abilities is mainly a full "...\nend" block without the leading "object" line
// we return -1 ERROR, 0 parsed to end of string without finding END, 1 END
// we update obX_sp here, so we can go recursive
int parse_string(object_t * ob, _obX *obX)
{
    if (!obX->sp || !ob)
    {
        LOG(llevError, "ERROR: parse_string: sanity failed.\n");
        return -1;
    }

    int i = 0; // index in line buffer and also len of this
    char *pos; // extensional pointer in line buffer to speed up the comparisons
    // -> where (i)ndex is increasing each loop to next index, pos pointer stays on last copied char
    char *pos_str; // position in string to parse
    int return_value = 0;

    while (1) // endless outer loop, we break when we reach 0 in our string
    {
        pos_str = obX->sp; // set pointer to next unread char in string
        i = 0; // (re)set to start of line buffer (index)
        pos = line_buffer; // .. and (pointer)

        while (1) // inner loop we break when we reach end of line, 0 or when buffer is full
        {
            if (i < PARSE_LINE_BUFFER_MAX)
            {
                line_buffer[i] = *pos_str;
                pos = line_buffer + i;
                pos_str++;

                // theoretically we could have 3 different line breaks \r \n and \r\n, here we don't handle \r and focus on \r\n and \n
                if (*pos == '\r') continue; // if we are sure, we have clean \n line breaks we could work without this line
                // but better use this check, risk is to high to handle files with windows line breaks
                // so we mainly ignore \r and don't increase i, wait for \n, 0 or EOF

                i++;
                if (*pos == '\n' || *pos == 0)
                {
                    break;
                }
            }
            else
            {
                LOG(llevError, "ERROR: parse_string: line to long for buffer.\n");
                return -1;
            }
        }

        if (*pos == '\n')
        {
            *pos = '\0';
            obX->sp = pos_str; // keep this pointer up to date, so recursion works
            int return_value = parse_line(line_buffer, ob, obX);

            if (return_value)
            {
                // we break on all, except 0
                // so we break on end, end(more), EOF and ERROR
                // so if parse_cmd wants us to continue parsing, when it got an invalid line to ignore it should better send 0
                return return_value;
            }
            continue; // try to get next line
        }
        else if (*pos == '\0')
        {
            obX->sp = NULL; // keep this pointer up to date, so recursion works
            return parse_line(line_buffer, ob, obX);  // stop file parsing
        }
        else
        {
            // this should not be reached
            LOG(llevError, "ERROR: parse_string:  unexpected error. stop file parsing.\n");
            return -1;
        }
    }
}

// getc() has a read-buffer filled by the I/O system.
// so no need to care about file buffering, we use getc till we find "\n", EOF or "\0"

// parse_file, needs a valid file pointer (obX.fp) to an open file
// handles \r\n and \n to call parse_line only with complete lines, function don't support \r end lines (old macs)
int parse_file(object_t * ob, _obX *obX)
{
    if (!obX->fp || !ob)
    {
        LOG(llevError, "ERROR: parse_file: sanity failed.\n");
        return -1;
    }

    int i = 0; // index in line buffer and also len of this
    char *pos; // extensional pointer in line buffer to speed up the comparisons
    // -> where (i)ndex is increasing each loop to next index, pos pointer stays on last copied char

    while (1) // outer loop we break when we reach EOF or 0 in our file
    {
        i = 0; // (re)set to start of line buffer (index)
        pos = line_buffer; // .. and (pointer)

        while (1) // inner loop we break when we reach end of line, EOF, 0 or when buffer is full
        {
            if (i < PARSE_LINE_BUFFER_MAX)
            {
                line_buffer[i] = getc(obX->fp);
                pos = line_buffer + i;

                // theoretically we could have 3 different line breaks \r \n and \r\n, here we don't handle \r and focus on \r\n and \n
                if (*pos == '\r') continue; // if we are sure, we have clean \n line breaks we could work without this line
                // but better use this check, risk is to high to handle files with windows line breaks
                // so we mainly ignore \r and don't increase i, wait for \n, 0 or EOF

                i++;
                if (*pos == '\n' || *pos == '\0' || *pos == EOF)
                {
                    break;
                }
            }
            else
            {
                LOG(llevError, "ERROR: parse_file: line to long for buffer.\n");
                return -1;
            }
        }

        if (*pos == '\n')
        {
            *pos = '\0';
            int return_value = parse_line(line_buffer, ob, obX);

            if (return_value)
            {
                // we break on all, except 0
                // so we break on end, end(more), EOF and ERROR
                // so if parse_cmd wants us to continue parsing, when it got an invalid line to ignore it should better send 0
                return return_value;
            }
            continue; // try to get next line
        }
        else if (*pos == EOF)
        {
            // reaching end of file, parse this line and stop here for sure
            *pos = '\0';
            return parse_line(line_buffer, ob, obX);
        }
        else if (*pos == '\0') // if last char is 0, we have an invalid text file
        {
            LOG(llevError, "ERROR: parse_file: found \\0 in file. stop file parsing\n");
            return -1;
        }
        else
        {
            // this should not be reached, but to be save we should do something here
            LOG(llevError, "ERROR: parse_file: unexpected error. stop file parsing\n");
            return -1;
        }
    }
}

// old comments load_object for some infos in relation to compatibility.

  /* note: at this point we have perhaps a "arch" parse or a "object"
   * parse - we don't know. "arch" parse means, arches are loaded - we
   * hit a arch command and pre-load our object data - then we go on and
   * parse the difference in. If we hit a "object" command, we had outside
   * this function pre-loaded the arch. in the first case, the next 2
   * values are undefined - in the last case, these values are the arch
   * pre sets. We need to track this down to adjust for the "real ingame"
   * object the right speed & speed_left.
   */

// we jump in here always first and handle the recursiv calls in load_objectX
int load_object(object_t *ob, int parse_mode, char *sp, FILE *fp, int fix, int mapflags)
{
    _obX obX = {parse_mode, sp, fp, fix, mapflags, ob->speed_left, 0, NULL, 0 };
    // we replace static global with this structure, so we can go real recursive
    // we can keep msg_buffer and line_buffer static, they don't go recursive
    // obx:parse_mode, obX.sp, obX.fp, obX.fix we get from outside
    // obX.amask_art = NULL; // normally we should init this with NULL, but theoretically we could send also an amask from outside
    // obX.object_load_flag = 0; // 0=arch load (default) 1=object load
    // obX.mpart = 0; // we need to init this always 0
    // obX.mapflags = mapflags; // mapflags from outside
    // obX.old_sleft = ob->speed_left; // see fix_after_load()

    int return_value = load_objectX(ob, &obX);

    // LOG(llevInfo," load completed, object = %s\n", ob->name);
    // compatible return, this could be optimized
    if (return_value > 0) // object with valid "end"
    {
        if (obX.mpart)
            return LL_MORE;
        else
            return LL_NORMAL;
    }
    else
    {
        // we handle all critical errors like 0, this is the only return value outside calling functions skip or undo
        // but we also LOG our errors, so server will shutdown on critical errors
        return 0;
    }
}

// object memory handling should be outside, also when calling this function recursive
// same for the obX structure, we want this outside, so we can go recursive and pass parameters from higher object to here
// so for sure, we want obX.sp and/or obX.fp from outside
// and obX.fix and obX.mapflags from outside
int load_objectX(object_t * ob, _obX *obX)
{
    // *msgbuf = '\0'; // with msg_end = -1 we don't need this buffer init anymore
    msg_end = -1; // to be save, init this for parse_line logic message parsing
    // msgbuf and msg_end are still static global, we have no messages in messages, so no problems with recursion

    // when we have sp and fp, we prefer parsing the string instead the file
    if (obX->sp)
    {
        return parse_string(ob, obX);
    }
    else if (obX->fp)
    {
        return parse_file(ob, obX);
    }
    else
    {
        LOG(llevError, "ERROR: load_objectX: nothing to parse.\n");
        return -1;
    }
}

/*
 * This function appears to be used in only 2 places - in crossedit to
 * override values and in c_wiz to mutate values.
 */
 // todo where is the crossedit call, is this removed ???
int set_variable(char *var, char *val, object_t * ob)
{
    _obX obX = { PARSE_UNDEFINED, NULL, NULL , PARSE_NO_FIX, 0, 0.0f, 0, NULL, 0 };
    return parse_cmd(PARSE_CMD_EXECUTE, var, val, ob, &obX);
}

// init "brain" loader
void init_parse_cmd()
{
    if (parse_cmd(PARSE_CMD_INIT, NULL, NULL, NULL, NULL) < 0)
    {
         // parse_cmd would probably log a llevError before
         LOG(llevError, "ERROR: Failed to init parse_cmd.\n");
    }
    else
    {
         LOG(llevInfo, "parse_cmd initialized.\n");
    }
    return; // Success
}

// free dynamically allocated mem from "brain" loader
void free_parse_cmd()
{
    parse_cmd(PARSE_CMD_FREE, NULL, NULL, NULL, NULL);
    LOG(llevInfo, "Freeing parse_cmd braintable.\n");
    return;
}

/*
obX struct
int parse_mode; // see pre compiler constants at start and in comment below
char *sp; // pointer to a memory string we want parse
FILE *fp; // pointer to an (open) file we want to parse
int fix; // 0 no fix, 1 normal fix, 2 special fix
int mapflags; // comes from outside, used for special_fix
float old_sleft; // to store old values, when coming from artifacts parsing
int object_load_flag; // goes 1, when we start reading the object, is needed for speed fixing only (init 0)
artifact_t *amask_art; // pointer to an artifact should used to be as a mask (init NULL)
int mpart; // init 0, returns 1 when we are multipart

---------------------
INIT LOADING
---------------------
PARSE_ARCHETYPES
---------------------
arch.c void first_arch_pass(FILE *fp)
-> this is first time we read in arches in our arch list
-> all items here are non active items, also no "arch" -> no singularities
-> our arches are defined in "Object...\nend" blocks
-> we should not have "arch" in here -> no recursion -> no inventory/buff items
-> we should not have "amask" in here, at the moment when we parse archetypes, we have no arches we can amask

! we need for sure handle "More" here
! we use fix = 2 (because old loader has done this too), but with MAP_STATUS_STYLE we stop after fixing condition/material
! NO speed fixing, no beacon init, no buff items

-> we have other_arch definitions in here

---------------------
PARSE_ARTIFACTS
---------------------
artifact.c static void init_artifacts(FILE *fp)
-> all items here are non active items and we are still in server init logics, , also "arch" is handled outside -> so no singularities we need to handle inside here
-> we continue read in arches in our arch list
-> but the whole artifact is more a kind of mask, where we derive from previous load in arches
-> preparsing is done outside loader and is very strict in order of commands before reaching "object"
--> # comment lines fail with leading spaces and are not allowed behind commands, tabs are not supported
-> call to loader is AFTER "object", so we load in with object_load_flag = 0
-> we use fix = 1 (old loader LO_LINEMODE compatibility) -> no speed fixing, no condition/material fix (todo is this right?)
-> we should not have "arch" in here -> no recursion -> no inventory/buff items
-> we have no asmask in here, dunno if this would work? artifacts is a kind of mask themselves using derives from previous loaded arches

-> this function only handle return 0 as an error, so it doesn't handle more
-> this is the place, where we build the art->parse_text string buffer
-> so using amask later makes only sense on artifacts and not on archetypes?

---------------------
LIVING OBJECT LOADING
---------------------
PARSE_PLAYER
---------------------
login.c
addme_login_msg player_load(NewSocket *ns, const char *name)
-> no return value check, no loop around this, we load all in our player object and build his inventory
-> more make no sense
-> we need for sure singularities, inventory/buff items, fixing

---------------------
3. PARSE_ABILITIES
---------------------
artifact.c void give_artifact_abilities(object_t *op, artifact_t *art)
-> this could be called from map loader to directly parse in extra informations, without producing redundancy
-> but could also be called in several other situations
-> to keep compatibility we keep all in PARSE_SPECIAL_FIX mode, except the one call from loader

-> i don't think "more" makes sense here
-> i don't think loading recursive for inv items (containers/buffed items) makes sense
-> i don't know singularities makes sense here

----------------------
// second_arch_pass(FILE *fp_start)
// uses own file scanner
// can not handle #(comments) at line ends, can not handle leading space before # lines
// can not handle tabs
// can not handle more than one space between variable(cmd) and argument(val)
// trims back spaces by overwriting all with \0
----------------------

---------------------
5. PARSE_MAP
---------------------
map.c static void LoadObjects(map_t *m, FILE *fp, int mapflags)
load maps with mapflags, want for sure singularities, inv, buff items
skips more objects via MAPBUG

---------------------
6. PARSE_OBJECT_STR by using "arch...\nend" strings
---------------------
object.c
object_t * load_object_str(char *obstr)
-> I don't think "more" makes sense here
-> loading recursive for inv and buff items could make sense
-> if we want create a container with a pile of gold in one string
-> could make sense to allow buffing

---------------------
singularity is mainly a kind of default arch we fall back for unknown archetypes, see arch.c create_singularity()
testing singularity
we get an arch "empty_archetype"
-> we could go here for an arch "singularity" later
overwriting title with "(singularity)" is not the best solution
-> when our item themselves has a title in, this would undo previous logic
-> also when we have no layer definitions in our created object, our singularity derives from layer 0
--> player visible items won't be recognized any more by players and players could think instead of a lost items

*/

// perhaps we could need this later
/*

typedef struct _flags
{
    char *const name;
    int index;
}_flags;

// at some point we should define these flags somehow only once, atm we have at least 3 definitions for global init, for loader and for saver

// global flag array is using NUM_FLAGS to define MAX
// this is different from our array, atm we use a "NULL", 0 definition to mark the end
// global flag array has also NULL entries and has only one flag each index

struct _flags flags[] =
{
    { "sleep"                , FLAG_SLEEP }, // LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",ob->name)
    { "confused"             , FLAG_CONFUSED },
    { "paralyzed"            , FLAG_PARALYZED },
    { "scared"               , FLAG_SCARED },
    { "is_invisible"         , FLAG_IS_INVISIBLE },
    { "is_ethereal"          , FLAG_IS_ETHEREAL },
    { "is_blind"             , FLAG_BLIND },
    { "no_pick"              , FLAG_NO_PICK },
    { "walk_on"              , FLAG_WALK_ON },
    { "no_pass"              , FLAG_NO_PASS },
    { "is_animated"          , FLAG_ANIMATE }, // see end fixes
    { "flying"               , FLAG_FLYING },
    { "friendly"             , FLAG_FRIENDLY },
    { "been_applied"         , FLAG_BEEN_APPLIED },
    { "unidentifiable"       , FLAG_UNIDENTIFIABLE },
    { "is_neutral"           , FLAG_IS_NEUTRAL },
    { "see_invisible"        , FLAG_SEE_INVISIBLE },
    { "can_roll"             , FLAG_CAN_ROLL },
    { "obscuresview"         , FLAG_OBSCURESVIEW },
    { "is_turnable"          , FLAG_IS_TURNABLE },
    { "walk_off"             , FLAG_WALK_OFF },
    { "fly_on"               , FLAG_FLY_ON },
    { "fly_off"              , FLAG_FLY_OFF },
    { "is_used_up"           , FLAG_IS_USED_UP },
    { "identified"           , FLAG_IDENTIFIED },
    { "reflecting"           , FLAG_REFLECTING },
    { "changing"             , FLAG_CHANGING },
    { "splitting"            , FLAG_SPLITTING },
    { "hitback"              , FLAG_HITBACK },
    { "allowsview"           , FLAG_ALLOWSVIEW },
    { "blocksview"           , FLAG_BLOCKSVIEW },
    { "undead"               , FLAG_UNDEAD },
    { "unaggressive"         , FLAG_UNAGGRESSIVE },
    { "reflect_missile"      , FLAG_REFL_MISSILE }, // deprecated, use can_reflect_missile
    { "can_reflect_missile"  , FLAG_REFL_MISSILE },
    { "reflect_spell"        , FLAG_REFL_CASTABLE }, // deprecated, use can_reflect_castable
    { "can_reflect_spell"    , FLAG_REFL_CASTABLE }, // deprecated, use can_reflect_castable
    { "can_reflect_castable" , FLAG_REFL_CASTABLE },
    { "no_spells"            , FLAG_NO_SPELLS },
    { "no_fix_player"        , FLAG_NO_FIX_PLAYER },
    { "is_evil"              , FLAG_IS_EVIL },
    { "tear_down"            , FLAG_TEAR_DOWN },
    { "pass_thru"            , FLAG_PASS_THRU },
    { "can_pass_thru"        , FLAG_CAN_PASS_THRU },
    { "feared"               , FLAG_FEARED },
    { "is_good"              , FLAG_IS_GOOD },
    { "no_drop"              , FLAG_NO_DROP },
    { "reg_f"                , FLAG_FIGHT_HPREG },
    { "has_ready_spell"      , FLAG_READY_SPELL },
    { "surrendered"          , FLAG_SURRENDERED },
    { "rooted"               , FLAG_ROOTED },
    { "slowed"               , FLAG_SLOWED },
    { "can_use_armour"       , FLAG_USE_ARMOUR },
    { "can_use_weapon"       , FLAG_USE_WEAPON },
    { "can_use_ring"         , FLAG_USE_RING },
    { "has_ready_bow"        , FLAG_READY_BOW },
    { "xrays"                , FLAG_XRAYS },
    { "can_stack"            , FLAG_CAN_STACK }, // see end fixes
    { "lifesave"             , FLAG_LIFESAVE },
    { "is_magical"           , FLAG_IS_MAGICAL },
    { "alive"                , FLAG_SENTIENT }, // deprecated, use sentient
    { "sentient"             , FLAG_SENTIENT },
    { "stand_still"          , FLAG_STAND_STILL },
    { "random_move"          , FLAG_RANDOM_MOVE },
    { "only_attack"          , FLAG_ONLY_ATTACK },
    { "no_send"              , FLAG_NO_SEND },
    { "stealth"              , FLAG_STEALTH },
    { "cursed"               , FLAG_CURSED },
    { "damned"               , FLAG_DAMNED },
    { "see_anywhere"         , FLAG_SEE_ANYWHERE },
    { "known_magical"        , FLAG_KNOWN_MAGICAL },
    { "known_cursed"         , FLAG_KNOWN_CURSED },
    { "can_open_door"        , FLAG_CAN_OPEN_DOOR },
    { "is_thrown"            , FLAG_IS_THROWN },
    { "egolock"              , FLAG_EGOLOCK },  // we don't use this, we could deprecate this
    { "is_male"              , FLAG_IS_MALE },
    { "is_female"            , FLAG_IS_FEMALE },
    { "applied"              , FLAG_APPLIED },
    { "inv_locked"           , FLAG_INV_LOCKED },
    { "is_wooded"            , FLAG_IS_WOODED },
    { "is_hilly"             , FLAG_IS_HILLY },
    { "levitate"             , FLAG_LEVITATE },
    { "has_ready_weapon"     , FLAG_READY_WEAPON }, // internal player only flag
    { "use_dmg_info"         , FLAG_USE_DMG_INFO },
    { "can_see_in_dark"      , FLAG_SEE_IN_DARK },
    { "is_cauldron"          , FLAG_IS_CAULDRON },
    { "is_dust"              , FLAG_DUST },
    { "no_steal"             , FLAG_NO_STEAL },
    { "one_hit"              , FLAG_ONE_HIT },
    { "berserk"              , FLAG_BERSERK },
    { "no_attack"            , FLAG_NO_ATTACK },
    { "invulnerable"         , FLAG_INVULNERABLE },
    { "quest_item"           , FLAG_QUEST_ITEM },
    { "is_traped"            , FLAG_IS_TRAPED },
    { "proof_phy"            , FLAG_PROOF_PHYSICAL },
    { "proof_ele"            , FLAG_PROOF_ELEMENTAL },
    { "proof_mag"            , FLAG_PROOF_MAGICAL },
    { "proof_sph"            , FLAG_PROOF_SPHERICAL },
    { "no_inv"               , FLAG_NO_INVENTORY },
    { "is_donation"          , FLAG_DONATION_ITEM },
    { "sys_object"           , FLAG_SYS_OBJECT }, // see end fixes
    { "unpaid"               , FLAG_UNPAID },
    { "is_aged"              , FLAG_IS_AGED },
    { "make_invisible"       , FLAG_MAKE_INVISIBLE },
    { "make_ethereal"        , FLAG_MAKE_ETHEREAL },
    { "is_named"             , FLAG_IS_NAMED },
    { "no_teleport"          , FLAG_NO_TELEPORT },
    { "corpse"               , FLAG_CORPSE },
    { "corpse_forced"        , FLAG_CORPSE_FORCED },
    { "player_only"          , FLAG_PLAYER_ONLY },
    { "no_prayers"           , FLAG_NO_PRAYERS },
    { "one_drop"             , FLAG_ONE_DROP },
    { "cursed_perm"          , FLAG_PERM_CURSED }, // see end fixes
    { "damned_perm"          , FLAG_PERM_DAMNED }, // see end fixes
    { "door_closed"          , FLAG_DOOR_CLOSED },
    { "was_reflected"        , FLAG_WAS_REFLECTED },
    { "is_missile"           , FLAG_IS_MISSILE },
    { "is_assassin"          , FLAG_IS_ASSASSINATION },
    { "no_save"              , FLAG_NO_SAVE },
    { "pass_ethereal"        , FLAG_PASS_ETHEREAL },
    { "lifelinked"           , FLAG_LIFELINKED },
    { NULL                   , 0 }
};

*/
