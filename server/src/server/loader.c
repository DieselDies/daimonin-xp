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

// instead of global variables, we have an extended object structure during loader processing
// so each object has his own work environment, we only need to pass a pointer to this structure from function to function
// this is still not optimal, but allow theoretically "endless" recursions
// some values are used to pass info to load_object call, some are only used inside parsing,
// some are needed to send back values to the outside
// we could optimize here more, we can remove the object_load_flag logic next
struct _obX
{
    int parse_mode; // parse modes so we can better react in parse_cmd and fixes behind
    char *sp; // pointer to a memory string we want parse
    FILE *fp; // pointer to an (open) file we want to parse
    int fix; // 0 no fix, 1 normal fix, 2 special fix
    int mapflags; // used for some fixing, see fix_after_load
    float old_sleft; // used for some fixing, see fix_after_load

    int object_load_flag; // 1 object mode, only used around speed fixing
    artifact_t *amask_art; // pointer to an artifact, we want to parse in as an amask after "end" of object

    int mpart; // 0 singlepart detected, 1 multipart detected
};

// this should be better in h file, but this needs also a definition of struct _obX there todo
extern int load_objectX(object_t * ob, struct _obX *obX);

// this was done, when old loader set the attribute direct in line parsing
// but old logic failed in situations, where we cross compare more attributes, when the order is twisted
// so we do this now after all attributes were read in at "end"
// we must see, if this leads somewhere to compatibility problems
void fix_after_load(object_t * ob, struct _obX *obX)
{
    if (ob->egomode > 0 && !ob->egoname)
    {
        egoitem_old_to_new(ob);
    }

    // missing op->name, we take name from op->arch->name, see parse_cmd "object"
    if (!ob->name)
    {
        // we can only do this, if we have a linked arch
        if (ob->arch && ob->arch->name)
        {
            // LOG(llevInfo, "INFO: fix_after_load: no name, fix to %s\n", op->arch->name);
            SHSTR_FREE_AND_ADD_STRING(ob->name, ob->arch->name);
        }
    }

    // now we have perhaps a container object with FLAG_NO_INVENTORY and a ton of items in ...
    // we launch an error in this case, this could also happen when we have a missing "end" between objects
    if (ob->inv && QUERY_FLAG(ob, FLAG_NO_INVENTORY))
    {
        if (ob->type == CONTAINER)
        {
            LOG(llevError, "ERROR: fix_after_load(): Container object %s with inventory flagged with FLAG_NO_INVENTORY\n", ob->name);
            return; // todo perhaps server stop is to hard here?
        }
        // temporary log this
        if (ob->buffed) // temporary log this
        {
            LOG(llevInfo, "INFO: fix_after_load(): buffed Object %s with FLAG_NO_INVENTORY\n", ob->name);
        }
        else
        {
            LOG(llevInfo, "INFO: fix_after_load(): insert in non container/ non buffed Object %s with FLAG_NO_INVENTORY\n", ob->name);
        }
        // FLAG_NO_INVENTORY should only forbid ob->inv for containers?
    }

    if (QUERY_FLAG(ob, FLAG_SYS_OBJECT))
    {
        /* FIXME: All system objects should be unidentifiable but these are (and
         * must be) distinct flags. Eventually I will add 'unidentifiable 1' as
         * appropriate to arches, etc. But for now this will do.
         *
         * -- Smacky 20200816 */
         // todo, we could simplify this, go in identify logics and make a check there for system objects?
         // but looks like we have also redundant extra checks for this at other places
        SET_FLAG(ob, FLAG_UNIDENTIFIABLE);
    }

    if (QUERY_FLAG(ob, FLAG_CAN_STACK))
    {
        if (ob->nrof == 0) ob->nrof = 1;
    }

    if (QUERY_FLAG(ob, FLAG_PERM_CURSED))
    {
        SET_FLAG(ob, FLAG_CURSED);
    }

    if (QUERY_FLAG(ob, FLAG_PERM_DAMNED))
    {
        SET_FLAG(ob, FLAG_DAMNED);
    }

    // debug feature if needed (is this still working?)
    /*if (QUERY_FLAG(ob, FLAG_ANIMATE))
    {
        SET_FLAG(ob, FLAG_CLIENT_SENT);
    }*/

    // we still need to remember this codeline?
    /*if (QUERY_FLAG(ob, FLAG_SLEEP))
    {
        //(LOG(llevDebug," Warning: Object %s has sleep set in arch.\n", ob->name);
    }*/

    // old loader didn't fixed condition and material when parsing artifacts, we keep this logic, but is this correct? todo
    if (obX->parse_mode == PARSE_ARTIFACTS) return;

    // when item_quality is 0, take the material_real quality value when there is one
    if (ob->material && !ob->item_quality && ob->material_real >= 0)
    {
        ob->item_quality = material_real[ob->material_real].quality;
    }

    // when item_condition is 0, adjust it to 100
    if (!ob->item_condition)
    {
        ob->item_condition = 100;
    }
}

// these fixes are now all the fixes connected to !MAP_STATUS_STYLE
void fix_after_load_special(object_t * ob, struct _obX *obX)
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

// fast function to compare two strings
// !has no check for NULL, so only call with valid strings
int cmp(char *s1, char *s2)
{
    while (*s1 == *s2)
    {
        if (*s1 == '\0') return 1; // both are equal and end at same length
        s1++;
        s2++;
    }
    return 0;
}

// fast function to compare two strings
// same as above, but compares only x chars
// !has no check for NULL, so only call with valid strings
// has no x==0 check, so call with x=0 is same than call with x=1
int cmpX(char *s1, char *s2, int x)
{
    while (*s1 == *s2)
    {
        x--;
        if (x < 1) return 1; // all x chars are same
        if (*s1 == '\0') return 1; // both are equal and end at same length
        s1++;
        s2++;
    }
    return 0;
}

// structur for command array, a pair of name and a jump_label
typedef struct
{
    const char *name;
    void *label;
} CommandEntry;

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
            void *command_label;     // pointer to jmp_label for TYPE_TERMINATOR und TYPE_FAST_CMP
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
            table[current_entry_offset].data.fast_cmp_data.command_label = cmds[block_start].label;
            table[current_entry_offset].data.fast_cmp_data.rest_string = NULL;
            table[current_entry_offset].next_entry_offset = 0; // init this with 0
        }
        else // TYPE_FAST_CMP
        {
#ifdef PROCESS_BLOCK_DEBUG
            LOG(llevInfo, "(1%s)", cmds[block_start].name + (current_char_pos)); //pos+1
#endif
            table[current_entry_offset].key_char = last_char;
            table[current_entry_offset].next_type = TYPE_FAST_CMP;
            table[current_entry_offset].data.fast_cmp_data.command_label = cmds[block_start].label;
            table[current_entry_offset].data.fast_cmp_data.rest_string = &cmds[block_start].name[current_char_pos + 1];
            table[current_entry_offset].next_entry_offset = 0;  // init this with 0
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
    for (int i = start_idx; i < end_idx; i++)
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
    for (int i = start_idx; i < end_idx; i++)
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
int parse_cmd(ParseMode mode, char *cmd, char *val, object_t * ob, struct _obX *obX)
{
#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define LLVAL atoll(val) // same here
#define FVAL atof(val) // and here

    // Static redundant pointer that will hold the dynamically allocated memory
    static BrainTableEntry *brain_table_validate = NULL;
    static BrainTableEntry *brain_table = NULL;
    static int is_initialized = 0;

// command jmp table
static CommandEntry commands[] =
{
// '%'
    {"%ac", &&jmp_pct_ac},
    {"%sp", &&jmp_pct_sp},
    {"%hp", &&jmp_pct_hp},
    {"%wc", &&jmp_pct_wc},
    {"%cha", &&jmp_pct_cha},
    {"%con", &&jmp_pct_con},
    {"%dam", &&jmp_pct_dam},
    {"%dex", &&jmp_pct_dex},
    {"%exp", &&jmp_pct_exp},
    {"%int", &&jmp_pct_int},
    {"%pow", &&jmp_pct_pow},
    {"%str", &&jmp_pct_str},
    {"%wis", &&jmp_pct_wis},
    {"%food", &&jmp_pct_food},
    {"%grace", &&jmp_pct_grace},
    {"%maxhp", &&jmp_pct_maxhp},
    {"%maxsp", &&jmp_pct_maxsp},
    {"%speed", &&jmp_pct_speed},
    {"%thac0", &&jmp_pct_thac0},
    {"%thacm", &&jmp_pct_thacm},
    {"%last_sp", &&jmp_pct_last_sp},
    {"%last_eat", &&jmp_pct_last_eat},
    {"%maxgrace", &&jmp_pct_maxgrace},
    {"%last_heal", &&jmp_pct_last_heal},
    {"%last_grace", &&jmp_pct_last_grace},
    {"%deflect_missile", &&jmp_pct_deflect_missile},
    {"%deflect_castable", &&jmp_pct_deflect_castable},

// '+'
    {"+ac", &&jmp_add_ac},
    {"+hp", &&jmp_add_hp},
    {"+sp", &&jmp_add_sp},
    {"+wc", &&jmp_add_wc},
    {"+cha", &&jmp_add_cha},
    {"+con", &&jmp_add_con},
    {"+dam", &&jmp_add_dam},
    {"+dex", &&jmp_add_dex},
    {"+exp", &&jmp_add_exp},
    {"+int", &&jmp_add_int},
    {"+pow", &&jmp_add_pow},
    {"+str", &&jmp_add_str},
    {"+wis", &&jmp_add_wis},
    {"+food", &&jmp_add_food},
    {"+grace", &&jmp_add_grace},
    {"+speed", &&jmp_add_speed},
    {"+thac0", &&jmp_add_thac0}, // code removed, but still in files
    {"+thacm", &&jmp_add_thacm}, // code removed, but still in files
    {"+maxhp", &&jmp_add_maxhp},
    {"+maxsp", &&jmp_add_maxsp},
    {"+last_sp", &&jmp_add_last_sp},
    {"+last_eat", &&jmp_add_last_eat},
    {"+abilities", &&jmp_add_abilities},
    {"+last_grace", &&jmp_add_last_grace},
    {"+randomitems", &&jmp_add_randomitems},
    {"+deflect_castable", &&jmp_add_deflect_castable},
    {"+deflect_missile", &&jmp_add_deflect_missile},

// '+resist_'
    {"+resist_slash", &&jmp_add_resist_slash},
    {"+resist_cleave", &&jmp_add_resist_cleave},
    {"+resist_pierce", &&jmp_add_resist_pierce},
    {"+resist_impact", &&jmp_add_resist_impact},
    {"+resist_cold", &&jmp_add_resist_cold},
    {"+resist_fire", &&jmp_add_resist_fire},
    {"+resist_acid", &&jmp_add_resist_acid},
    {"+resist_poison", &&jmp_add_resist_poison},
    {"+resist_electricity", &&jmp_add_resist_electricity},
    {"+resist_fear", &&jmp_add_resist_fear},
    {"+resist_slow", &&jmp_add_resist_slow},
    {"+resist_chaos", &&jmp_add_resist_chaos},
    {"+resist_death", &&jmp_add_resist_death},
    {"+resist_drain", &&jmp_add_resist_drain},
    {"+resist_light", &&jmp_add_resist_light},
    {"+resist_snare", &&jmp_add_resist_snare},
    {"+resist_sonic", &&jmp_add_resist_sonic},
    {"+resist_aether", &&jmp_add_resist_aether},
    {"+resist_nether", &&jmp_add_resist_nether},
    {"+resist_shadow", &&jmp_add_resist_shadow},
    {"+resist_psionic", &&jmp_add_resist_psionic},
    {"+resist_godpower", &&jmp_add_resist_godpower},
    {"+resist_internal", &&jmp_add_resist_internal},
    {"+resist_paralyze", &&jmp_add_resist_paralyze},
    {"+resist_confusion", &&jmp_add_resist_confusion},
    {"+resist_depletion", &&jmp_add_resist_depletion},
    {"+resist_lifesteal", &&jmp_add_resist_lifesteal},
    {"+resist_corruption", &&jmp_add_resist_corruption},
    {"+resist_channelling", &&jmp_add_resist_channelling},
    {"+resist_weaponmagic", &&jmp_add_resist_weaponmagic},
    {"+resist_cancellation", &&jmp_add_resist_cancellation},
    {"+resist_countermagic", &&jmp_add_resist_countermagic},

// '+attack_'
    {"+attack_slash", &&jmp_add_attack_slash},
    {"+attack_cleave", &&jmp_add_attack_cleave},
    {"+attack_pierce", &&jmp_add_attack_pierce},
    {"+attack_impact", &&jmp_add_attack_impact},
    {"+attack_cold", &&jmp_add_attack_cold},
    {"+attack_fire", &&jmp_add_attack_fire},
    {"+attack_acid", &&jmp_add_attack_acid},
    {"+attack_poison", &&jmp_add_attack_poison},
    {"+attack_electricity", &&jmp_add_attack_electricity},
    {"+attack_fear", &&jmp_add_attack_fear},
    {"+attack_slow", &&jmp_add_attack_slow},
    {"+attack_chaos", &&jmp_add_attack_chaos},
    {"+attack_death", &&jmp_add_attack_death},
    {"+attack_drain", &&jmp_add_attack_drain},
    {"+attack_light", &&jmp_add_attack_light},
    {"+attack_snare", &&jmp_add_attack_snare},
    {"+attack_sonic", &&jmp_add_attack_sonic},
    {"+attack_aether", &&jmp_add_attack_aether},
    {"+attack_nether", &&jmp_add_attack_nether},
    {"+attack_shadow", &&jmp_add_attack_shadow},
    {"+attack_psionic", &&jmp_add_attack_psionic},
    {"+attack_godpower", &&jmp_add_attack_godpower},
    {"+attack_internal", &&jmp_add_attack_internal},
    {"+attack_paralyze", &&jmp_add_attack_paralyze},
    {"+attack_confusion", &&jmp_add_attack_confusion},
    {"+attack_depletion", &&jmp_add_attack_depletion},
    {"+attack_lifesteal", &&jmp_add_attack_lifesteal},
    {"+attack_corruption", &&jmp_add_attack_corruption},
    {"+attack_channelling", &&jmp_add_attack_channelling},
    {"+attack_weaponmagic", &&jmp_add_attack_weaponmagic},
    {"+attack_cancellation", &&jmp_add_attack_cancellation},
    {"+attack_countermagic", &&jmp_add_attack_countermagic},

// 'a'
    {"ac", &&jmp_ac},
    {"arch", &&jmp_arch},
    {"amask", &&jmp_amask},
    {"applied", &&jmp_applied},
    {"attack_slash", &&jmp_attack_slash},
    {"attack_cleave", &&jmp_attack_cleave},
    {"attack_pierce", &&jmp_attack_pierce},
    {"attack_impact", &&jmp_attack_impact},
    {"attack_cold", &&jmp_attack_cold},
    {"attack_fire", &&jmp_attack_fire},
    {"attack_acid", &&jmp_attack_acid},
    {"attack_poison", &&jmp_attack_poison},
    {"attack_electricity", &&jmp_attack_electricity},
    {"attack_fear", &&jmp_attack_fear},
    {"attack_slow", &&jmp_attack_slow},
    {"attack_chaos", &&jmp_attack_chaos},
    {"attack_death", &&jmp_attack_death},
    {"attack_drain", &&jmp_attack_drain},
    {"attack_light", &&jmp_attack_light},
    {"attack_snare", &&jmp_attack_snare},
    {"attack_sonic", &&jmp_attack_sonic},
    {"attack_aether", &&jmp_attack_aether},
    {"attack_nether", &&jmp_attack_nether},
    {"attack_shadow", &&jmp_attack_shadow},
    {"attack_psionic", &&jmp_attack_psionic},
    {"attack_godpower", &&jmp_attack_godpower},
    {"attack_internal", &&jmp_attack_internal},
    {"attack_paralyze", &&jmp_attack_paralyze},
    {"attack_confusion", &&jmp_attack_confusion},
    {"attack_depletion", &&jmp_attack_depletion},
    {"attack_lifesteal", &&jmp_attack_lifesteal},
    {"attack_corruption", &&jmp_attack_corruption},
    {"attack_channelling", &&jmp_attack_channelling},
    {"attack_weaponmagic", &&jmp_attack_weaponmagic},
    {"attack_cancellation", &&jmp_attack_cancellation},
    {"attack_countermagic", &&jmp_attack_countermagic},
    {"abilities", &&jmp_abilities},
    {"animation", &&jmp_animation},
    {"anim_speed", &&jmp_anim_speed},
    {"allowsview", &&jmp_allowsview},
    {"ac_add", &&jmp_add_ac}, // depricated use +ac
    {"alive", &&jmp_sentient}, // depricated use sentient

// 'b'
    {"buffed", &&jmp_buffed},
    {"berserk", &&jmp_berserk},
    {"blocksview", &&jmp_blocksview},
    {"been_applied", &&jmp_been_applied},
    {"block_movement", &&jmp_block_movement},

// 'c'
    {"cha", &&jmp_cha},
    {"con", &&jmp_con},
    {"corpse", &&jmp_corpse},
    {"cursed", &&jmp_cursed},
    {"can_roll", &&jmp_can_roll},
    {"changing", &&jmp_changing},
    {"confused", &&jmp_confused},
    {"can_stack", &&jmp_can_stack},
    {"connected", &&jmp_connected},
    {"container", &&jmp_container},
    {"cursed_perm", &&jmp_cursed_perm},
    {"can_use_ring", &&jmp_can_use_ring},
    {"can_open_door", &&jmp_can_open_door},
    {"can_pass_thru", &&jmp_can_pass_thru},
    {"corpse_forced", &&jmp_corpse_forced},
    {"can_use_armour", &&jmp_can_use_armour},
    {"can_use_weapon", &&jmp_can_use_weapon},
    {"can_see_in_dark", &&jmp_can_see_in_dark},
    {"can_reflect_missile", &&jmp_can_reflect_missile},
    {"can_reflect_castable", &&jmp_can_reflect_castable},
    {"can_reflect_spell", &&jmp_can_reflect_castable}, // deprecated use can_reflect_castable

// 'd'
    {"dam", &&jmp_dam},
    {"dex", &&jmp_dex},
    {"damned", &&jmp_damned},
    {"direction", &&jmp_direction},
    {"damned_perm", &&jmp_damned_perm},
    {"door_closed", &&jmp_door_closed},
    {"deflect_missile", &&jmp_deflect_missile},
    {"deflect_castable", &&jmp_deflect_castable},
    {"dam_add", &&jmp_add_dam}, // deprecated use +dam
    {"deflect_spell", &&jmp_deflect_castable}, // deprecated use deflect_castable

// 'e'
    {"end", &&jmp_end},
    {"exp", &&jmp_exp},
    {"egomode", &&jmp_egomode},
    {"egoname", &&jmp_egoname},
    {"egolock", &&jmp_egolock},
    {"editor_folder", &&jmp_editor_folder},
    {"ego", &&jmp_ego}, // deprecated use egomode
    {"egoclan", &&jmp_egoclan}, // deprecated use egomode
    {"egobound", &&jmp_egobound}, // deprecated use egomode

// 'f'
    {"face", &&jmp_face},
    {"food", &&jmp_food},
    {"feared", &&jmp_feared},
    {"flying", &&jmp_flying},
    {"fly_on", &&jmp_fly_on},
    {"fly_off", &&jmp_fly_off},
    {"friendly", &&jmp_friendly},

// 'g'
    {"grace", &&jmp_grace},
    {"glow_radius", &&jmp_glow_radius},

// 'h'
    {"hp", &&jmp_hp},
    {"hitback", &&jmp_hitback},
    {"has_ready_bow", &&jmp_has_ready_bow},
    {"has_ready_spell", &&jmp_has_ready_spell},
    {"has_ready_weapon", &&jmp_has_ready_weapon},

// 'i'
    {"int", &&jmp_int},
    {"inv_face", &&jmp_inv_face},
    {"item_level", &&jmp_item_level},
    {"item_condition", &&jmp_item_condition},
    {"item_level_art", &&jmp_item_level_art},
    {"inv_animation", &&jmp_inv_animation},
    {"item_race", &&jmp_item_race},
    {"item_skill", &&jmp_item_skill},
    {"identified", &&jmp_identified},
    {"inv_locked", &&jmp_inv_locked},
    {"invulnerable", &&jmp_invulnerable},
    {"item_quality", &&jmp_item_quality},

// 'is_'
    {"is_aged", &&jmp_is_aged},
    {"is_dust", &&jmp_is_dust},
    {"is_evil", &&jmp_is_evil},
    {"is_good", &&jmp_is_good},
    {"is_male", &&jmp_is_male},
    {"is_blind", &&jmp_is_blind},
    {"is_hilly", &&jmp_is_hilly},
    {"is_named", &&jmp_is_named},
    {"is_female", &&jmp_is_female},
    {"is_missile", &&jmp_is_missile},
    {"is_neutral", &&jmp_is_neutral},
    {"is_thrown", &&jmp_is_thrown},
    {"is_traped", &&jmp_is_traped},
    {"is_wooded", &&jmp_is_wooded},
    {"is_magical", &&jmp_is_magical},
    {"is_used_up", &&jmp_is_used_up},
    {"is_animated", &&jmp_is_animated},
    {"is_assassin", &&jmp_is_assassin},
    {"is_cauldron", &&jmp_is_cauldron},
    {"is_donation", &&jmp_is_donation},
    {"is_ethereal", &&jmp_is_ethereal},
    {"is_turnable", &&jmp_is_turnable},
    {"is_invisible", &&jmp_is_invisible},

// 'j'

// 'k'
    {"known_cursed", &&jmp_known_cursed},
    {"known_magical", &&jmp_known_magical},

// 'l'
    {"layer", &&jmp_layer},
    {"level", &&jmp_level},
    {"last_sp", &&jmp_last_sp},
    {"last_eat", &&jmp_last_eat},
    {"levitate", &&jmp_levitate},
    {"lifesave", &&jmp_lifesave},
    {"last_heal", &&jmp_last_heal},
    {"last_grace", &&jmp_last_grace},
    {"lifelinked", &&jmp_lifelinked},
    {"last_sp_add", &&jmp_add_last_sp}, // deprecated use +last_sp

// 'm'
    {"magic", &&jmp_magic},
    {"masks", &&jmp_masks},
    {"maxhp", &&jmp_maxhp},
    {"maxsp", &&jmp_maxsp},
    {"material", &&jmp_material},
    {"maxgrace", &&jmp_maxgrace},
    {"mpart_id", &&jmp_mpart_id},
    {"mpart_nr", &&jmp_mpart_nr},
    {"max_buffs", &&jmp_max_buffs},
    {"material_real", &&jmp_material_real},
    {"make_ethereal", &&jmp_make_ethereal},
    {"make_invisible", &&jmp_make_invisible},

// 'n'
    {"name", &&jmp_name},
    {"nrof", &&jmp_nrof},
    {"no_inv", &&jmp_no_inv},
    {"no_pass", &&jmp_no_pass},
    {"no_pick", &&jmp_no_pick},
    {"no_drop", &&jmp_no_drop},
    {"no_save", &&jmp_no_save},
    {"no_send", &&jmp_no_send},
    {"no_steal", &&jmp_no_steal},
    {"no_spells", &&jmp_no_spells},
    {"no_attack", &&jmp_no_attack},
    {"no_prayers", &&jmp_no_prayers},
    {"no_teleport", &&jmp_no_teleport},
    {"no_fix_player", &&jmp_no_fix_player},

// 'o'
    {"one_hit", &&jmp_one_hit},
    {"one_drop", &&jmp_one_drop},
    {"other_arch", &&jmp_other_arch},
    {"only_attack", &&jmp_only_attack},
    {"object_int1", &&jmp_object_int1},
    {"object_int2", &&jmp_object_int2}, // attacked_by_count (container linked to player) is no more saved, but could still be set in old player data
    {"object_int3", &&jmp_object_int3},
    {"obscuresview", &&jmp_obscuresview},

// 'p'
    {"pow", &&jmp_pow},
    {"paralyzed", &&jmp_paralyzed},
    {"pass_thru", &&jmp_pass_thru},
    {"proof_phy", &&jmp_proof_phy},
    {"proof_ele", &&jmp_proof_ele},
    {"proof_mag", &&jmp_proof_mag},
    {"proof_sph", &&jmp_proof_sph},
    {"path_denied", &&jmp_path_denied},
    {"player_only", &&jmp_player_only},
    {"path_attuned", &&jmp_path_attuned},
    {"path_repelled", &&jmp_path_repelled},
    {"pass_ethereal", &&jmp_pass_ethereal},

// 'q'
    {"quest_item", &&jmp_quest_item},

// 'r'
    {"race", &&jmp_race},
    {"reg_f", &&jmp_reg_f},
    {"rooted", &&jmp_rooted},
    {"run_away", &&jmp_run_away},
    {"reflecting", &&jmp_reflecting},
    {"random_move", &&jmp_random_move},
    {"randomitems", &&jmp_randomitems},
    {"remove_on_jump", &&jmp_remove_on_jump},
    {"reflect_spell", &&jmp_can_reflect_castable}, // deprecated use can_reflect_castable
    {"reflect_missile", &&jmp_can_reflect_missile}, // deprecated use can_reflect_missile

// 'resist_'
    {"resist_slash", &&jmp_resist_slash},
    {"resist_cleave", &&jmp_resist_cleave},
    {"resist_pierce", &&jmp_resist_pierce},
    {"resist_impact", &&jmp_resist_impact},
    {"resist_cold", &&jmp_resist_cold},
    {"resist_fire", &&jmp_resist_fire},
    {"resist_acid", &&jmp_resist_acid},
    {"resist_poison", &&jmp_resist_poison},
    {"resist_electricity", &&jmp_resist_electricity},
    {"resist_fear", &&jmp_resist_fear},
    {"resist_slow", &&jmp_resist_slow},
    {"resist_chaos", &&jmp_resist_chaos},
    {"resist_death", &&jmp_resist_death},
    {"resist_drain", &&jmp_resist_drain},
    {"resist_light", &&jmp_resist_light},
    {"resist_snare", &&jmp_resist_snare},
    {"resist_sonic", &&jmp_resist_sonic},
    {"resist_aether", &&jmp_resist_aether},
    {"resist_nether", &&jmp_resist_nether},
    {"resist_shadow", &&jmp_resist_shadow},
    {"resist_psionic", &&jmp_resist_psionic},
    {"resist_godpower", &&jmp_resist_godpower},
    {"resist_internal", &&jmp_resist_internal},
    {"resist_paralyze", &&jmp_resist_paralyze},
    {"resist_confusion", &&jmp_resist_confusion},
    {"resist_depletion", &&jmp_resist_depletion},
    {"resist_lifesteal", &&jmp_resist_lifesteal},
    {"resist_corruption", &&jmp_resist_corruption},
    {"resist_channelling", &&jmp_resist_channelling},
    {"resist_weaponmagic", &&jmp_resist_weaponmagic},
    {"resist_cancellation", &&jmp_resist_cancellation},
    {"resist_countermagic", &&jmp_resist_countermagic},

// 's'
    {"sp", &&jmp_sp},
    {"str", &&jmp_str},
    {"sleep", &&jmp_sleep},
    {"speed", &&jmp_speed},
    {"slowed", &&jmp_slowed},
    {"state", &&jmp_state},
    {"scared", &&jmp_scared},
    {"slaying", &&jmp_slaying},
    {"stealth", &&jmp_stealth},
    {"subtype", &&jmp_subtype},
    {"sentient", &&jmp_sentient},
    {"splitting", &&jmp_splitting},
    {"speed_left", &&jmp_speed_left},
    {"stand_still", &&jmp_stand_still},
    {"sys_object", &&jmp_sys_object},
    {"surrendered", &&jmp_surrendered},
    {"see_anywhere", &&jmp_see_anywhere},
    {"see_invisible", &&jmp_see_invisible},
    {"sub_type", &&jmp_subtype}, // deprecated use subtype

// 't'
    {"type", &&jmp_type},
    {"title", &&jmp_title},
    {"thac0", &&jmp_thac0}, // code removed, but still in files
    {"thacm", &&jmp_thacm}, // code removed, but still in files
    {"tear_down", &&jmp_tear_down},
    {"terrain_flag", &&jmp_terrain_flag},
    {"terrain_type", &&jmp_terrain_type},

// 'u'
    {"undead", &&jmp_undead},
    {"unpaid", &&jmp_unpaid},
    {"unaggressive", &&jmp_unaggressive},
    {"use_dmg_info", &&jmp_use_dmg_info},
    {"unidentifiable", &&jmp_unidentifiable},

// 'v'
    {"value", &&jmp_value},

// 'w'
    {"wc", &&jmp_wc},
    {"wis", &&jmp_wis},
    {"weight", &&jmp_weight},
    {"walk_on", &&jmp_walk_on},
    {"walk_off", &&jmp_walk_off},
    {"weapon_speed", &&jmp_weapon_speed},
    {"was_reflected", &&jmp_was_reflected},
    {"wc_add", &&jmp_add_wc}, // deprecated use +wc

// 'x'
    {"x", &&jmp_x},
    {"xrays", &&jmp_xrays},

// 'y'
    {"y", &&jmp_y},

// 'z'
    {"z", &&jmp_z},

// Uppercases
    {"More", &&jmp_More},
    {"Object", &&jmp_Object}

};

    if (mode == PARSE_CMD_FREE)
    {
        if (brain_table != NULL)
        {
            free(brain_table);
            brain_table = NULL; // Prevent double-free
            is_initialized = 0;
            return 0; // Success
        }
        return -1; // Already freed or not initialized
    }

    if (mode == PARSE_CMD_INIT)
    {
        size_t num_commands = sizeof(commands) / sizeof(commands[0]);

        // sort index array
        qsort(commands, num_commands, sizeof(CommandEntry), compare_cmds);

        /* for (size_t i = 0; i < num_commands; ++i)
        {
            LOG(llevInfo, "%s\n", commands[i].name);
            //printf("%s\n", commands[i].name);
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
        brain_table = (BrainTableEntry *)malloc(total_entries * sizeof(BrainTableEntry));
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

    // outer loop loops the command chars step by step, also the ''/0' marker"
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
                goto *current_entry->data.fast_cmp_data.command_label;

            case TYPE_FAST_CMP:
                // compare rest of the command string
                if (cmp(pos + 1, (char *)current_entry->data.fast_cmp_data.rest_string) == 1)
                    goto *current_entry->data.fast_cmp_data.command_label;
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

// ! DON'T FORGET RETURN 0 if you don't want to fall in next label.

// '%'
    jmp_pct_ac: ob->stats.ac += (int)(FVAL * ob->stats.ac); return 0;
    jmp_pct_sp: ob->stats.sp += (int)(FVAL * ob->stats.sp); return 0;
    jmp_pct_hp: ob->stats.hp += (int)(FVAL * ob->stats.hp); return 0;
    jmp_pct_wc: ob->stats.wc += (int)(FVAL * ob->stats.wc); return 0;
    jmp_pct_cha: ob->stats.Cha += (int)(FVAL * ob->stats.Cha); return 0;
    jmp_pct_con: ob->stats.Con += (int)(FVAL * ob->stats.Con); return 0;
    jmp_pct_dam: ob->stats.dam += (int)(FVAL * ob->stats.dam); return 0;
    jmp_pct_dex: ob->stats.Dex += (int)(FVAL * ob->stats.Dex); return 0;
    jmp_pct_exp: ob->stats.exp += (int)(FVAL * ob->stats.exp); return 0;
    jmp_pct_int: ob->stats.Int += (int)(FVAL * ob->stats.Int); return 0;
    jmp_pct_pow: ob->stats.Pow += (int)(FVAL * ob->stats.Pow); return 0;
    jmp_pct_str: ob->stats.Str += (int)(FVAL * ob->stats.Str); return 0;
    jmp_pct_wis: ob->stats.Wis += (int)(FVAL * ob->stats.Wis); return 0;
    jmp_pct_food: ob->stats.food += (int)(FVAL * ob->stats.food); return 0;
    jmp_pct_grace: ob->stats.grace += (int)(FVAL * ob->stats.grace); return 0;
    jmp_pct_maxhp: ob->stats.maxhp += (int)(FVAL * ob->stats.maxhp); return 0;
    jmp_pct_maxsp: ob->stats.maxsp += (int)(FVAL * ob->stats.maxsp); return 0;
    jmp_pct_speed: ob->speed += FVAL * ob->speed; return 0;
    jmp_pct_thac0: return 0; // removed
    jmp_pct_thacm: return 0; // removed
    jmp_pct_last_sp: ob->last_sp += (int)(FVAL * ob->last_sp); return 0;
    jmp_pct_last_eat: ob->last_eat += (int)(FVAL * ob->last_eat); return 0;
    jmp_pct_maxgrace: ob->stats.maxgrace += (int)(FVAL * ob->stats.maxgrace); return 0;
    jmp_pct_last_heal: ob->last_heal += (int)(FVAL * ob->last_heal); return 0;
    jmp_pct_last_grace: ob->last_grace += (int)(FVAL * ob->last_grace); return 0;
    jmp_pct_deflect_missile: ob->deflect_missile += (int)(FVAL * ob->deflect_missile); return 0;
    jmp_pct_deflect_castable: ob->deflect_castable += (int)(FVAL * ob->deflect_castable); return 0;

// '+'
    jmp_add_ac: ob->stats.ac += IVAL; return 0;
    jmp_add_hp: ob->stats.hp += IVAL; return 0;
    jmp_add_sp: ob->stats.sp += IVAL; return 0;
    jmp_add_wc: ob->stats.wc += IVAL; return 0;
    jmp_add_cha: ob->stats.Cha += IVAL; return 0;
    jmp_add_con: ob->stats.Con += IVAL; return 0;
    jmp_add_dam: ob->stats.dam += IVAL; return 0;
    jmp_add_dex: ob->stats.Dex += IVAL; return 0;
    jmp_add_exp: ob->stats.exp += IVAL; return 0;
    jmp_add_int: ob->stats.Int += IVAL; return 0;
    jmp_add_pow: ob->stats.Pow += IVAL; return 0;
    jmp_add_str: ob->stats.Str += IVAL; return 0;
    jmp_add_wis: ob->stats.Wis += IVAL; return 0;
    jmp_add_food: ob->stats.food += IVAL; return 0;
    jmp_add_grace: ob->stats.grace += IVAL; return 0;
    jmp_add_speed: ob->speed += FVAL; return 0;
    jmp_add_thac0: return 0; // ignore
    jmp_add_thacm: return 0; // ignore
    jmp_add_maxhp: ob->stats.maxhp += IVAL; return 0;
    jmp_add_maxsp: ob->stats.maxsp += IVAL; return 0;
    jmp_add_last_sp: ob->last_sp += IVAL; return 0;
    jmp_add_last_eat: ob->last_eat += IVAL; return 0;
    jmp_add_last_grace: ob->last_grace += IVAL; return 0;
    jmp_add_deflect_castable: ob->deflect_castable += IVAL; return 0;
    jmp_add_deflect_missile: ob->deflect_missile += IVAL; return 0;

    jmp_add_abilities:
        if (!val)
        {
            LOG(llevInfo, "Info: parse_cmd(): +abilities without val\n");
            return -1;
        }
        ob->abilities = link_treasurelists(ob->abilities, val, OBJLNK_FLAG_REF);
        return 0;

    jmp_add_randomitems:
        if (!val)
        {
            LOG(llevInfo, "Info: parse_cmd(): +randomitems without value\n");
            return -1;
        }
        ob->randomitems = link_treasurelists(ob->randomitems, val, OBJLNK_FLAG_REF);
        return 0;

// '+resist_'
    jmp_add_resist_slash: ob->resist[ATNR_SLASH] += IVAL; return 0;
    jmp_add_resist_cleave: ob->resist[ATNR_CLEAVE] += IVAL; return 0;
    jmp_add_resist_pierce: ob->resist[ATNR_PIERCE] += IVAL; return 0;
    jmp_add_resist_impact: ob->resist[ATNR_IMPACT] += IVAL; return 0;
    jmp_add_resist_cold: ob->resist[ATNR_COLD] += IVAL; return 0;
    jmp_add_resist_fire: ob->resist[ATNR_FIRE] += IVAL; return 0;
    jmp_add_resist_acid: ob->resist[ATNR_ACID] += IVAL; return 0;
    jmp_add_resist_poison: ob->resist[ATNR_POISON] += IVAL; return 0;
    jmp_add_resist_electricity: ob->resist[ATNR_ELECTRICITY] += IVAL; return 0;
    jmp_add_resist_fear: ob->resist[ATNR_FEAR] += IVAL; return 0;
    jmp_add_resist_slow: ob->resist[ATNR_SLOW] += IVAL; return 0;
    jmp_add_resist_chaos: ob->resist[ATNR_CHAOS] += IVAL; return 0;
    jmp_add_resist_death: ob->resist[ATNR_DEATH] += IVAL; return 0;
    jmp_add_resist_drain: ob->resist[ATNR_DRAIN] += IVAL; return 0;
    jmp_add_resist_light: ob->resist[ATNR_LIGHT] += IVAL; return 0;
    jmp_add_resist_snare: ob->resist[ATNR_SNARE] += IVAL; return 0;
    jmp_add_resist_sonic: ob->resist[ATNR_SONIC] += IVAL; return 0;
    jmp_add_resist_aether: ob->resist[ATNR_AETHER] += IVAL; return 0;
    jmp_add_resist_nether: ob->resist[ATNR_NETHER] += IVAL; return 0;
    jmp_add_resist_shadow: ob->resist[ATNR_SHADOW] += IVAL; return 0;
    jmp_add_resist_psionic: ob->resist[ATNR_PSIONIC] += IVAL; return 0;
    jmp_add_resist_godpower: ob->resist[ATNR_GODPOWER] += IVAL; return 0;
    jmp_add_resist_internal: ob->resist[ATNR_INTERNAL] += IVAL; return 0;
    jmp_add_resist_paralyze: ob->resist[ATNR_PARALYZE] += IVAL; return 0;
    jmp_add_resist_confusion: ob->resist[ATNR_CONFUSION] += IVAL; return 0;
    jmp_add_resist_depletion: ob->resist[ATNR_DEPLETION] += IVAL; return 0;
    jmp_add_resist_lifesteal: ob->resist[ATNR_LIFESTEAL] += IVAL; return 0;
    jmp_add_resist_corruption: ob->resist[ATNR_CORRUPTION] += IVAL; return 0;
    jmp_add_resist_channelling: ob->resist[ATNR_CHANNELLING] += IVAL; return 0;
    jmp_add_resist_weaponmagic: ob->resist[ATNR_WEAPONMAGIC] += IVAL; return 0;
    jmp_add_resist_cancellation: ob->resist[ATNR_CANCELLATION] += IVAL; return 0;
    jmp_add_resist_countermagic: ob->resist[ATNR_COUNTERMAGIC] += IVAL; return 0;

// '+attack_'
    jmp_add_attack_slash: ob->attack[ATNR_SLASH] += IVAL; return 0;
    jmp_add_attack_cleave: ob->attack[ATNR_CLEAVE] += IVAL; return 0;
    jmp_add_attack_pierce: ob->attack[ATNR_PIERCE] += IVAL; return 0;
    jmp_add_attack_impact: ob->attack[ATNR_IMPACT] += IVAL; return 0;
    jmp_add_attack_cold: ob->attack[ATNR_COLD] += IVAL; return 0;
    jmp_add_attack_fire: ob->attack[ATNR_FIRE] += IVAL; return 0;
    jmp_add_attack_acid: ob->attack[ATNR_ACID] += IVAL; return 0;
    jmp_add_attack_poison: ob->attack[ATNR_POISON] += IVAL; return 0;
    jmp_add_attack_electricity: ob->attack[ATNR_ELECTRICITY] += IVAL; return 0;
    jmp_add_attack_fear: ob->attack[ATNR_FEAR] += IVAL; return 0;
    jmp_add_attack_slow: ob->attack[ATNR_SLOW] += IVAL; return 0;
    jmp_add_attack_chaos: ob->attack[ATNR_CHAOS] += IVAL; return 0;
    jmp_add_attack_death: ob->attack[ATNR_DEATH] += IVAL; return 0;
    jmp_add_attack_drain: ob->attack[ATNR_DRAIN] += IVAL; return 0;
    jmp_add_attack_light: ob->attack[ATNR_LIGHT] += IVAL; return 0;
    jmp_add_attack_snare: ob->attack[ATNR_SNARE] += IVAL; return 0;
    jmp_add_attack_sonic: ob->attack[ATNR_SONIC] += IVAL; return 0;
    jmp_add_attack_aether: ob->attack[ATNR_AETHER] += IVAL; return 0;
    jmp_add_attack_nether: ob->attack[ATNR_NETHER] += IVAL; return 0;
    jmp_add_attack_shadow: ob->attack[ATNR_SHADOW] += IVAL; return 0;
    jmp_add_attack_psionic: ob->attack[ATNR_PSIONIC] += IVAL; return 0;
    jmp_add_attack_godpower: ob->attack[ATNR_GODPOWER] += IVAL; return 0;
    jmp_add_attack_internal: ob->attack[ATNR_INTERNAL] += IVAL; return 0;
    jmp_add_attack_paralyze: ob->attack[ATNR_PARALYZE] += IVAL; return 0;
    jmp_add_attack_confusion: ob->attack[ATNR_CONFUSION] += IVAL; return 0;
    jmp_add_attack_depletion: ob->attack[ATNR_DEPLETION] += IVAL; return 0;
    jmp_add_attack_lifesteal: ob->attack[ATNR_LIFESTEAL] += IVAL; return 0;
    jmp_add_attack_corruption: ob->attack[ATNR_CORRUPTION] += IVAL; return 0;
    jmp_add_attack_channelling: ob->attack[ATNR_CHANNELLING] += IVAL; return 0;
    jmp_add_attack_weaponmagic: ob->attack[ATNR_WEAPONMAGIC] += IVAL; return 0;
    jmp_add_attack_cancellation: ob->attack[ATNR_CANCELLATION] += IVAL; return 0;
    jmp_add_attack_countermagic: ob->attack[ATNR_COUNTERMAGIC] += IVAL; return 0;

// 'a'
    jmp_ac: ob->stats.ac = IVAL; return 0;
    jmp_arch:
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
                if (!insert_ob_in_ob(tmp, ob))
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

    jmp_amask:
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
            LOG(llevMapbug, "MAPBUG: parse_cmd(): amask is already set, cancel %s %s.\n", cmd, val);
            return -1;
        }

        if (!(obX->amask_art = find_artifact(val)))
            LOG(llevMapbug, "MAPBUG: parse_cmd(): amask->find_artifact(): unknown artifact %s.\n", val);
        // todo is return -1; here not better
        return 0;

    jmp_applied: SET_OR_CLEAR_FLAG(ob, FLAG_APPLIED , IVAL); return 0;
    jmp_attack_slash: ob->attack[ATNR_SLASH] = IVAL; return 0;
    jmp_attack_cleave: ob->attack[ATNR_CLEAVE] = IVAL; return 0;
    jmp_attack_pierce: ob->attack[ATNR_PIERCE] = IVAL; return 0;
    jmp_attack_impact: ob->attack[ATNR_IMPACT] = IVAL; return 0;
    jmp_attack_cold: ob->attack[ATNR_COLD] = IVAL; return 0;
    jmp_attack_fire: ob->attack[ATNR_FIRE] = IVAL; return 0;
    jmp_attack_acid: ob->attack[ATNR_ACID] = IVAL; return 0;
    jmp_attack_poison: ob->attack[ATNR_POISON] = IVAL; return 0;
    jmp_attack_electricity: ob->attack[ATNR_ELECTRICITY] = IVAL; return 0;
    jmp_attack_fear: ob->attack[ATNR_FEAR] = IVAL; return 0;
    jmp_attack_slow: ob->attack[ATNR_SLOW] = IVAL; return 0;
    jmp_attack_chaos: ob->attack[ATNR_CHAOS] = IVAL; return 0;
    jmp_attack_death: ob->attack[ATNR_DEATH] = IVAL; return 0;
    jmp_attack_drain: ob->attack[ATNR_DRAIN] = IVAL; return 0;
    jmp_attack_light: ob->attack[ATNR_LIGHT] = IVAL; return 0;
    jmp_attack_snare: ob->attack[ATNR_SNARE] = IVAL; return 0;
    jmp_attack_sonic: ob->attack[ATNR_SONIC] = IVAL; return 0;
    jmp_attack_aether: ob->attack[ATNR_AETHER] = IVAL; return 0;
    jmp_attack_nether: ob->attack[ATNR_NETHER] = IVAL; return 0;
    jmp_attack_shadow: ob->attack[ATNR_SHADOW] = IVAL; return 0;
    jmp_attack_psionic: ob->attack[ATNR_PSIONIC] = IVAL; return 0;
    jmp_attack_godpower: ob->attack[ATNR_GODPOWER] = IVAL; return 0;
    jmp_attack_internal: ob->attack[ATNR_INTERNAL] = IVAL; return 0;
    jmp_attack_paralyze: ob->attack[ATNR_PARALYZE] = IVAL; return 0;
    jmp_attack_confusion: ob->attack[ATNR_CONFUSION] = IVAL; return 0;
    jmp_attack_depletion: ob->attack[ATNR_DEPLETION] = IVAL; return 0;
    jmp_attack_lifesteal: ob->attack[ATNR_LIFESTEAL] = IVAL; return 0;
    jmp_attack_corruption: ob->attack[ATNR_CORRUPTION] = IVAL; return 0;
    jmp_attack_channelling: ob->attack[ATNR_CHANNELLING] = IVAL; return 0;
    jmp_attack_weaponmagic: ob->attack[ATNR_WEAPONMAGIC] = IVAL; return 0;
    jmp_attack_cancellation: ob->attack[ATNR_CANCELLATION] = IVAL; return 0;
    jmp_attack_countermagic: ob->attack[ATNR_COUNTERMAGIC] = IVAL; return 0;
    jmp_abilities:
        if (!val)
        {
            LOG(llevInfo, "Info: parse_cmd(): abilities without value\n");
            return -1;
        }
        ob->abilities = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
        return 0;

    jmp_animation:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): animation without val.\n");
            return -1;
        }
        ob->animation_id = VAL("NONE") ? 0 : find_animation(val);
        return 0;

    jmp_anim_speed: ob->anim_speed = IVAL; return 0;
    jmp_allowsview: SET_OR_CLEAR_FLAG(ob, FLAG_ALLOWSVIEW , IVAL); return 0;

// 'b'
    jmp_buffed: ob->buffed = IVAL; return 0;
    jmp_berserk: SET_OR_CLEAR_FLAG(ob, FLAG_BERSERK , IVAL); return 0;
    jmp_blocksview: SET_OR_CLEAR_FLAG(ob, FLAG_BLOCKSVIEW , IVAL); return 0;
    jmp_been_applied: SET_OR_CLEAR_FLAG(ob, FLAG_BEEN_APPLIED , IVAL); return 0;
    jmp_block_movement: ob->block_movement = IVAL; return 0;

// 'c'
    jmp_cha: ob->stats.Cha = IVAL; return 0;
    jmp_con: ob->stats.Con = IVAL; return 0;
    jmp_corpse: SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE , IVAL); return 0;
    jmp_cursed: SET_OR_CLEAR_FLAG(ob, FLAG_CURSED , IVAL); return 0;
    jmp_can_roll: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_ROLL , IVAL); return 0;
    jmp_changing: SET_OR_CLEAR_FLAG(ob, FLAG_CHANGING , IVAL); return 0;
    jmp_confused: SET_OR_CLEAR_FLAG(ob, FLAG_CONFUSED , IVAL); return 0;
    jmp_can_stack: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_STACK , IVAL); return 0; // see end fixes
    jmp_connected:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): connected without val.\n");
            return -1;
        }
        add_button_links(ob, ob->map, val);
        return 0;

    jmp_container: ob->weight_limit = IVAL; return 0;
    jmp_cursed_perm: SET_OR_CLEAR_FLAG(ob, FLAG_PERM_CURSED , IVAL); return 0;
    jmp_can_use_ring: SET_OR_CLEAR_FLAG(ob, FLAG_USE_RING , IVAL); return 0;
    jmp_can_open_door: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_OPEN_DOOR , IVAL); return 0;
    jmp_can_pass_thru: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_PASS_THRU , IVAL); return 0;
    jmp_corpse_forced: SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE_FORCED , IVAL); return 0;
    jmp_can_use_armour: SET_OR_CLEAR_FLAG(ob, FLAG_USE_ARMOUR , IVAL); return 0;
    jmp_can_use_weapon: SET_OR_CLEAR_FLAG(ob, FLAG_USE_WEAPON , IVAL); return 0;
    jmp_can_see_in_dark: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_IN_DARK , IVAL); return 0;
    jmp_can_reflect_missile: SET_OR_CLEAR_FLAG(ob, FLAG_REFL_MISSILE , IVAL); return 0;
    jmp_can_reflect_castable: SET_OR_CLEAR_FLAG(ob, FLAG_REFL_CASTABLE , IVAL); return 0;

// 'd'
    jmp_dam: ob->stats.dam = IVAL; return 0;
    jmp_dex: ob->stats.Dex = IVAL; return 0;
    jmp_damned: SET_OR_CLEAR_FLAG(ob, FLAG_DAMNED , IVAL); return 0;
    jmp_direction: ob->facing = ob->anim_last_facing = ob->direction = IVAL % 9; return 0;
    jmp_damned_perm: SET_OR_CLEAR_FLAG(ob, FLAG_PERM_DAMNED , IVAL); return 0;
    jmp_door_closed: SET_OR_CLEAR_FLAG(ob, FLAG_DOOR_CLOSED , IVAL); return 0;
    jmp_deflect_missile: ob->deflect_missile = IVAL; return 0;
    jmp_deflect_castable: ob->deflect_castable = IVAL; return 0;

// 'e'
    jmp_end:
        if (val) LOG(llevInfo, "INFO: parse_cmd(): invalid chars behind end: %s\n", val);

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

    jmp_exp: ob->stats.exp = IVAL; return 0;
    jmp_egomode: ob->egomode = IVAL; return 0;
    jmp_egoname:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): egoname without val.\n");
            return -1;
        }
        SHSTR_FREE_AND_ADD_STRING(ob->egoname, val);
        return 0;

    jmp_egolock: SET_OR_CLEAR_FLAG(ob, FLAG_EGOLOCK , IVAL); return 0;
    jmp_editor_folder: return 0; // this is needed for editor only, we ignore this here
    jmp_ego:
        if (ob->egomode == 0 && IVAL != 0) ob->egomode = EGOITEM_MODE_UNBOUND;
        return 0;

    jmp_egoclan:
        if (IVAL != 0) ob->egomode = EGOITEM_MODE_CLAN;
        return 0;

    jmp_egobound:
        if (ob->egomode <= 0 && IVAL != 0)
        {
            ob->egomode = EGOITEM_MODE_PLAYER;
            if (ob->name && !ob->egoname) egoitem_old_to_new(ob);
        }
        return 0;

// 'f'
    jmp_face:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): face without val.\n");
            return -1;
        }
        // we really need register here?
        register int _face_ = FindFace(val, 0);
        ob->face = &new_faces[_face_];

        if (!_face_)
            LOG(llevMapbug, "MAPBUG: Object %s - can't find face %s.\n",
                ob->arch ? (ob->arch->name ? ob->arch->name : "<no arch name>") : "<no ->arch>", val);
         return 0;

    jmp_food: ob->stats.food = IVAL; return 0;
    jmp_feared: SET_OR_CLEAR_FLAG(ob, FLAG_FEARED , IVAL); return 0;
    jmp_flying: SET_OR_CLEAR_FLAG(ob, FLAG_FLYING , IVAL); return 0;
    jmp_fly_on: SET_OR_CLEAR_FLAG(ob, FLAG_FLY_ON , IVAL); return 0;
    jmp_fly_off: SET_OR_CLEAR_FLAG(ob, FLAG_FLY_OFF , IVAL); return 0;
    jmp_friendly: SET_OR_CLEAR_FLAG(ob, FLAG_FRIENDLY , IVAL); return 0;

// 'g'
    jmp_grace: ob->stats.grace = IVAL; return 0;
    jmp_glow_radius: ob->glow_radius = IVAL; return 0;

// 'h'
    jmp_hp: ob->stats.hp = IVAL; return 0;
    jmp_hitback: SET_OR_CLEAR_FLAG(ob, FLAG_HITBACK , IVAL); return 0;
    jmp_has_ready_bow: SET_OR_CLEAR_FLAG(ob, FLAG_READY_BOW , IVAL); return 0;
    jmp_has_ready_spell: SET_OR_CLEAR_FLAG(ob, FLAG_READY_SPELL , IVAL); return 0;
    jmp_has_ready_weapon: SET_OR_CLEAR_FLAG(ob, FLAG_READY_WEAPON , IVAL); return 0; // internal player only flag

// 'i'
    jmp_int: ob->stats.Int = IVAL; return 0;
    jmp_inv_face:
    { // we need block here, for the declarations in here
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): inv_face without val.\n");
            return -1;
        }
        // we really need register here?
        register int _face_ = FindFace(val, 0);
        ob->inv_face = &new_faces[_face_];

        if (!_face_)
            LOG(llevMapbug, "MAPBUG: Object %s - can't find inv_face %s.\n",
                ob->arch ? (ob->arch->name ? ob->arch->name : "<no arch name>") : "<no ->arch>", val);
        return 0;
    }
    jmp_item_level: ob->item_level = IVAL; return 0;
    jmp_item_condition: ob->item_condition = IVAL; return 0;
    jmp_item_level_art:
    { // we need block here, for the declarations in here
        /* artifact list token - NEVER USE IN REAL ARCHES OR MAPS */
        int ival_tmp = IVAL;
        /* when we have a artifact which has a min. use level of 10
         * but we give it a mithril armour of default use level 50,
         * we will create artifact mithril armour usable for level 10!
         * this command prevent it
         */
        // ! this is messy, using this also needs define item_level before item_level_art
        if (ival_tmp <= 0) // this is forcing the value!
            ob->item_level = -ival_tmp;
        else if (ival_tmp > ob->item_level)
            ob->item_level = ival_tmp;
        return 0;
    }
    jmp_inv_animation:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): inv_animation without val.\n");
            return -1;
        }
        ob->inv_animation_id = VAL("NONE") ? 0 : find_animation(val);
        return 0;

    jmp_item_race: ob->item_race = IVAL; return 0;
    jmp_item_skill: ob->item_skill = IVAL; return 0;
    jmp_identified: SET_OR_CLEAR_FLAG(ob, FLAG_IDENTIFIED , IVAL); return 0;
    jmp_inv_locked: SET_OR_CLEAR_FLAG(ob, FLAG_INV_LOCKED , IVAL); return 0;
    jmp_invulnerable: SET_OR_CLEAR_FLAG(ob, FLAG_INVULNERABLE , IVAL); return 0;
    jmp_item_quality: ob->item_quality = IVAL; return 0;

// 'is_'
    jmp_is_aged: SET_OR_CLEAR_FLAG(ob, FLAG_IS_AGED , IVAL); return 0;
    jmp_is_dust: SET_OR_CLEAR_FLAG(ob, FLAG_DUST , IVAL); return 0;
    jmp_is_evil: SET_OR_CLEAR_FLAG(ob, FLAG_IS_EVIL , IVAL); return 0;
    jmp_is_good: SET_OR_CLEAR_FLAG(ob, FLAG_IS_GOOD , IVAL); return 0;
    jmp_is_male: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MALE , IVAL); return 0;
    jmp_is_blind: SET_OR_CLEAR_FLAG(ob, FLAG_BLIND , IVAL); return 0;
    jmp_is_hilly: SET_OR_CLEAR_FLAG(ob, FLAG_IS_HILLY , IVAL); return 0;
    jmp_is_named: SET_OR_CLEAR_FLAG(ob, FLAG_IS_NAMED , IVAL); return 0;
    jmp_is_female: SET_OR_CLEAR_FLAG(ob, FLAG_IS_FEMALE , IVAL); return 0;
    jmp_is_missile: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MISSILE , IVAL); return 0;
    jmp_is_neutral: SET_OR_CLEAR_FLAG(ob, FLAG_IS_NEUTRAL , IVAL); return 0;
    jmp_is_thrown: SET_OR_CLEAR_FLAG(ob, FLAG_IS_THROWN , IVAL); return 0;
    jmp_is_traped: SET_OR_CLEAR_FLAG(ob, FLAG_IS_TRAPED , IVAL); return 0;
    jmp_is_wooded: SET_OR_CLEAR_FLAG(ob, FLAG_IS_WOODED , IVAL); return 0;
    jmp_is_magical: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MAGICAL , IVAL); return 0;
    jmp_is_used_up: SET_OR_CLEAR_FLAG(ob, FLAG_IS_USED_UP , IVAL); return 0;
    jmp_is_animated: SET_OR_CLEAR_FLAG(ob, FLAG_ANIMATE , IVAL); return 0; // see end fixes
    jmp_is_assassin: SET_OR_CLEAR_FLAG(ob, FLAG_IS_ASSASSINATION , IVAL); return 0;
    jmp_is_cauldron: SET_OR_CLEAR_FLAG(ob, FLAG_IS_CAULDRON , IVAL); return 0;
    jmp_is_donation: SET_OR_CLEAR_FLAG(ob, FLAG_DONATION_ITEM , IVAL); return 0;
    jmp_is_ethereal: SET_OR_CLEAR_FLAG(ob, FLAG_IS_ETHEREAL , IVAL); return 0;
    jmp_is_turnable: SET_OR_CLEAR_FLAG(ob, FLAG_IS_TURNABLE , IVAL); return 0;
    jmp_is_invisible: SET_OR_CLEAR_FLAG(ob, FLAG_IS_INVISIBLE , IVAL); return 0;

// 'j'

// 'k'
    jmp_known_cursed: SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_CURSED , IVAL); return 0;
    jmp_known_magical: SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_MAGICAL , IVAL); return 0;

// 'l'
    jmp_layer: ob->layer = IVAL; return 0;
    jmp_level: ob->level = IVAL; return 0;
    jmp_last_sp: ob->last_sp = IVAL; return 0;
    jmp_last_eat: ob->last_eat = IVAL; return 0;
    jmp_levitate: SET_OR_CLEAR_FLAG(ob, FLAG_LEVITATE , IVAL); return 0;
    jmp_lifesave: SET_OR_CLEAR_FLAG(ob, FLAG_LIFESAVE , IVAL); return 0;
    jmp_last_heal: ob->last_heal = IVAL; return 0;
    jmp_last_grace: ob->last_grace = IVAL; return 0;
    jmp_lifelinked: SET_OR_CLEAR_FLAG(ob, FLAG_LIFELINKED , IVAL); return 0;

// 'm'
    jmp_magic: ob->magic = IVAL; return 0;
    jmp_masks:
        if (!val)
        {
            LOG(llevInfo, "Info: parse_cmd(): masks without val\n");
            return -1;
        }
        ob->masks = load_mask_list(val);
        return 0;

    jmp_maxhp: ob->stats.maxhp = IVAL; return 0;
    jmp_maxsp: ob->stats.maxsp = IVAL; return 0;
    jmp_material: ob->material = IVAL; return 0;
    jmp_maxgrace: ob->stats.maxgrace = IVAL; return 0;
    jmp_mpart_id: ob->quick_pos |= (((char)IVAL) << 4); return 0;
    jmp_mpart_nr: ob->quick_pos |= (char)IVAL; return 0;
    jmp_max_buffs: ob->max_buffs = IVAL; return 0;
    jmp_material_real: ob->material_real = IVAL; return 0;
    jmp_make_ethereal: SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_ETHEREAL , IVAL); return 0;
    jmp_make_invisible: SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_INVISIBLE , IVAL); return 0;

// 'n'
    jmp_name:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): name without val.\n");
            return -1;
        }

        // when loading maps, we could have a lot items, named first to default arches and then replaced by unique names
        // so we can't check for a possible double name definition
        // if (ob->name) LOG(llevInfo, "INFO: parse_cmd(): name is already %s, overwriting to %s.\n", ob->name, val);

        SHSTR_FREE_AND_ADD_STRING(ob->name, val);
        // we don't handle old egoitems here anymore, we do this when we reach "end" in fix_after_load_always
        return 0;

    jmp_nrof: ob->nrof = LVAL; return 0;
    jmp_no_inv: SET_OR_CLEAR_FLAG(ob, FLAG_NO_INVENTORY , IVAL); return 0;
    jmp_no_pass: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PASS , IVAL); return 0;
    jmp_no_pick: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PICK , IVAL); return 0;
    jmp_no_drop: SET_OR_CLEAR_FLAG(ob, FLAG_NO_DROP , IVAL); return 0;
    jmp_no_save: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SAVE , IVAL); return 0;
    jmp_no_send: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SEND , IVAL); return 0;
    jmp_no_steal: SET_OR_CLEAR_FLAG(ob, FLAG_NO_STEAL , IVAL); return 0;
    jmp_no_spells: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SPELLS , IVAL); return 0;
    jmp_no_attack: SET_OR_CLEAR_FLAG(ob, FLAG_NO_ATTACK , IVAL); return 0;
    jmp_no_prayers: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PRAYERS , IVAL); return 0;
    jmp_no_teleport: SET_OR_CLEAR_FLAG(ob, FLAG_NO_TELEPORT , IVAL); return 0;
    jmp_no_fix_player: SET_OR_CLEAR_FLAG(ob, FLAG_NO_FIX_PLAYER , IVAL); return 0;

// 'o'
    jmp_one_hit: SET_OR_CLEAR_FLAG(ob, FLAG_ONE_HIT , IVAL); return 0;
    jmp_one_drop: SET_OR_CLEAR_FLAG(ob, FLAG_ONE_DROP , IVAL); return 0;
    jmp_other_arch:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): other_arch without val.\n");
            return -1;
        }
        ob->other_arch = find_archetype(val);
        return 0;

    jmp_only_attack: SET_OR_CLEAR_FLAG(ob, FLAG_ONLY_ATTACK , IVAL); return 0;
    jmp_object_int1: ob->enemy_count = IVAL; return 0;
    jmp_object_int2: LOG(llevInfo, "Info: parse_cmd(): ignoring object_int2 (attacked_by_count)\n"); return 0;
    jmp_object_int3: ob->owner_count = IVAL; return 0;
    jmp_obscuresview: SET_OR_CLEAR_FLAG(ob, FLAG_OBSCURESVIEW , IVAL); return 0;

// 'p'
    jmp_pow: ob->stats.Pow = IVAL; return 0;
    jmp_paralyzed: SET_OR_CLEAR_FLAG(ob, FLAG_PARALYZED , IVAL); return 0;
    jmp_pass_thru: SET_OR_CLEAR_FLAG(ob, FLAG_PASS_THRU , IVAL); return 0;
    jmp_proof_phy: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_PHYSICAL , IVAL); return 0;
    jmp_proof_ele: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_ELEMENTAL , IVAL); return 0;
    jmp_proof_mag: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_MAGICAL , IVAL); return 0;
    jmp_proof_sph:SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_SPHERICAL , IVAL); return 0;
    jmp_path_denied: ob->path_denied = IVAL; return 0;
    jmp_player_only: SET_OR_CLEAR_FLAG(ob, FLAG_PLAYER_ONLY , IVAL); return 0;
    jmp_path_attuned: ob->path_attuned = IVAL; return 0;
    jmp_path_repelled: ob->path_repelled = IVAL; return 0;
    jmp_pass_ethereal: SET_OR_CLEAR_FLAG(ob, FLAG_PASS_ETHEREAL , IVAL); return 0;

// 'q'
    jmp_quest_item: SET_OR_CLEAR_FLAG(ob, FLAG_QUEST_ITEM , IVAL); return 0;

// 'r'
    jmp_race:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): race without val.\n");
            return -1;
        }
        SHSTR_FREE_AND_ADD_STRING(ob->race, val);
        return 0;

    jmp_reg_f: SET_OR_CLEAR_FLAG(ob, FLAG_FIGHT_HPREG , IVAL); return 0;
    jmp_rooted: SET_OR_CLEAR_FLAG(ob, FLAG_ROOTED , IVAL); return 0;
    jmp_run_away: ob->run_away = IVAL; return 0;
    jmp_reflecting: SET_OR_CLEAR_FLAG(ob, FLAG_REFLECTING , IVAL); return 0;
    jmp_random_move: SET_OR_CLEAR_FLAG(ob, FLAG_RANDOM_MOVE , IVAL); return 0;
    jmp_randomitems:
        if (!val)
        {
            LOG(llevInfo, "Info: parse_cmd(): randomitems without value\n");
            return -1;
        }
        ob->randomitems = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
        return 0;

    jmp_remove_on_jump: SET_OR_CLEAR_FLAG(ob, FLAG_REMOVE_ON_JUMP , IVAL); return 0;

// 'resist_'
    jmp_resist_slash: ob->resist[ATNR_SLASH] = IVAL; return 0;
    jmp_resist_cleave: ob->resist[ATNR_CLEAVE] = IVAL; return 0;
    jmp_resist_pierce: ob->resist[ATNR_PIERCE] = IVAL; return 0;
    jmp_resist_impact: ob->resist[ATNR_IMPACT] = IVAL; return 0;
    jmp_resist_cold: ob->resist[ATNR_COLD] = IVAL; return 0;
    jmp_resist_fire: ob->resist[ATNR_FIRE] = IVAL; return 0;
    jmp_resist_acid: ob->resist[ATNR_ACID] = IVAL; return 0;
    jmp_resist_poison: ob->resist[ATNR_POISON] = IVAL; return 0;
    jmp_resist_electricity: ob->resist[ATNR_ELECTRICITY] = IVAL; return 0;
    jmp_resist_fear: ob->resist[ATNR_FEAR] = IVAL; return 0;
    jmp_resist_slow: ob->resist[ATNR_SLOW] = IVAL; return 0;
    jmp_resist_chaos: ob->resist[ATNR_CHAOS] = IVAL; return 0;
    jmp_resist_death: ob->resist[ATNR_DEATH] = IVAL; return 0;
    jmp_resist_drain: ob->resist[ATNR_DRAIN] = IVAL; return 0;
    jmp_resist_light: ob->resist[ATNR_LIGHT] = IVAL; return 0;
    jmp_resist_snare: ob->resist[ATNR_SNARE] = IVAL; return 0;
    jmp_resist_sonic: ob->resist[ATNR_SONIC] = IVAL; return 0;
    jmp_resist_aether: ob->resist[ATNR_AETHER] = IVAL; return 0;
    jmp_resist_nether: ob->resist[ATNR_NETHER] = IVAL; return 0;
    jmp_resist_shadow: ob->resist[ATNR_SHADOW] = IVAL; return 0;
    jmp_resist_psionic: ob->resist[ATNR_PSIONIC] = IVAL; return 0;
    jmp_resist_godpower: ob->resist[ATNR_GODPOWER] = IVAL; return 0;
    jmp_resist_internal: ob->resist[ATNR_INTERNAL] = IVAL; return 0;
    jmp_resist_paralyze: ob->resist[ATNR_PARALYZE] = IVAL; return 0;
    jmp_resist_confusion: ob->resist[ATNR_CONFUSION] = IVAL; return 0;
    jmp_resist_depletion: ob->resist[ATNR_DEPLETION] = IVAL; return 0;
    jmp_resist_lifesteal: ob->resist[ATNR_LIFESTEAL] = IVAL; return 0;
    jmp_resist_corruption: ob->resist[ATNR_CORRUPTION] = IVAL; return 0;
    jmp_resist_channelling: ob->resist[ATNR_CHANNELLING] = IVAL; return 0;
    jmp_resist_weaponmagic: ob->resist[ATNR_WEAPONMAGIC] = IVAL; return 0;
    jmp_resist_cancellation: ob->resist[ATNR_CANCELLATION] = IVAL; return 0;
    jmp_resist_countermagic: ob->resist[ATNR_COUNTERMAGIC] = IVAL; return 0;

// 's'
    jmp_sp: ob->stats.sp = IVAL; return 0;
    jmp_str: ob->stats.Str = IVAL; return 0;
    jmp_sleep: SET_OR_CLEAR_FLAG(ob, FLAG_SLEEP , IVAL); return 0;  // LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",ob->name)
    jmp_speed: ob->speed = FVAL; return 0;
    jmp_slowed: SET_OR_CLEAR_FLAG(ob, FLAG_SLOWED , IVAL); return 0;
    jmp_state: ob->state = IVAL; return 0;
    jmp_scared: SET_OR_CLEAR_FLAG(ob, FLAG_SCARED , IVAL); return 0;
    jmp_slaying:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): slaying without val.\n");
            return -1;
        }
        SHSTR_FREE_AND_ADD_STRING(ob->slaying, val);
        return 0;

    jmp_stealth: SET_OR_CLEAR_FLAG(ob, FLAG_STEALTH , IVAL); return 0;
    jmp_subtype: ob->subtype = IVAL; return 0;
    jmp_sentient: SET_OR_CLEAR_FLAG(ob, FLAG_SENTIENT , IVAL); return 0;
    jmp_splitting: SET_OR_CLEAR_FLAG(ob, FLAG_SPLITTING , IVAL); return 0;
    jmp_speed_left: ob->speed_left = FVAL; return 0;
    jmp_stand_still: SET_OR_CLEAR_FLAG(ob, FLAG_STAND_STILL , IVAL); return 0;
    jmp_sys_object: SET_OR_CLEAR_FLAG(ob, FLAG_SYS_OBJECT , IVAL); return 0; // see end fixes
    jmp_surrendered: SET_OR_CLEAR_FLAG(ob, FLAG_SURRENDERED , IVAL); return 0;
    jmp_see_anywhere: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_ANYWHERE , IVAL); return 0;
    jmp_see_invisible: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_INVISIBLE , IVAL); return 0;

// 't'
    jmp_type: ob->type = IVAL; return 0;
    jmp_title:
        if (!val)
        {
            LOG(llevInfo, "INFO: parse_cmd(): title without val.\n");
            return -1;
        }
        SHSTR_FREE_AND_ADD_STRING(ob->title, val);
        return 0;

    jmp_thac0: return 0; // ignore
    jmp_thacm: return 0; // ignore
    jmp_tear_down: SET_OR_CLEAR_FLAG(ob, FLAG_TEAR_DOWN , IVAL); return 0;
    jmp_terrain_flag: ob->terrain_flag = IVAL; return 0;
    jmp_terrain_type: ob->terrain_type = IVAL; return 0;

// 'u'
    jmp_undead: SET_OR_CLEAR_FLAG(ob, FLAG_UNDEAD , IVAL); return 0;
    jmp_unpaid: SET_OR_CLEAR_FLAG(ob, FLAG_UNPAID , IVAL); return 0;
    jmp_unaggressive: SET_OR_CLEAR_FLAG(ob, FLAG_UNAGGRESSIVE , IVAL); return 0;
    jmp_use_dmg_info: SET_OR_CLEAR_FLAG(ob, FLAG_USE_DMG_INFO , IVAL); return 0;
    jmp_unidentifiable: SET_OR_CLEAR_FLAG(ob, FLAG_UNIDENTIFIABLE , IVAL); return 0;

// 'v'
    jmp_value: ob->value = LLVAL; return 0;

// 'w'
    jmp_wc: ob->stats.wc = IVAL; return 0;
    jmp_wis: ob->stats.Wis = IVAL; return 0;
    jmp_weight: ob->weight = IVAL; return 0;
    jmp_walk_on: SET_OR_CLEAR_FLAG(ob, FLAG_WALK_ON , IVAL); return 0;
    jmp_walk_off: SET_OR_CLEAR_FLAG(ob, FLAG_WALK_OFF , IVAL); return 0;
    jmp_weapon_speed:
        ob->weapon_speed = FVAL;
        ob->weapon_speed_left = 0; // doing this here is not best place
        return 0;

    jmp_was_reflected: SET_OR_CLEAR_FLAG(ob, FLAG_WAS_REFLECTED , IVAL); return 0;

// 'x'
    jmp_x:
        ob->x = IVAL;
#ifdef POSITION_DEBUG
        ob->ox = ob->x;
#endif
        return 0;

    jmp_xrays: SET_OR_CLEAR_FLAG(ob, FLAG_XRAYS , IVAL); return 0;

// 'y'
    jmp_y:
        ob->y = IVAL;
#ifdef POSITION_DEBUG
        ob->oy = ob->y;
#endif
        return 0;

// 'z'
    jmp_z:
#ifdef USE_TILESTRETCHER
        ob->z = IVAL;
#ifdef POSITION_DEBUG
        ob->oz = ob->z;
#endif
#endif
        return 0;

// More
    jmp_More:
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

// Object
    jmp_Object:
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
            LOG(llevError, "ERROR: parse_cmd(): Object is already named by %s, cancel %s %s\n", ob->name, cmd, val);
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


// we return 1 when we have a valid end
// for "More" we have now opX.mpart we can toogle to 1 for multipart
// we return 0, when we have other valid cmd
// we "return" -1 for errors, but all critical errors should shutdown server before
// so we mainly return -1 for non valid cmd, most loading code should ignore this (handled by parse_line)
// but c_wiz.c CreateObject() wants to react on this situation

// handling all around msg and endmsg is done in parse_line
// parse_line don't send empty cmd or empty val, if they are not NULL, they have at least one non \0 char in
/*int parse_cmd_old(char *cmd, char *val, object_t * ob, struct _obX *obX)
{
//#define CMD(x) (strcmp(cmd, x) == 0)
#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define LLVAL atoll(val) // same here
#define FVAL atof(val) // and here

    char *pos;
    int error = 0;
    if (!cmd)
    {
        LOG(llevError, "ERROR: parse_cmd(): called with no cmd.\n");
        return -1;
    }
// %
    else if (*cmd == '%')
    {
        pos = cmd + 1;
        if (cmp(pos, "ac")) ob->stats.ac += (int)(FVAL * ob->stats.ac);
        else if (cmp(pos, "sp")) ob->stats.sp += (int)(FVAL * ob->stats.sp);
        else if (cmp(pos, "hp")) ob->stats.hp += (int)(FVAL * ob->stats.hp);
        else if (cmp(pos, "wc")) ob->stats.wc += (int)(FVAL * ob->stats.wc);
        else if (cmp(pos, "cha")) ob->stats.Cha += (int)(FVAL * ob->stats.Cha);
        else if (cmp(pos, "con")) ob->stats.Con += (int)(FVAL * ob->stats.Con);
        else if (cmp(pos, "dam")) ob->stats.dam += (int)(FVAL * ob->stats.dam);
        else if (cmp(pos, "dex")) ob->stats.Dex += (int)(FVAL * ob->stats.Dex);
        else if (cmp(pos, "exp")) ob->stats.exp += (int)(FVAL * ob->stats.exp);
        else if (cmp(pos, "int")) ob->stats.Int += (int)(FVAL * ob->stats.Int);
        else if (cmp(pos, "pow")) ob->stats.Pow += (int)(FVAL * ob->stats.Pow);
        else if (cmp(pos, "str")) ob->stats.Str += (int)(FVAL * ob->stats.Str);
        else if (cmp(pos, "wis")) ob->stats.Wis += (int)(FVAL * ob->stats.Wis);
        else if (cmp(pos, "food")) ob->stats.food += (int)(FVAL * ob->stats.food);
        else if (cmp(pos, "grace")) ob->stats.grace += (int)(FVAL * ob->stats.grace);
        else if (cmp(pos, "maxhp")) ob->stats.maxhp += (int)(FVAL * ob->stats.maxhp);
        else if (cmp(pos, "maxsp")) ob->stats.maxsp += (int)(FVAL * ob->stats.maxsp);
        else if (cmp(pos, "speed")) ob->speed += FVAL * ob->speed;
        else if (cmp(pos, "thac0")); // removed
        else if (cmp(pos, "thacm")); // removed
        else if (cmp(pos, "last_sp")) ob->last_sp += (int)(FVAL * ob->last_sp);
        else if (cmp(pos, "last_eat")) ob->last_eat += (int)(FVAL * ob->last_eat);
        else if (cmp(pos, "maxgrace")) ob->stats.maxgrace += (int)(FVAL * ob->stats.maxgrace);
        else if (cmp(pos, "last_heal")) ob->last_heal += (int)(FVAL * ob->last_heal);
        else if (cmp(pos, "last_grace")) ob->last_grace += (int)(FVAL * ob->last_grace);
        else if (cmp(pos, "deflect_missile")) ob->deflect_missile += (int)(FVAL * ob->deflect_missile);
        else if (cmp(pos, "deflect_castable")) ob->deflect_castable += (int)(FVAL * ob->deflect_castable);
        else error = -1;
    }
// +
    else if (*cmd == '+')
    {
        pos = cmd + 1;
        if (cmp(pos, "ac")) ob->stats.ac += IVAL;
        else if (cmp(pos, "hp")) ob->stats.hp += IVAL;
        else if (cmp(pos, "sp")) ob->stats.sp += IVAL;
        else if (cmp(pos, "wc")) ob->stats.wc += IVAL;
        else if (cmp(pos, "cha")) ob->stats.Cha += IVAL;
        else if (cmp(pos, "con")) ob->stats.Con += IVAL;
        else if (cmp(pos, "dam")) ob->stats.dam += IVAL;
        else if (cmp(pos, "dex")) ob->stats.Dex += IVAL;
        else if (cmp(pos, "exp")) ob->stats.exp += IVAL;
        else if (cmp(pos, "int")) ob->stats.Int += IVAL;
        else if (cmp(pos, "pow")) ob->stats.Pow += IVAL;
        else if (cmp(pos, "str")) ob->stats.Str += IVAL;
        else if (cmp(pos, "wis")) ob->stats.Wis += IVAL;
        else if (cmp(pos, "food")) ob->stats.food += IVAL;
        else if (cmp(pos, "grace")) ob->stats.grace += IVAL;
        else if (cmp(pos, "speed")) ob->speed += FVAL;
        else if (cmp(pos, "thac0")); // removed
        else if (cmp(pos, "thacm")); // removed
        else if (cmp(pos, "maxhp")) ob->stats.maxhp += IVAL;
        else if (cmp(pos, "maxsp")) ob->stats.maxsp += IVAL;
        else if (cmp(pos, "last_sp")) ob->last_sp += IVAL;
        else if (cmp(pos, "last_eat")) ob->last_eat += IVAL;
        else if (cmp(pos, "maxgrace")) ob->stats.maxgrace += IVAL;
        else if (cmp(pos, "last_heal")) ob->last_heal += IVAL;
        else if (cmp(pos, "abilities"))
        {
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): +abilities without val\n");
                return -1;
            }
            ob->abilities = link_treasurelists(ob->abilities, val, OBJLNK_FLAG_REF);
        }
        else if (cmp(pos, "last_grace")) ob->last_grace += IVAL;
        else if (cmp(pos, "randomitems"))
        {
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): +randomitems without value\n");
                return -1;
            }
            ob->randomitems = link_treasurelists(ob->randomitems, val, OBJLNK_FLAG_REF);
        }
        else if (cmp(pos, "deflect_castable")) ob->deflect_castable += IVAL;
        else if (cmp(pos, "deflect_missile")) ob->deflect_missile += IVAL;

        else if (cmpX(pos, "resist_", 7))
        {
            pos += 7;
            // I try here first ph, than elemental, than other, perhaps some more speed?
            if (cmp(pos, "slash")) ob->resist[ATNR_SLASH] += IVAL;
            else if (cmp(pos, "cleave")) ob->resist[ATNR_CLEAVE] += IVAL;
            else if (cmp(pos, "pierce")) ob->resist[ATNR_PIERCE] += IVAL;
            else if (cmp(pos, "impact")) ob->resist[ATNR_IMPACT] += IVAL;
            else if (cmp(pos, "cold")) ob->resist[ATNR_COLD] += IVAL;
            else if (cmp(pos, "fire")) ob->resist[ATNR_FIRE] += IVAL;
            else if (cmp(pos, "acid")) ob->resist[ATNR_ACID] += IVAL;
            else if (cmp(pos, "poison")) ob->resist[ATNR_POISON] += IVAL;
            else if (cmp(pos, "electricity")) ob->resist[ATNR_ELECTRICITY] += IVAL;
            else if (cmp(pos, "fear")) ob->resist[ATNR_FEAR] += IVAL;
            else if (cmp(pos, "slow")) ob->resist[ATNR_SLOW] += IVAL;
            else if (cmp(pos, "chaos")) ob->resist[ATNR_CHAOS] += IVAL;
            else if (cmp(pos, "death")) ob->resist[ATNR_DEATH] += IVAL;
            else if (cmp(pos, "drain")) ob->resist[ATNR_DRAIN] += IVAL;
            else if (cmp(pos, "light")) ob->resist[ATNR_LIGHT] += IVAL;
            else if (cmp(pos, "snare")) ob->resist[ATNR_SNARE] += IVAL;
            else if (cmp(pos, "sonic")) ob->resist[ATNR_SONIC] += IVAL;
            else if (cmp(pos, "aether")) ob->resist[ATNR_AETHER] += IVAL;
            else if (cmp(pos, "nether")) ob->resist[ATNR_NETHER] += IVAL;
            else if (cmp(pos, "shadow")) ob->resist[ATNR_SHADOW] += IVAL;
            else if (cmp(pos, "psionic")) ob->resist[ATNR_PSIONIC] += IVAL;
            else if (cmp(pos, "godpower")) ob->resist[ATNR_GODPOWER] += IVAL;
            else if (cmp(pos, "internal")) ob->resist[ATNR_INTERNAL] += IVAL;
            else if (cmp(pos, "paralyze")) ob->resist[ATNR_PARALYZE] += IVAL;
            else if (cmp(pos, "confusion")) ob->resist[ATNR_CONFUSION] += IVAL;
            else if (cmp(pos, "depletion")) ob->resist[ATNR_DEPLETION] += IVAL;
            else if (cmp(pos, "lifesteal")) ob->resist[ATNR_LIFESTEAL] += IVAL;
            else if (cmp(pos, "corruption")) ob->resist[ATNR_CORRUPTION] += IVAL;
            else if (cmp(pos, "channelling")) ob->resist[ATNR_CHANNELLING] += IVAL;
            else if (cmp(pos, "weaponmagic")) ob->resist[ATNR_WEAPONMAGIC] += IVAL;
            else if (cmp(pos, "cancellation")) ob->resist[ATNR_CANCELLATION] += IVAL;
            else if (cmp(pos, "countermagic")) ob->resist[ATNR_COUNTERMAGIC] += IVAL;
            else error = -1;
        }
        else if (cmpX(pos, "attack_", 7))
        {
            pos += 7;
            // I try here first ph, than elemental, than other, perhaps some more speed?
            if (cmp(pos, "slash")) ob->attack[ATNR_SLASH] += IVAL;
            else if (cmp(pos, "cleave")) ob->attack[ATNR_CLEAVE] += IVAL;
            else if (cmp(pos, "pierce")) ob->attack[ATNR_PIERCE] += IVAL;
            else if (cmp(pos, "impact")) ob->attack[ATNR_IMPACT] += IVAL;
            else if (cmp(pos, "cold")) ob->attack[ATNR_COLD] += IVAL;
            else if (cmp(pos, "fire")) ob->attack[ATNR_FIRE] += IVAL;
            else if (cmp(pos, "acid")) ob->attack[ATNR_ACID] += IVAL;
            else if (cmp(pos, "poison")) ob->attack[ATNR_POISON] += IVAL;
            else if (cmp(pos, "electricity")) ob->attack[ATNR_ELECTRICITY] += IVAL;
            else if (cmp(pos, "fear")) ob->attack[ATNR_FEAR] += IVAL;
            else if (cmp(pos, "slow")) ob->attack[ATNR_SLOW] += IVAL;
            else if (cmp(pos, "chaos")) ob->attack[ATNR_CHAOS] += IVAL;
            else if (cmp(pos, "death")) ob->attack[ATNR_DEATH] += IVAL;
            else if (cmp(pos, "drain")) ob->attack[ATNR_DRAIN] += IVAL;
            else if (cmp(pos, "light")) ob->attack[ATNR_LIGHT] += IVAL;
            else if (cmp(pos, "snare")) ob->attack[ATNR_SNARE] += IVAL;
            else if (cmp(pos, "sonic")) ob->attack[ATNR_SONIC] += IVAL;
            else if (cmp(pos, "aether")) ob->attack[ATNR_AETHER] += IVAL;
            else if (cmp(pos, "nether")) ob->attack[ATNR_NETHER] += IVAL;
            else if (cmp(pos, "shadow")) ob->attack[ATNR_SHADOW] += IVAL;
            else if (cmp(pos, "psionic")) ob->attack[ATNR_PSIONIC] += IVAL;
            else if (cmp(pos, "godpower")) ob->attack[ATNR_GODPOWER] += IVAL;
            else if (cmp(pos, "internal")) ob->attack[ATNR_INTERNAL] += IVAL;
            else if (cmp(pos, "paralyze")) ob->attack[ATNR_PARALYZE] += IVAL;
            else if (cmp(pos, "confusion")) ob->attack[ATNR_CONFUSION] += IVAL;
            else if (cmp(pos, "depletion")) ob->attack[ATNR_DEPLETION] += IVAL;
            else if (cmp(pos, "lifesteal")) ob->attack[ATNR_LIFESTEAL] += IVAL;
            else if (cmp(pos, "corruption")) ob->attack[ATNR_CORRUPTION] += IVAL;
            else if (cmp(pos, "channelling")) ob->attack[ATNR_CHANNELLING] += IVAL;
            else if (cmp(pos, "weaponmagic")) ob->attack[ATNR_WEAPONMAGIC] += IVAL;
            else if (cmp(pos, "cancellation")) ob->attack[ATNR_CANCELLATION] += IVAL;
            else if (cmp(pos, "countermagic")) ob->attack[ATNR_COUNTERMAGIC] += IVAL;
            else error = -1;
        }
        else error = -1;
    }
// a
    else if (*cmd == 'a')
    {
        pos = cmd + 1;
        if (cmp(pos, "c")) ob->stats.ac = IVAL;
        else if (cmp(pos, "rch"))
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
                    if (!insert_ob_in_ob(tmp, ob))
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
        }
        else if (cmp(pos, "mask"))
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
                LOG(llevMapbug, "MAPBUG: parse_cmd(): amask is already set, cancel %s %s.\n", cmd, val);
                return -1;
            }

            if (!(obX->amask_art = find_artifact(val)))
                LOG(llevMapbug, "MAPBUG: parse_cmd(): amask->find_artifact(): unknown artifact %s.\n", val);
        }
        else if (cmp(pos, "pplied")) SET_OR_CLEAR_FLAG(ob, FLAG_APPLIED , IVAL);
        else if (cmpX(pos , "ttack_", 6))
        {
            pos += 6;
            // I try here first ph, than elemental, than other, perhaps some more speed?
            if (cmp(pos, "slash")) ob->attack[ATNR_SLASH] = IVAL;
            else if (cmp(pos, "cleave")) ob->attack[ATNR_CLEAVE] = IVAL;
            else if (cmp(pos, "pierce")) ob->attack[ATNR_PIERCE] = IVAL;
            else if (cmp(pos, "impact")) ob->attack[ATNR_IMPACT] = IVAL;
            else if (cmp(pos, "cold")) ob->attack[ATNR_COLD] = IVAL;
            else if (cmp(pos, "fire")) ob->attack[ATNR_FIRE] = IVAL;
            else if (cmp(pos, "acid")) ob->attack[ATNR_ACID] = IVAL;
            else if (cmp(pos, "poison")) ob->attack[ATNR_POISON] = IVAL;
            else if (cmp(pos, "electricity")) ob->attack[ATNR_ELECTRICITY] = IVAL;
            else if (cmp(pos, "fear")) ob->attack[ATNR_FEAR] = IVAL;
            else if (cmp(pos, "slow")) ob->attack[ATNR_SLOW] = IVAL;
            else if (cmp(pos, "chaos")) ob->attack[ATNR_CHAOS] = IVAL;
            else if (cmp(pos, "death")) ob->attack[ATNR_DEATH] = IVAL;
            else if (cmp(pos, "drain")) ob->attack[ATNR_DRAIN] = IVAL;
            else if (cmp(pos, "light")) ob->attack[ATNR_LIGHT] = IVAL;
            else if (cmp(pos, "snare")) ob->attack[ATNR_SNARE] = IVAL;
            else if (cmp(pos, "sonic")) ob->attack[ATNR_SONIC] = IVAL;
            else if (cmp(pos, "aether")) ob->attack[ATNR_AETHER] = IVAL;
            else if (cmp(pos, "nether")) ob->attack[ATNR_NETHER] = IVAL;
            else if (cmp(pos, "shadow")) ob->attack[ATNR_SHADOW] = IVAL;
            else if (cmp(pos, "psionic")) ob->attack[ATNR_PSIONIC] = IVAL;
            else if (cmp(pos, "godpower")) ob->attack[ATNR_GODPOWER] = IVAL;
            else if (cmp(pos, "internal")) ob->attack[ATNR_INTERNAL] = IVAL;
            else if (cmp(pos, "paralyze")) ob->attack[ATNR_PARALYZE] = IVAL;
            else if (cmp(pos, "confusion")) ob->attack[ATNR_CONFUSION] = IVAL;
            else if (cmp(pos, "depletion")) ob->attack[ATNR_DEPLETION] = IVAL;
            else if (cmp(pos, "lifesteal")) ob->attack[ATNR_LIFESTEAL] = IVAL;
            else if (cmp(pos, "corruption")) ob->attack[ATNR_CORRUPTION] = IVAL;
            else if (cmp(pos, "channelling")) ob->attack[ATNR_CHANNELLING] = IVAL;
            else if (cmp(pos, "weaponmagic")) ob->attack[ATNR_WEAPONMAGIC] = IVAL;
            else if (cmp(pos, "cancellation")) ob->attack[ATNR_CANCELLATION] = IVAL;
            else if (cmp(pos, "countermagic")) ob->attack[ATNR_COUNTERMAGIC] = IVAL;
            else error = -1;
        }
        else if (cmp(pos, "bilities"))
        {
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): abilities without value\n");
                return -1;
            }
            ob->abilities = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
        }
        else if (cmp(pos, "nimation"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): animation without val.\n");
                return -1;
            }
            ob->animation_id = VAL("NONE") ? 0 : find_animation(val);
        }
        else if (cmp(pos, "nim_speed")) ob->anim_speed = IVAL;
        else if (cmp(pos, "llowsview")) SET_OR_CLEAR_FLAG(ob, FLAG_ALLOWSVIEW , IVAL);
        else if (cmp(pos, "c_add")) ob->stats.ac += IVAL; // we should choose one syntax and deprecate the other
        else if (cmp(pos, "live")) SET_OR_CLEAR_FLAG(ob, FLAG_SENTIENT , IVAL); // deprecated, use sentient
        else error = -1;
    }
// b
    else if (*cmd == 'b')
    {
        pos = cmd + 1;
        if (cmp(pos, "uffed")) ob->buffed = IVAL;
        else if (cmp(pos, "erserk")) SET_OR_CLEAR_FLAG(ob, FLAG_BERSERK , IVAL);
        else if (cmp(pos, "locksview")) SET_OR_CLEAR_FLAG(ob, FLAG_BLOCKSVIEW , IVAL);
        else if (cmp(pos, "een_applied")) SET_OR_CLEAR_FLAG(ob, FLAG_BEEN_APPLIED , IVAL);
        else if (cmp(pos, "lock_movement")) ob->block_movement = IVAL;
        else error = -1;
    }
// c
    else if (*cmd == 'c')
    {
        pos = cmd + 1;
        if (cmp(pos, "ha")) ob->stats.Cha = IVAL;
        else if (cmp(pos, "on")) ob->stats.Con = IVAL;
        else if (cmp(pos, "orpse")) SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE , IVAL);
        else if (cmp(pos, "ursed")) SET_OR_CLEAR_FLAG(ob, FLAG_CURSED , IVAL);
        else if (cmp(pos, "an_roll")) SET_OR_CLEAR_FLAG(ob, FLAG_CAN_ROLL , IVAL);
        else if (cmp(pos, "hanging")) SET_OR_CLEAR_FLAG(ob, FLAG_CHANGING , IVAL);
        else if (cmp(pos, "onfused")) SET_OR_CLEAR_FLAG(ob, FLAG_CONFUSED , IVAL);
        else if (cmp(pos, "an_stack")) SET_OR_CLEAR_FLAG(ob, FLAG_CAN_STACK , IVAL); // see end fixes
        else if (cmp(pos, "onnected"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): connected without val.\n");
                return -1;
            }
            add_button_links(ob, ob->map, val);
        }
        else if (cmp(pos, "ontainer")) ob->weight_limit = IVAL;
        else if (cmp(pos, "ursed_perm")) SET_OR_CLEAR_FLAG(ob, FLAG_PERM_CURSED , IVAL);
        else if (cmp(pos, "an_use_ring")) SET_OR_CLEAR_FLAG(ob, FLAG_USE_RING , IVAL);
        else if (cmp(pos, "an_open_door")) SET_OR_CLEAR_FLAG(ob, FLAG_CAN_OPEN_DOOR , IVAL);
        else if (cmp(pos, "an_pass_thru")) SET_OR_CLEAR_FLAG(ob, FLAG_CAN_PASS_THRU , IVAL);
        else if (cmp(pos, "orpse_forced")) SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE_FORCED , IVAL);
        else if (cmp(pos, "an_use_armour")) SET_OR_CLEAR_FLAG(ob, FLAG_USE_ARMOUR , IVAL);
        else if (cmp(pos, "an_use_weapon")) SET_OR_CLEAR_FLAG(ob, FLAG_USE_WEAPON , IVAL);
        else if (cmp(pos, "an_see_in_dark")) SET_OR_CLEAR_FLAG(ob, FLAG_SEE_IN_DARK , IVAL);
        else if (cmp(pos, "an_reflect_missile")) SET_OR_CLEAR_FLAG(ob, FLAG_REFL_MISSILE , IVAL);
        else if (cmp(pos, "an_reflect_castable")) SET_OR_CLEAR_FLAG(ob, FLAG_REFL_CASTABLE , IVAL);
        else if (cmp(pos, "an_reflect_spell")) SET_OR_CLEAR_FLAG(ob, FLAG_REFL_CASTABLE , IVAL); // deprecated, use can_reflect_castable
        else error = -1;
    }
// d
    else if (*cmd == 'd')
    {
        pos = cmd + 1;
        if (cmp(pos, "am")) ob->stats.dam = IVAL;
        else if (cmp(pos, "ex")) ob->stats.Dex = IVAL;
        else if (cmp(pos, "amned")) SET_OR_CLEAR_FLAG(ob, FLAG_DAMNED , IVAL);
        else if (cmp(pos, "irection")) ob->facing = ob->anim_last_facing = ob->direction = IVAL % 9;
        else if (cmp(pos, "amned_perm")) SET_OR_CLEAR_FLAG(ob, FLAG_PERM_DAMNED , IVAL);
        else if (cmp(pos, "oor_closed")) SET_OR_CLEAR_FLAG(ob, FLAG_DOOR_CLOSED , IVAL);
        else if (cmp(pos, "eflect_missile")) ob->deflect_missile = IVAL;
        else if (cmp(pos, "eflect_castable")) ob->deflect_castable = IVAL;
        else if (cmp(pos, "am_add")) ob->stats.dam += IVAL; // deprecated use +dam
        else if (cmp(pos, "eflect_spell")) ob->deflect_castable = IVAL; // deprecated, use deflect_castable
        else error = -1;
    }
// e
    else if (*cmd == 'e')
    {
        pos = cmd + 1;
        if (cmp(pos, "nd"))
        {
            if (val) LOG(llevInfo, "INFO: parse_cmd(): invalid chars behind end: %s\n", val);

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
        else if (cmp(pos, "xp")) ob->stats.exp = IVAL;
        else if (cmp(pos, "gomode")) ob->egomode = IVAL;
        else if (cmp(pos, "goname"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): egoname without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->egoname, val);
        }
        else if (cmp(pos, "golock")) SET_OR_CLEAR_FLAG(ob, FLAG_EGOLOCK , IVAL);
        else if (cmp(pos, "ditor_folder")); // this is needed for editor only, we ignore this here
        else if (cmp(pos, "go")) // deprecated, use egomode
        {
            if (ob->egomode == 0 && IVAL != 0) ob->egomode = EGOITEM_MODE_UNBOUND;
        }
        else if (cmp(pos, "goclan")) // deprecated, use egomode
        {
            if (IVAL != 0) ob->egomode = EGOITEM_MODE_CLAN;
        }
        else if (cmp(pos, "gobound")) // deprecated, use egomode
        {
            if (ob->egomode <= 0 && IVAL != 0)
            {
                ob->egomode = EGOITEM_MODE_PLAYER;
                if (ob->name && !ob->egoname) egoitem_old_to_new(ob);
            }
        }
        else error = -1;
    }
// f
    else if (*cmd == 'f')
    {
        pos = cmd + 1;
        if (cmp(pos, "ace"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): face without val.\n");
                return -1;
            }
            // we really need register here?
            register int _face_ = FindFace(val, 0);
            ob->face = &new_faces[_face_];

            if (!_face_)
                LOG(llevMapbug, "MAPBUG: Object %s - can't find face %s.\n",
                    ob->arch ? (ob->arch->name ? ob->arch->name : "<no arch name>") : "<no ->arch>", val);
        }
        else if (cmp(pos, "ood")) ob->stats.food = IVAL;
        else if (cmp(pos, "eared")) SET_OR_CLEAR_FLAG(ob, FLAG_FEARED , IVAL);
        else if (cmp(pos, "lying")) SET_OR_CLEAR_FLAG(ob, FLAG_FLYING , IVAL);
        else if (cmp(pos, "ly_on")) SET_OR_CLEAR_FLAG(ob, FLAG_FLY_ON , IVAL);
        else if (cmp(pos, "ly_off")) SET_OR_CLEAR_FLAG(ob, FLAG_FLY_OFF , IVAL);
        else if (cmp(pos, "riendly")) SET_OR_CLEAR_FLAG(ob, FLAG_FRIENDLY , IVAL);
        else error = -1;
    }
// g
    else if (*cmd == 'g')
    {
        pos = cmd + 1;
        if (cmp(pos, "race")) ob->stats.grace = IVAL;
        else if (cmp(pos, "low_radius")) ob->glow_radius = IVAL;
        else error = -1;
    }
// h
    else if (*cmd == 'h')
    {
        pos = cmd + 1;
        if (cmp(pos, "p")) ob->stats.hp = IVAL;
        else if (cmp(pos, "itback")) SET_OR_CLEAR_FLAG(ob, FLAG_HITBACK , IVAL);
        else if (cmp(pos, "as_ready_bow")) SET_OR_CLEAR_FLAG(ob, FLAG_READY_BOW , IVAL);
        else if (cmp(pos, "as_ready_spell")) SET_OR_CLEAR_FLAG(ob, FLAG_READY_SPELL , IVAL);
        else if (cmp(pos, "as_ready_weapon")) SET_OR_CLEAR_FLAG(ob, FLAG_READY_WEAPON , IVAL); // internal player only flag
        else error = -1;
    }
// i
    else if (*cmd == 'i')
    {
        pos = cmd + 1;
        if (cmp(pos, "nt")) ob->stats.Int = IVAL;
        else if (cmp(pos, "nv_face"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): inv_face without val.\n");
                return -1;
            }
            // we really need register here?
            register int _face_ = FindFace(val, 0);
            ob->inv_face = &new_faces[_face_];

            if (!_face_)
                LOG(llevMapbug, "MAPBUG: Object %s - can't find inv_face %s.\n",
                    ob->arch ? (ob->arch->name ? ob->arch->name : "<no arch name>") : "<no ->arch>", val);
        }
        else if (cmp(pos, "tem_level")) ob->item_level = IVAL;
        else if (cmp(pos, "tem_condition")) ob->item_condition = IVAL;
        else if (cmp(pos, "tem_level_art"))
        {
            // artifact list token - NEVER USE IN REAL ARCHES OR MAPS //
            int ival_tmp = IVAL;
            // when we have a artifact which has a min. use level of 10
            // but we give it a mithril armour of default use level 50,
            // we will create artifact mithril armour usable for level 10!
            // this command prevent it
            //
            // ! this is messy, using this also needs define item_level before item_level_art
            if (ival_tmp <= 0) // this is forcing the value!
                ob->item_level = -ival_tmp;
            else if (ival_tmp > ob->item_level)
                ob->item_level = ival_tmp;
        }
        else if (cmp(pos, "nv_animation"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): inv_animation without val.\n");
                return -1;
            }
            ob->inv_animation_id = VAL("NONE") ? 0 : find_animation(val);
        }

        else if (cmp(pos, "tem_race")) ob->item_race = IVAL;
        else if (cmp(pos, "tem_skill")) ob->item_skill = IVAL;
        else if (cmp(pos, "dentified")) SET_OR_CLEAR_FLAG(ob, FLAG_IDENTIFIED , IVAL);
        else if (cmp(pos, "nv_locked")) SET_OR_CLEAR_FLAG(ob, FLAG_INV_LOCKED , IVAL);
        else if (cmp(pos, "nvulnerable")) SET_OR_CLEAR_FLAG(ob, FLAG_INVULNERABLE , IVAL);
        else if (cmp(pos, "tem_quality")) ob->item_quality = IVAL;
        else if (cmpX(pos, "s_", 2))
        {
            pos += 2;
            if (cmp(pos, "aged")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_AGED , IVAL);
            else if (cmp(pos, "dust")) SET_OR_CLEAR_FLAG(ob, FLAG_DUST , IVAL);
            else if (cmp(pos, "evil")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_EVIL , IVAL);
            else if (cmp(pos, "good")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_GOOD , IVAL);
            else if (cmp(pos, "male")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_MALE , IVAL);
            else if (cmp(pos, "blind")) SET_OR_CLEAR_FLAG(ob, FLAG_BLIND , IVAL);
            else if (cmp(pos, "hilly")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_HILLY , IVAL);
            else if (cmp(pos, "named")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_NAMED , IVAL);
            else if (cmp(pos, "female")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_FEMALE , IVAL);
            else if (cmp(pos, "missile")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_MISSILE , IVAL);
            else if (cmp(pos, "neutral")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_NEUTRAL , IVAL);
            else if (cmp(pos, "thrown")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_THROWN , IVAL);
            else if (cmp(pos, "traped")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_TRAPED , IVAL);
            else if (cmp(pos, "wooded")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_WOODED , IVAL);
            else if (cmp(pos, "magical")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_MAGICAL , IVAL);
            else if (cmp(pos, "used_up")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_USED_UP , IVAL);
            else if (cmp(pos, "animated")) SET_OR_CLEAR_FLAG(ob, FLAG_ANIMATE , IVAL); // see end fixes
            else if (cmp(pos, "assassin")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_ASSASSINATION , IVAL);
            else if (cmp(pos, "cauldron")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_CAULDRON , IVAL);
            else if (cmp(pos, "donation")) SET_OR_CLEAR_FLAG(ob, FLAG_DONATION_ITEM , IVAL);
            else if (cmp(pos, "ethereal")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_ETHEREAL , IVAL);
            else if (cmp(pos, "turnable")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_TURNABLE , IVAL);
            else if (cmp(pos, "invisible")) SET_OR_CLEAR_FLAG(ob, FLAG_IS_INVISIBLE , IVAL);
            else error = -1;
        }
        else error = -1;
    }
// j
    else if (*cmd == 'j')
    {
        error = -1;
    }
// k
    else if (*cmd == 'k')
    {
        pos = cmd + 1;
        if (cmp(pos, "nown_cursed")) SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_CURSED , IVAL);
        else if (cmp(pos, "nown_magical")) SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_MAGICAL , IVAL);
        else error = -1;
    }
// l
    else if (*cmd == 'l')
    {
        pos = cmd + 1;
        if (cmp(pos, "ayer")) ob->layer = IVAL;
        else if (cmp(pos, "evel")) ob->level = IVAL;
        else if (cmp(pos, "ast_sp")) ob->last_sp = IVAL;
        else if (cmp(pos, "ast_eat")) ob->last_eat = IVAL;
        else if (cmp(pos, "evitate")) SET_OR_CLEAR_FLAG(ob, FLAG_LEVITATE , IVAL);
        else if (cmp(pos, "ifesave")) SET_OR_CLEAR_FLAG(ob, FLAG_LIFESAVE , IVAL);
        else if (cmp(pos, "ast_heal")) ob->last_heal = IVAL;
        else if (cmp(pos, "ast_grace")) ob->last_grace = IVAL;
        else if (cmp(pos, "ifelinked")) SET_OR_CLEAR_FLAG(ob, FLAG_LIFELINKED , IVAL);
        else if (cmp(pos, "ast_sp_add")) ob->last_sp += IVAL; // deprecated use +last_sp
        else error = -1;
    }
// m
    else if (*cmd == 'm')
    {
        pos = cmd + 1;
        if (cmp(pos, "agic")) ob->magic = IVAL;
        else if (cmp(pos, "asks"))
        {
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): masks without val\n");
                return -1;
            }
            ob->masks = load_mask_list(val);
        }
        else if (cmp(pos, "axhp")) ob->stats.maxhp = IVAL;
        else if (cmp(pos, "axsp")) ob->stats.maxsp = IVAL;
        else if (cmp(pos, "aterial")) ob->material = IVAL;
        else if (cmp(pos, "axgrace")) ob->stats.maxgrace = IVAL;
        else if (cmp(pos, "part_id")) ob->quick_pos |= (((char)IVAL) << 4);
        else if (cmp(pos, "part_nr")) ob->quick_pos |= (char)IVAL;
        else if (cmp(pos, "ax_buffs")) ob->max_buffs = IVAL;
        else if (cmp(pos, "aterial_real")) ob->material_real = IVAL;
        else if (cmp(pos, "ake_ethereal")) SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_ETHEREAL , IVAL);
        else if (cmp(pos, "ake_invisible")) SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_INVISIBLE , IVAL);
        else error = -1;
    }
// n
    else if (*cmd == 'n')
    {
        pos = cmd + 1;
        if (cmp(pos, "ame"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): name without val.\n");
                return -1;
            }

            // when loading maps, we could have a lot items, named first to default arches and then replaced by unique names
            // so we can't check for a possible double name definition
            // if (ob->name) LOG(llevInfo, "INFO: parse_cmd(): name is already %s, overwriting to %s.\n", ob->name, val);

            SHSTR_FREE_AND_ADD_STRING(ob->name, val);
            // we don't handle old egoitems here anymore, we do this when we reach "end" in fix_after_load_always
        }

        else if (cmp(pos, "rof")) ob->nrof = LVAL;
        else if (cmpX(pos, "o_", 2))
        {
            pos += 2;
            if (cmp(pos, "inv")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_INVENTORY , IVAL);
            else if (cmp(pos, "pass")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_PASS , IVAL);
            else if (cmp(pos, "pick")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_PICK , IVAL);
            else if (cmp(pos, "drop")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_DROP , IVAL);
            else if (cmp(pos, "save")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_SAVE , IVAL);
            else if (cmp(pos, "send")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_SEND , IVAL);
            else if (cmp(pos, "steal")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_STEAL , IVAL);
            else if (cmp(pos, "spells")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_SPELLS , IVAL);
            else if (cmp(pos, "attack")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_ATTACK , IVAL);
            else if (cmp(pos, "prayers")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_PRAYERS , IVAL);
            else if (cmp(pos, "teleport")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_TELEPORT , IVAL);
            else if (cmp(pos, "fix_player")) SET_OR_CLEAR_FLAG(ob, FLAG_NO_FIX_PLAYER , IVAL);
            else error = -1;
        }
        else error = -1;
    }
// o
    else if (*cmd == 'o')
    {
        pos = cmd + 1;
        if (cmp(pos, "ne_hit")) SET_OR_CLEAR_FLAG(ob, FLAG_ONE_HIT , IVAL);
        else if (cmp(pos, "ne_drop")) SET_OR_CLEAR_FLAG(ob, FLAG_ONE_DROP , IVAL);
        else if (cmp(pos, "ther_arch"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): other_arch without val.\n");
                return -1;
            }
            ob->other_arch = find_archetype(val);
        }
        else if (cmp(pos, "nly_attack")) SET_OR_CLEAR_FLAG(ob, FLAG_ONLY_ATTACK , IVAL);
        else if (cmp(pos, "bject_int1")) ob->enemy_count = IVAL;
        else if (cmp(pos, "bject_int2")) LOG(llevInfo, "Info: parse_cmd(): ignoring object_int2 (attacked_by_count)\n");
        else if (cmp(pos, "bject_int3")) ob->owner_count = IVAL;
        else if (cmp(pos, "bscuresview")) SET_OR_CLEAR_FLAG(ob, FLAG_OBSCURESVIEW , IVAL);
        else error = -1;
    }
// p
    else if (*cmd == 'p')
    {
        pos = cmd + 1;
        if (cmp(pos, "ow")) ob->stats.Pow = IVAL;
        else if (cmp(pos, "aralyzed")) SET_OR_CLEAR_FLAG(ob, FLAG_PARALYZED , IVAL);
        else if (cmp(pos, "ass_thru")) SET_OR_CLEAR_FLAG(ob, FLAG_PASS_THRU , IVAL);
        else if (cmp(pos, "roof_phy")) SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_PHYSICAL , IVAL);
        else if (cmp(pos, "roof_ele")) SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_ELEMENTAL , IVAL);
        else if (cmp(pos, "roof_mag")) SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_MAGICAL , IVAL);
        else if (cmp(pos, "roof_sph")) SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_SPHERICAL , IVAL);
        else if (cmp(pos, "ath_denied")) ob->path_denied = IVAL;
        else if (cmp(pos, "layer_only")) SET_OR_CLEAR_FLAG(ob, FLAG_PLAYER_ONLY , IVAL);
        else if (cmp(pos, "ath_attuned")) ob->path_attuned = IVAL;
        else if (cmp(pos, "ath_repelled")) ob->path_repelled = IVAL;
        else if (cmp(pos, "ass_ethereal")) SET_OR_CLEAR_FLAG(ob, FLAG_PASS_ETHEREAL , IVAL);
        else error = -1;
    }
// q
    else if (*cmd == 'q')
    {
        pos = cmd + 1;
        if (cmp(pos, "uest_item")) SET_OR_CLEAR_FLAG(ob, FLAG_QUEST_ITEM , IVAL);
        else error = -1;
    }
// r
    else if (*cmd == 'r')
    {
        pos = cmd + 1;
        if (cmp(pos, "ace"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): race without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->race, val);
        }
        else if (cmp(pos, "eg_f")) SET_OR_CLEAR_FLAG(ob, FLAG_FIGHT_HPREG , IVAL);
        else if (cmp(pos, "ooted")) SET_OR_CLEAR_FLAG(ob, FLAG_ROOTED , IVAL);
        else if (cmp(pos, "un_away")) ob->run_away = IVAL;
        else if (cmp(pos, "eflecting")) SET_OR_CLEAR_FLAG(ob, FLAG_REFLECTING , IVAL);
        else if (cmp(pos, "andom_move")) SET_OR_CLEAR_FLAG(ob, FLAG_RANDOM_MOVE , IVAL);
        else if (cmp(pos, "andomitems"))
        {
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): randomitems without value\n");
                return -1;
            }
            ob->randomitems = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
        }
        else if (cmp(pos, "emove_on_jump")) SET_OR_CLEAR_FLAG(ob, FLAG_REMOVE_ON_JUMP , IVAL);

        else if (cmp(pos, "eflect_spell")) SET_OR_CLEAR_FLAG(ob, FLAG_REFL_CASTABLE , IVAL); // deprecated, use can_reflect_castable
        else if (cmp(pos, "eflect_missile")) SET_OR_CLEAR_FLAG(ob, FLAG_REFL_MISSILE , IVAL); // deprecated, use can_reflect_missile

        else if (cmpX(pos, "esist_", 6))
        {
            pos += 6;
            // I try here first ph, than elemental, than other, perhaps some more speed?
            if (cmp(pos, "slash")) ob->resist[ATNR_SLASH] = IVAL;
            else if (cmp(pos, "cleave")) ob->resist[ATNR_CLEAVE] = IVAL;
            else if (cmp(pos, "pierce")) ob->resist[ATNR_PIERCE] = IVAL;
            else if (cmp(pos, "impact")) ob->resist[ATNR_IMPACT] = IVAL;
            else if (cmp(pos, "cold")) ob->resist[ATNR_COLD] = IVAL;
            else if (cmp(pos, "fire")) ob->resist[ATNR_FIRE] = IVAL;
            else if (cmp(pos, "acid")) ob->resist[ATNR_ACID] = IVAL;
            else if (cmp(pos, "poison")) ob->resist[ATNR_POISON] = IVAL;
            else if (cmp(pos, "electricity")) ob->resist[ATNR_ELECTRICITY] = IVAL;
            else if (cmp(pos, "fear")) ob->resist[ATNR_FEAR] = IVAL;
            else if (cmp(pos, "slow")) ob->resist[ATNR_SLOW] = IVAL;
            else if (cmp(pos, "chaos")) ob->resist[ATNR_CHAOS] = IVAL;
            else if (cmp(pos, "death")) ob->resist[ATNR_DEATH] = IVAL;
            else if (cmp(pos, "drain")) ob->resist[ATNR_DRAIN] = IVAL;
            else if (cmp(pos, "light")) ob->resist[ATNR_LIGHT] = IVAL;
            else if (cmp(pos, "snare")) ob->resist[ATNR_SNARE] = IVAL;
            else if (cmp(pos, "sonic")) ob->resist[ATNR_SONIC] = IVAL;
            else if (cmp(pos, "aether")) ob->resist[ATNR_AETHER] = IVAL;
            else if (cmp(pos, "nether")) ob->resist[ATNR_NETHER] = IVAL;
            else if (cmp(pos, "shadow")) ob->resist[ATNR_SHADOW] = IVAL;
            else if (cmp(pos, "psionic")) ob->resist[ATNR_PSIONIC] = IVAL;
            else if (cmp(pos, "godpower")) ob->resist[ATNR_GODPOWER] = IVAL;
            else if (cmp(pos, "internal")) ob->resist[ATNR_INTERNAL] = IVAL;
            else if (cmp(pos, "paralyze")) ob->resist[ATNR_PARALYZE] = IVAL;
            else if (cmp(pos, "confusion")) ob->resist[ATNR_CONFUSION] = IVAL;
            else if (cmp(pos, "depletion")) ob->resist[ATNR_DEPLETION] = IVAL;
            else if (cmp(pos, "lifesteal")) ob->resist[ATNR_LIFESTEAL] = IVAL;
            else if (cmp(pos, "corruption")) ob->resist[ATNR_CORRUPTION] = IVAL;
            else if (cmp(pos, "channelling")) ob->resist[ATNR_CHANNELLING] = IVAL;
            else if (cmp(pos, "weaponmagic")) ob->resist[ATNR_WEAPONMAGIC] = IVAL;
            else if (cmp(pos, "cancellation")) ob->resist[ATNR_CANCELLATION] = IVAL;
            else if (cmp(pos, "countermagic")) ob->resist[ATNR_COUNTERMAGIC] = IVAL;
            else error = 1;
        }
        else error = -1;
    }
// s
    else if (*cmd == 's')
    {
        pos = cmd + 1;
        if (cmp(pos, "p")) ob->stats.sp = IVAL;
        else if (cmp(pos, "tr")) ob->stats.Str = IVAL;
        else if (cmp(pos, "leep")) SET_OR_CLEAR_FLAG(ob, FLAG_SLEEP , IVAL);  // LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",ob->name)
        else if (cmp(pos, "peed")) ob->speed = FVAL;
        else if (cmp(pos, "lowed")) SET_OR_CLEAR_FLAG(ob, FLAG_SLOWED , IVAL);
        else if (cmp(pos, "tate")) ob->state = IVAL;
        else if (cmp(pos, "cared")) SET_OR_CLEAR_FLAG(ob, FLAG_SCARED , IVAL);
        else if (cmp(pos, "laying"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): slaying without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->slaying, val);
        }
        else if (cmp(pos, "tealth")) SET_OR_CLEAR_FLAG(ob, FLAG_STEALTH , IVAL);
        else if (cmp(pos, "ubtype")) ob->subtype = IVAL;
        else if (cmp(pos, "entient")) SET_OR_CLEAR_FLAG(ob, FLAG_SENTIENT , IVAL);
        else if (cmp(pos, "plitting")) SET_OR_CLEAR_FLAG(ob, FLAG_SPLITTING , IVAL);
        else if (cmp(pos, "peed_left")) ob->speed_left = FVAL;
        else if (cmp(pos, "tand_still")) SET_OR_CLEAR_FLAG(ob, FLAG_STAND_STILL , IVAL);
        else if (cmp(pos, "ys_object")) SET_OR_CLEAR_FLAG(ob, FLAG_SYS_OBJECT , IVAL); // see end fixes
        else if (cmp(pos, "urrendered")) SET_OR_CLEAR_FLAG(ob, FLAG_SURRENDERED , IVAL);
        else if (cmp(pos, "ee_anywhere")) SET_OR_CLEAR_FLAG(ob, FLAG_SEE_ANYWHERE , IVAL);
        else if (cmp(pos, "ee_invisible")) SET_OR_CLEAR_FLAG(ob, FLAG_SEE_INVISIBLE , IVAL);
        else if (cmp(pos, "ub_type")) ob->subtype = IVAL; // deprecated, use subtype
        else error = -1;
    }
// t
    else if (*cmd == 't')
    {
        pos = cmd + 1;
        if (cmp(pos, "ype")) ob->type = IVAL;
        else if (cmp(pos, "itle"))
        {
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): title without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->title, val);
        }
        else if (cmp(pos, "hac0")); // removed
        else if (cmp(pos, "hacm")); // removed
        else if (cmp(pos, "ear_down")) SET_OR_CLEAR_FLAG(ob, FLAG_TEAR_DOWN , IVAL);
        else if (cmp(pos, "errain_flag")) ob->terrain_flag = IVAL;
        else if (cmp(pos, "errain_type")) ob->terrain_type = IVAL;
        else error = -1;
    }
// u
    else if (*cmd == 'u')
    {
        pos = cmd + 1;
        if (cmp(pos, "ndead")) SET_OR_CLEAR_FLAG(ob, FLAG_UNDEAD , IVAL);
        else if (cmp(pos, "npaid")) SET_OR_CLEAR_FLAG(ob, FLAG_UNPAID , IVAL);
        else if (cmp(pos, "naggressive")) SET_OR_CLEAR_FLAG(ob, FLAG_UNAGGRESSIVE , IVAL);
        else if (cmp(pos, "se_dmg_info")) SET_OR_CLEAR_FLAG(ob, FLAG_USE_DMG_INFO , IVAL);
        else if (cmp(pos, "nidentifiable")) SET_OR_CLEAR_FLAG(ob, FLAG_UNIDENTIFIABLE , IVAL);
        else error = -1;
    }
// v
    else if (*cmd == 'v')
    {
        pos = cmd + 1;
        if (cmp(pos, "alue")) ob->value = LLVAL;
        else error = -1;
    }
// w
    else if (*cmd == 'w')
    {
        pos = cmd + 1;
        if (cmp(pos, "c")) ob->stats.wc = IVAL;
        else if (cmp(pos, "is")) ob->stats.Wis = IVAL;
        else if (cmp(pos, "eight")) ob->weight = IVAL;
        else if (cmp(pos, "alk_on")) SET_OR_CLEAR_FLAG(ob, FLAG_WALK_ON , IVAL);
        else if (cmp(pos, "alk_off")) SET_OR_CLEAR_FLAG(ob, FLAG_WALK_OFF , IVAL);
        else if (cmp(pos, "eapon_speed"))
        {
            ob->weapon_speed = FVAL;
            ob->weapon_speed_left = 0; // doing this here is not best place
        }
        else if (cmp(pos, "as_reflected")) SET_OR_CLEAR_FLAG(ob, FLAG_WAS_REFLECTED , IVAL);
        else if (cmp(pos, "c_add")) ob->stats.wc += IVAL; // deprecated use +wc
        else error = -1;
    }
// x
    else if (*cmd == 'x')
    {
        pos = cmd + 1;
        if (*pos == '\0') // x
        {
            ob->x = IVAL;
#ifdef POSITION_DEBUG
            ob->ox = ob->x;
#endif
        }
        else if (cmp(pos, "rays")) SET_OR_CLEAR_FLAG(ob, FLAG_XRAYS , IVAL);
        else error = 1;
    }
// y
    else if (*cmd == 'y')
    {
        pos = cmd + 1;
        if (*pos == '\0') // y
        {
            ob->y = IVAL;
#ifdef POSITION_DEBUG
            ob->oy = ob->y;
#endif
        }
        else error = -1;
    }
// z
    else if (*cmd == 'z')
    {
        pos = cmd + 1;
        if (*pos == '\0') // z
        {
#ifdef USE_TILESTRETCHER
            ob->z = IVAL;
#ifdef POSITION_DEBUG
            ob->oz = ob->z;
#endif
#endif
        }
        else error = -1;
    }
// M
    else if (*cmd == 'M')
    {
        pos = cmd + 1;
        if (cmp(pos, "ore"))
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
        }
        else error = -1;
    }
// O
    else if (*cmd == 'O')
    {
        pos = cmd + 1;
        if (cmp(pos, "bject"))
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
                LOG(llevError, "ERROR: parse_cmd(): Object is already named by %s, cancel %s %s\n", ob->name, cmd, val);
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
        }
        else error = -1;
    }
    else
    {
        error = -1;
    }

    if (error) LOG(llevInfo, "INFO: parse_cmd: unknown command: %s %s\n", cmd, STRING_SAFE(val)); // cmd can't be NULL, but val
    return error;
}*/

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
int parse_line(char *line, object_t * ob, struct _obX *obX)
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
        //int retval = parse_cmd_old(cmd, val, ob, obX); // val could be NULL for single commands like "end"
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
int parse_string(object_t * ob, struct _obX *obX)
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
int parse_file(object_t * ob, struct _obX *obX)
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
    struct _obX obX = {parse_mode, sp, fp, fix, mapflags, ob->speed_left, 0, NULL, 0 };
    // we replace static global with this structure, so we can go real recursive
    // we can keep msg_buffer and line_buffer static, they don't go recursive
    // obx:parse_mode, obX.sp, obX.fp, obX.fix we get from outside
    // obX.amask_art = NULL; // normally we should init this with NULL, but theoretically we could send also an amask from outside
    // obX.object_load_flag = 0; // 0=arch load (default) 1=object load
    // obX.mpart = 0; // we need to init this always 0
    // obX.mapflags = mapflags; // mapflags from outside
    // obX.old_sleft = ob->speed_left; // see fix_after_load()

    loader_is_active = 1;
    int return_value = load_objectX(ob, &obX);
    loader_is_active = 0;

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
int load_objectX(object_t * ob, struct _obX *obX)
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
    struct _obX obX = { PARSE_UNDEFINED, NULL, NULL , PARSE_NO_FIX, 0, 0.0f, 0, NULL, 0 };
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

// init dynamically allocated mem from "brain" loader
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

typedef struct _attack_resists_types
{
    char *const name;
    int index;
}_attack_resists_types;

#define ATTACK_RESISTS_TYPES_MAX 32
struct _attack_resists_types attack_resists_types[ATTACK_RESISTS_TYPES_MAX] =
{
    { "impact"       , ATNR_IMPACT },
    { "fire"         , ATNR_FIRE },
    { "electricity"  , ATNR_ELECTRICITY },
    { "cold"         , ATNR_COLD },
    { "confusion"    , ATNR_CONFUSION },
    { "acid"         , ATNR_ACID },
    { "drain"        , ATNR_DRAIN },
    { "weaponmagic"  , ATNR_WEAPONMAGIC },
    { "poison"       , ATNR_POISON },
    { "slow"         , ATNR_SLOW },
    { "paralyze"     , ATNR_PARALYZE },
    { "fear"         , ATNR_FEAR },
    { "cancellation" , ATNR_CANCELLATION },
    { "depletion"    , ATNR_DEPLETION },
    { "death"        , ATNR_DEATH },
    { "chaos"        , ATNR_CHAOS },
    { "countermagic" , ATNR_COUNTERMAGIC },
    { "godpower"     , ATNR_GODPOWER },
    { "internal"     , ATNR_INTERNAL },
    { "lifesteal"    , ATNR_LIFESTEAL },
    { "slash"        , ATNR_SLASH },
    { "cleave"       , ATNR_CLEAVE },
    { "pierce"       , ATNR_PIERCE },
    { "nether"       , ATNR_NETHER },
    { "sonic"        , ATNR_SONIC },
    { "psionic"      , ATNR_PSIONIC },
    { "light"        , ATNR_LIGHT },
    { "channelling"  , ATNR_CHANNELLING },
    { "aether"       , ATNR_AETHER },
    { "snare"        , ATNR_SNARE },
    { "shadow"       , ATNR_SHADOW },
    { "corruption"   , ATNR_CORRUPTION }
};
*/
