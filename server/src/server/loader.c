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
    /* 133 */ NULL, // free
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
 // uint8_t, uint16_t we could also use %d or %i, because we have high enough range to not produce type over/underflows when saving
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
        val = sprintf(pos, "str %d\n", op->stats.Str); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Dex != op2->stats.Dex)
    {
        val = sprintf(pos, "dex %d\n", op->stats.Dex); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Con != op2->stats.Con)
    {
        val = sprintf(pos, "con %d\n", op->stats.Con); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Wis != op2->stats.Wis)
    {
        val = sprintf(pos, "wis %d\n", op->stats.Wis); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Pow != op2->stats.Pow)
    {
        val = sprintf(pos, "pow %d\n", op->stats.Pow); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Cha != op2->stats.Cha)
    {
        val = sprintf(pos, "cha %d\n", op->stats.Cha); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.Int != op2->stats.Int)
    {
        val = sprintf(pos, "int %d\n", op->stats.Int); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.hp != op2->stats.hp)
    {
        val = sprintf(pos, "hp %d\n", op->stats.hp); // int32_t
        if (val > 0) pos += val;
    }
    if (op->stats.maxhp != op2->stats.maxhp)
    {
        val = sprintf(pos, "maxhp %d\n", op->stats.maxhp); // int32_t
        if (val > 0) pos += val;
    }
    if (op->stats.sp != op2->stats.sp)
    {
        val = sprintf(pos, "sp %d\n", op->stats.sp); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.maxsp != op2->stats.maxsp)
    {
        val = sprintf(pos, "maxsp %d\n", op->stats.maxsp); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.grace != op2->stats.grace)
    {
        val = sprintf(pos, "grace %d\n", op->stats.grace); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.maxgrace != op2->stats.maxgrace)
    {
        val = sprintf(pos, "maxgrace %d\n", op->stats.maxgrace); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.exp != op2->stats.exp)
    {
        val = sprintf(pos, "exp %d\n", op->stats.exp);  // int32_t
        if (val > 0) pos += val;
    }
    if (op->stats.food != op2->stats.food)
    {
        val = sprintf(pos, "food %d\n", op->stats.food); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.dam != op2->stats.dam)
    {
        val = sprintf(pos, "dam %d\n", op->stats.dam); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.wc != op2->stats.wc)
    {
        val = sprintf(pos, "wc %d\n", op->stats.wc); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.ac != op2->stats.ac)
    {
        val = sprintf(pos, "ac %d\n", op->stats.ac); // int16_t
        if (val > 0) pos += val;
    }
    if (op->stats.thac0 != op2->stats.thac0)
    {
        val = sprintf(pos, "thac0 %d\n", op->stats.thac0); // int8_t
        if (val > 0) pos += val;
    }
    if (op->stats.thacm != op2->stats.thacm)
    {
        val = sprintf(pos, "thacm %d\n", op->stats.thacm); // int8_t
        if (val > 0) pos += val;
    }
    if (op->x != op2->x)
    {
        val = sprintf(pos, "x %d\n", op->x); // int16_t
        if (val > 0) pos += val;
    }
    if (op->y != op2->y)
    {
        val = sprintf(pos, "y %d\n", op->y); // int16_t
        if (val > 0) pos += val;
    }

#ifdef USE_TILESTRETCHER
    if (op->z != op2->z)
    {
        val = sprintf(pos, "z %d\n", op->z); // int16_t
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
    if (op->material_real != op2->material_real) // int16_t
    {
        val = sprintf(pos, "material_real %d\n", op->material_real);
        if (val > 0) pos += val;
    }
    if (op->subtype != op2->subtype)
    {
        val = sprintf(pos, "subtype %d\n", op->subtype); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->terrain_flag != op2->terrain_flag)
    {
        val = sprintf(pos, "terrain_flag %d\n", op->terrain_flag); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->terrain_type != op2->terrain_type)
    {
        val = sprintf(pos, "terrain_type %d\n", op->terrain_type); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->block_movement != op2->block_movement)
    {
        val = sprintf(pos, "block_movement %d\n", op->block_movement); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->item_quality != op2->item_quality)
    {
        val = sprintf(pos, "item_quality %d\n", op->item_quality); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->item_condition != op2->item_condition)
    {
        val = sprintf(pos, "item_condition %d\n", op->item_condition); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->item_race != op2->item_race)
    {
        val = sprintf(pos, "item_race %d\n", op->item_race); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->item_skill != op2->item_skill)
    {
        val = sprintf(pos, "item_skill %d\n", op->item_skill); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->item_level != op2->item_level)
    {
        val = sprintf(pos, "item_level %d\n", op->item_level); // uint8_t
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
    if (op->attacked_by_count != op2->attacked_by_count)
    {
        val = sprintf(pos, "object_int2 %d\n", op->attacked_by_count); // tag_t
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
        val = sprintf(pos, "max_buffs %d\n", op->max_buffs); // int8_t
        if (val > 0) pos += val;
    }
    if (op->buffed != op2->buffed)
    {
        val = sprintf(pos, "buffed %d\n", op->buffed); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->nrof != op2->nrof)
    {
        val = sprintf(pos, "nrof %u\n", op->nrof); // uint32_t // !we need %u here
        if (val > 0) pos += val;
    }
    if (op->level != op2->level)
    {
        val = sprintf(pos, "level %d\n", op->level); // int8_t
        if (val > 0) pos += val;
    }
    if (op->direction != op2->direction)
    {
        val = sprintf(pos, "direction %d\n", op->direction); // int8_t
        if (val > 0) pos += val;
    }
    if (op->type != op2->type)
    {
        val = sprintf(pos, "type %d\n", op->type); // uint8_t
        if (val > 0) pos += val;
    }

    for (tmp = 0; tmp < NROFATTACKS; tmp++)
    {
        if (op->resist[tmp] != op2->resist[tmp])
        {
            val = sprintf(pos, "resist_%s %d\n", attack_name[tmp].name, op->resist[tmp]);  // int8_t
            if (val > 0) pos += val;
        }
    }
    for (tmp = 0; tmp < NROFATTACKS; tmp++)
    {
        if (op->attack[tmp] != op2->attack[tmp])
        {
            val = sprintf(pos, "attack_%s %d\n", attack_name[tmp].name, op->attack[tmp]); // int8_t
            if (val > 0) pos += val;
        }
    }

    if (op->egomode != op2->egomode)
    {
        val = sprintf(pos, "egomode %d\n", op->egomode); // int8_t
        if (val > 0) pos += val;
    }
    if (op->layer != op2->layer)
    {
        val = sprintf(pos, "layer %d\n", op->layer); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->path_attuned != op2->path_attuned)
    {
        val = sprintf(pos, "path_attuned %d\n", op->path_attuned); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->path_repelled != op2->path_repelled)
    {
        val = sprintf(pos, "path_repelled %d\n", op->path_repelled); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->path_denied != op2->path_denied)
    {
        val = sprintf(pos, "path_denied %d\n", op->path_denied); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->material != op2->material)
    {
        val = sprintf(pos, "material %d\n", op->material); // uint16_t
        if (val > 0) pos += val;
    }
    if (op->weight != op2->weight)
    {
        val = sprintf(pos, "weight %d\n", op->weight); // int32_t
        if (val > 0) pos += val;
    }
    if (op->state != op2->state)
    {
        val = sprintf(pos, "state %d\n", op->state); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->magic != op2->magic)
    {
        val = sprintf(pos, "magic %d\n", op->magic); // int8_t
        if (val > 0) pos += val;
    }
    if (op->last_heal != op2->last_heal)
    {
        val = sprintf(pos, "last_heal %d\n", op->last_heal); // int16_t
        if (val > 0) pos += val;
    }
    if (op->last_sp != op2->last_sp)
    {
        val = sprintf(pos, "last_sp %d\n", op->last_sp); // int16_t
        if (val > 0) pos += val;
    }
    if (op->last_grace != op2->last_grace)
    {
        val = sprintf(pos, "last_grace %d\n", op->last_grace); // int16_t
        if (val > 0) pos += val;
    }
    if (op->last_eat != op2->last_eat)
    {
        val = sprintf(pos, "last_eat %d\n", op->last_eat); // int16_t
        if (val > 0) pos += val;
    }
    if (op->deflect_castable != op2->deflect_castable)
    {
        val = sprintf(pos, "deflect_castable %d\n", op->deflect_castable); // int8_t
        if (val > 0) pos += val;
    }
    if (op->deflect_missile != op2->deflect_missile)
    {
        val = sprintf(pos, "deflect_missile %d\n", op->deflect_missile); // int8_t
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
        val = sprintf(pos, "glow_radius %d\n", op->glow_radius); // int8_t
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
        val = sprintf(pos, "run_away %d\n", op->run_away); // uint8_t
        if (val > 0) pos += val;
    }
    if (op->weight_limit != op2->weight_limit)
    {
        val = sprintf(pos, "container %d\n", op->weight_limit); // int32_t
        if (val > 0) pos += val;
    }
    if (op->anim_speed != op2->anim_speed)
    {
        val = sprintf(pos, "anim_speed %d\n", op->anim_speed); // uint8_t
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

// we return 1 when we have a valid end
// for "More" we have now opX.mpart we can toogle to 1 for multipart
// we return 0, when we have other valid cmd
// we "return" -1 for errors, but all critical errors should shutdown server before
// so we mainly return -1 for non valid cmd, most loading code should ignore this (handled by parse_line)
// but c_wiz.c CreateObject() wants to react on this situation

// handling all around msg and endmsg is done in parse_line
// parse_line don't send empty cmd or empty val, if they are not NULL, they have at least one non \0 char in
int parse_cmd(char *cmd, char *val, object_t * ob, struct _obX *obX)
{
#define CMD(x) (strcmp(cmd, x) == 0)
#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define FVAL (float)atof(val) // and here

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
        else if (cmp(pos, "con"))ob->stats.Con += (int)(FVAL * ob->stats.Con);
        else if (cmp(pos, "dam")) ob->stats.dam += (int)(FVAL * ob->stats.dam);
        else if (cmp(pos, "dex")) ob->stats.Dex += (int)(FVAL * ob->stats.Dex);
        else if (cmp(pos, "exp")) ob->stats.exp += (int)(FVAL * ob->stats.exp);
        else if (cmp(pos, "int")) ob->stats.Int += (int)(FVAL * ob->stats.Int);
        else if (cmp(pos, "pow")) ob->stats.Pow += (int)(FVAL * ob->stats.Pow);
        else if (cmp(pos, "str"))ob->stats.Str += (int)(FVAL * ob->stats.Str);
        else if (cmp(pos, "wis")) ob->stats.Wis += (int)(FVAL * ob->stats.Wis);
        else if (cmp(pos, "food")) ob->stats.food += (int)(FVAL * ob->stats.food);
        else if (cmp(pos, "grace")) ob->stats.grace += (int)(FVAL * ob->stats.grace);
        else if (cmp(pos, "maxhp")) ob->stats.maxhp += (int)(FVAL * ob->stats.maxhp);
        else if (cmp(pos, "maxsp")) ob->stats.maxsp += (int)(FVAL * ob->stats.maxsp);
        else if (cmp(pos, "speed")) ob->speed += FVAL * ob->speed;
        else if (cmp(pos, "thac0")) ob->stats.thac0 += (int)(FVAL * ob->stats.thac0);
        else if (cmp(pos, "thacm")) ob->stats.thacm += (int)(FVAL * ob->stats.thacm);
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
        else if (cmp(pos, "thac0")) ob->stats.thac0 += IVAL;
        else if (cmp(pos, "thacm")) ob->stats.thacm += IVAL;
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
                        // todo? found this in old loader, we had only done this in "arch" inv parsing and not in load_object() parsing
                        // so it could be this is not needed here, or we better do this also for all living objects
                        if (tmp->type == CONTAINER) /* do some safety for containers */
                        {
                            tmp->attacked_by = NULL; /* used for containers as link to players viewing it */
                            tmp->attacked_by_count = 0;
                        }
                        //same here
                        if (tmp->inv && !QUERY_FLAG(tmp, FLAG_SYS_OBJECT))
                            tmp->carrying = sum_weight(tmp); /* ensure right weight for inventories */
                        else
                            tmp->carrying = 0; /* sanity setting... this means too - NO double use of ->carrying! */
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
        else if (cmp(pos, "bject_int2")) ob->attacked_by_count = IVAL;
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
        else if (cmp(pos, "hac0")) ob->stats.thac0 = IVAL;
        else if (cmp(pos, "hacm")) ob->stats.thacm = IVAL;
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
        if (cmp(pos, "alue")) ob->value = LVAL;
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

        int retval = parse_cmd(cmd, val, ob, obX); // val could be NULL for single commands like "end"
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

    // compatible return, this could be optimized
    int return_value = load_objectX(ob, &obX);

    // LOG(llevInfo," load completed, object = %s\n", ob->name);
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
    return parse_cmd(var, val, ob, &obX);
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
