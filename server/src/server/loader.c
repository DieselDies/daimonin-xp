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

// structur for command array, a pair of name and id for the jmp switch
typedef struct
{
    const char *name;
    int id;
} CommandEntry;

// Precompiler blue print table
// NOTE: each line needs an ending backslash \ at LAST line position.
// A space behind is not allowed!
// DON'T use "ENTRY" for a command id in this list.

#define COMMAND_LIST(ENTRY) \
/* '%' */ \
    ENTRY("%ac", PCT_AC) \
    ENTRY("%sp", PCT_SP) \
    ENTRY("%hp", PCT_HP) \
    ENTRY("%wc", PCT_WC) \
    ENTRY("%cha", PCT_CHA) \
    ENTRY("%con", PCT_CON) \
    ENTRY("%dam", PCT_DAM) \
    ENTRY("%dex", PCT_DEX) \
    ENTRY("%exp", PCT_EXP) \
    ENTRY("%int", PCT_INT) \
    ENTRY("%pow", PCT_POW) \
    ENTRY("%str", PCT_STR) \
    ENTRY("%wis", PCT_WIS) \
    ENTRY("%food", PCT_FOOD) \
    ENTRY("%grace", PCT_GRACE) \
    ENTRY("%maxhp", PCT_MAXHP) \
    ENTRY("%maxsp", PCT_MAXSP) \
    ENTRY("%speed", PCT_SPEED) \
    ENTRY("%thac0", PCT_THAC0) \
    ENTRY("%thacm", PCT_THACM) \
    ENTRY("%last_sp", PCT_LAST_SP) \
    ENTRY("%last_eat", PCT_LAST_EAT) \
    ENTRY("%maxgrace", PCT_MAXGRACE) \
    ENTRY("%last_heal", PCT_LAST_HEAL) \
    ENTRY("%last_grace", PCT_LAST_GRACE) \
    ENTRY("%deflect_missile", PCT_DEFLECT_MISSILE) \
    ENTRY("%deflect_castable", PCT_DEFLECT_CASTABLE) \
/* '+' */ \
    ENTRY("+ac", ADD_AC) \
    ENTRY("+hp", ADD_HP) \
    ENTRY("+sp", ADD_SP) \
    ENTRY("+wc", ADD_WC) \
    ENTRY("+cha", ADD_CHA) \
    ENTRY("+con", ADD_CON) \
    ENTRY("+dam", ADD_DAM) \
    ENTRY("+dex", ADD_DEX) \
    ENTRY("+exp", ADD_EXP) \
    ENTRY("+int", ADD_INT) \
    ENTRY("+pow", ADD_POW) \
    ENTRY("+str", ADD_STR) \
    ENTRY("+wis", ADD_WIS) \
    ENTRY("+food", ADD_FOOD) \
    ENTRY("+grace", ADD_GRACE) \
    ENTRY("+speed", ADD_SPEED) \
    ENTRY("+thac0", ADD_THAC0) \
    ENTRY("+thacm", ADD_THACM) \
    ENTRY("+maxhp", ADD_MAXHP) \
    ENTRY("+maxsp", ADD_MAXSP) \
    ENTRY("+last_sp", ADD_LAST_SP) \
    ENTRY("+last_eat", ADD_LAST_EAT) \
    ENTRY("+abilities", ADD_ABILITIES) \
    ENTRY("+last_grace", ADD_LAST_GRACE) \
    ENTRY("+randomitems", ADD_RANDOMITEMS) \
    ENTRY("+deflect_castable", ADD_DEFLECT_CASTABLE) \
    ENTRY("+deflect_missile", ADD_DEFLECT_MISSILE) \
/* '+resist_' */ \
    ENTRY("+resist_slash", ADD_RESIST_SLASH) \
    ENTRY("+resist_cleave", ADD_RESIST_CLEAVE) \
    ENTRY("+resist_pierce", ADD_RESIST_PIERCE) \
    ENTRY("+resist_impact", ADD_RESIST_IMPACT) \
    ENTRY("+resist_cold", ADD_RESIST_COLD) \
    ENTRY("+resist_fire", ADD_RESIST_FIRE) \
    ENTRY("+resist_acid", ADD_RESIST_ACID) \
    ENTRY("+resist_poison", ADD_RESIST_POISON) \
    ENTRY("+resist_electricity", ADD_RESIST_ELECTRICITY) \
    ENTRY("+resist_fear", ADD_RESIST_FEAR) \
    ENTRY("+resist_slow", ADD_RESIST_SLOW) \
    ENTRY("+resist_chaos", ADD_RESIST_CHAOS) \
    ENTRY("+resist_death", ADD_RESIST_DEATH) \
    ENTRY("+resist_drain", ADD_RESIST_DRAIN) \
    ENTRY("+resist_light", ADD_RESIST_LIGHT) \
    ENTRY("+resist_snare", ADD_RESIST_SNARE) \
    ENTRY("+resist_sonic", ADD_RESIST_SONIC) \
    ENTRY("+resist_aether", ADD_RESIST_AETHER) \
    ENTRY("+resist_nether", ADD_RESIST_NETHER) \
    ENTRY("+resist_shadow", ADD_RESIST_SHADOW) \
    ENTRY("+resist_psionic", ADD_RESIST_PSIONIC) \
    ENTRY("+resist_godpower", ADD_RESIST_GODPOWER) \
    ENTRY("+resist_internal", ADD_RESIST_INTERNAL) \
    ENTRY("+resist_paralyze", ADD_RESIST_PARALYZE) \
    ENTRY("+resist_confusion", ADD_RESIST_CONFUSION) \
    ENTRY("+resist_depletion", ADD_RESIST_DEPLETION) \
    ENTRY("+resist_lifesteal", ADD_RESIST_LIFESTEAL) \
    ENTRY("+resist_corruption", ADD_RESIST_CORRUPTION) \
    ENTRY("+resist_channelling", ADD_RESIST_CHANNELLING) \
    ENTRY("+resist_weaponmagic", ADD_RESIST_WEAPONMAGIC) \
    ENTRY("+resist_cancellation", ADD_RESIST_CANCELLATION) \
    ENTRY("+resist_countermagic", ADD_RESIST_COUNTERMAGIC) \
/* '+attack_' */ \
    ENTRY("+attack_slash", ADD_ATTACK_SLASH) \
    ENTRY("+attack_cleave", ADD_ATTACK_CLEAVE) \
    ENTRY("+attack_pierce", ADD_ATTACK_PIERCE) \
    ENTRY("+attack_impact", ADD_ATTACK_IMPACT) \
    ENTRY("+attack_cold", ADD_ATTACK_COLD) \
    ENTRY("+attack_fire", ADD_ATTACK_FIRE) \
    ENTRY("+attack_acid", ADD_ATTACK_ACID) \
    ENTRY("+attack_poison", ADD_ATTACK_POISON) \
    ENTRY("+attack_electricity", ADD_ATTACK_ELECTRICITY) \
    ENTRY("+attack_fear", ADD_ATTACK_FEAR) \
    ENTRY("+attack_slow", ADD_ATTACK_SLOW) \
    ENTRY("+attack_chaos", ADD_ATTACK_CHAOS) \
    ENTRY("+attack_death", ADD_ATTACK_DEATH) \
    ENTRY("+attack_drain", ADD_ATTACK_DRAIN) \
    ENTRY("+attack_light", ADD_ATTACK_LIGHT) \
    ENTRY("+attack_snare", ADD_ATTACK_SNARE) \
    ENTRY("+attack_sonic", ADD_ATTACK_SONIC) \
    ENTRY("+attack_aether", ADD_ATTACK_AETHER) \
    ENTRY("+attack_nether", ADD_ATTACK_NETHER) \
    ENTRY("+attack_shadow", ADD_ATTACK_SHADOW) \
    ENTRY("+attack_psionic", ADD_ATTACK_PSIONIC) \
    ENTRY("+attack_godpower", ADD_ATTACK_GODPOWER) \
    ENTRY("+attack_internal", ADD_ATTACK_INTERNAL) \
    ENTRY("+attack_paralyze", ADD_ATTACK_PARALYZE) \
    ENTRY("+attack_confusion", ADD_ATTACK_CONFUSION) \
    ENTRY("+attack_depletion", ADD_ATTACK_DEPLETION) \
    ENTRY("+attack_lifesteal", ADD_ATTACK_LIFESTEAL) \
    ENTRY("+attack_corruption", ADD_ATTACK_CORRUPTION) \
    ENTRY("+attack_channelling", ADD_ATTACK_CHANNELLING) \
    ENTRY("+attack_weaponmagic", ADD_ATTACK_WEAPONMAGIC) \
    ENTRY("+attack_cancellation", ADD_ATTACK_CANCELLATION) \
    ENTRY("+attack_countermagic", ADD_ATTACK_COUNTERMAGIC) \
/* 'a' */ \
    ENTRY("ac", AC) \
    ENTRY("arch", ARCH) \
    ENTRY("amask", AMASK) \
    ENTRY("applied", APPLIED) \
    ENTRY("attack_slash", ATTACK_SLASH) \
    ENTRY("attack_cleave", ATTACK_CLEAVE) \
    ENTRY("attack_pierce", ATTACK_PIERCE) \
    ENTRY("attack_impact", ATTACK_IMPACT) \
    ENTRY("attack_cold", ATTACK_COLD) \
    ENTRY("attack_fire", ATTACK_FIRE) \
    ENTRY("attack_acid", ATTACK_ACID) \
    ENTRY("attack_poison", ATTACK_POISON) \
    ENTRY("attack_electricity", ATTACK_ELECTRICITY) \
    ENTRY("attack_fear", ATTACK_FEAR) \
    ENTRY("attack_slow", ATTACK_SLOW) \
    ENTRY("attack_chaos", ATTACK_CHAOS) \
    ENTRY("attack_death", ATTACK_DEATH) \
    ENTRY("attack_drain", ATTACK_DRAIN) \
    ENTRY("attack_light", ATTACK_LIGHT) \
    ENTRY("attack_snare", ATTACK_SNARE) \
    ENTRY("attack_sonic", ATTACK_SONIC) \
    ENTRY("attack_aether", ATTACK_AETHER) \
    ENTRY("attack_nether", ATTACK_NETHER) \
    ENTRY("attack_shadow", ATTACK_SHADOW) \
    ENTRY("attack_psionic", ATTACK_PSIONIC) \
    ENTRY("attack_godpower", ATTACK_GODPOWER) \
    ENTRY("attack_internal", ATTACK_INTERNAL) \
    ENTRY("attack_paralyze", ATTACK_PARALYZE) \
    ENTRY("attack_confusion", ATTACK_CONFUSION) \
    ENTRY("attack_depletion", ATTACK_DEPLETION) \
    ENTRY("attack_lifesteal", ATTACK_LIFESTEAL) \
    ENTRY("attack_corruption", ATTACK_CORRUPTION) \
    ENTRY("attack_channelling", ATTACK_CHANNELLING) \
    ENTRY("attack_weaponmagic", ATTACK_WEAPONMAGIC) \
    ENTRY("attack_cancellation", ATTACK_CANCELLATION) \
    ENTRY("attack_countermagic", ATTACK_COUNTERMAGIC) \
    ENTRY("abilities", ABILITIES) \
    ENTRY("animation", ANIMATION) \
    ENTRY("anim_speed", ANIM_SPEED) \
    ENTRY("allowsview", ALLOWSVIEW) \
    ENTRY("ac_add", AC_ADD) \
    ENTRY("alive", ALIVE) \
/* 'b' */ \
    ENTRY("buffed", BUFFED) \
    ENTRY("berserk", BERSERK) \
    ENTRY("blocksview", BLOCKSVIEW) \
    ENTRY("been_applied", BEEN_APPLIED) \
    ENTRY("block_movement", BLOCK_MOVEMENT) \
/* 'c' */ \
    ENTRY("cha", CHA) \
    ENTRY("con", CON) \
    ENTRY("corpse", CORPSE) \
    ENTRY("cursed", CURSED) \
    ENTRY("can_roll", CAN_ROLL) \
    ENTRY("changing", CHANGING) \
    ENTRY("confused", CONFUSED) \
    ENTRY("can_stack", CAN_STACK) \
    ENTRY("connected", CONNECTED) \
    ENTRY("container", CONTAINER) \
    ENTRY("cursed_perm", CURSED_PERM) \
    ENTRY("can_use_ring", CAN_USE_RING) \
    ENTRY("can_open_door", CAN_OPEN_DOOR) \
    ENTRY("can_pass_thru", CAN_PASS_THRU) \
    ENTRY("corpse_forced", CORPSE_FORCED) \
    ENTRY("can_use_armour", CAN_USE_ARMOUR) \
    ENTRY("can_use_weapon", CAN_USE_WEAPON) \
    ENTRY("can_see_in_dark", CAN_SEE_IN_DARK) \
    ENTRY("can_reflect_missile", CAN_REFLECT_MISSILE) \
    ENTRY("can_reflect_castable", CAN_REFLECT_CASTABLE) \
    ENTRY("can_reflect_spell", CAN_REFLECT_SPELL) \
/* 'd' */ \
    ENTRY("dam", DAM) \
    ENTRY("dex", DEX) \
    ENTRY("damned", DAMNED) \
    ENTRY("direction", DIRECTION) \
    ENTRY("damned_perm", DAMNED_PERM) \
    ENTRY("door_closed", DOOR_CLOSED) \
    ENTRY("deflect_missile", DEFLECT_MISSILE) \
    ENTRY("deflect_castable", DEFLECT_CASTABLE) \
    ENTRY("dam_add", DAM_ADD) \
    ENTRY("deflect_spell", DEFLECT_SPELL) \
/* 'e' */ \
    ENTRY("end", END) \
    ENTRY("exp", EXP) \
    ENTRY("egomode", EGOMODE) \
    ENTRY("egoname", EGONAME) \
    ENTRY("egolock", EGOLOCK) \
    ENTRY("editor_folder", EDITOR_FOLDER) \
    ENTRY("ego", EGO) \
    ENTRY("egoclan", EGOCLAN) \
    ENTRY("egobound", EGOBOUND) \
/* 'f' */ \
    ENTRY("face", FACE) \
    ENTRY("food", FOOD) \
    ENTRY("feared", FEARED) \
    ENTRY("flying", FLYING) \
    ENTRY("fly_on", FLY_ON) \
    ENTRY("fly_off", FLY_OFF) \
    ENTRY("friendly", FRIENDLY) \
/* 'g' */ \
    ENTRY("grace", GRACE) \
    ENTRY("glow_radius", GLOW_RADIUS) \
/* 'h' */ \
    ENTRY("hp", HP) \
    ENTRY("hitback", HITBACK) \
    ENTRY("has_ready_bow", HAS_READY_BOW) \
    ENTRY("has_ready_spell", HAS_READY_SPELL) \
    ENTRY("has_ready_weapon", HAS_READY_WEAPON) \
/* 'i' */ \
    ENTRY("int", INT) \
    ENTRY("inv_face", INV_FACE) \
    ENTRY("item_level", ITEM_LEVEL) \
    ENTRY("item_condition", ITEM_CONDITION) \
    ENTRY("item_level_art", ITEM_LEVEL_ART) \
    ENTRY("inv_animation", INV_ANIMATION) \
    ENTRY("item_race", ITEM_RACE) \
    ENTRY("item_skill", ITEM_SKILL) \
    ENTRY("identified", IDENTIFIED) \
    ENTRY("inv_locked", INV_LOCKED) \
    ENTRY("invulnerable", INVULNERABLE) \
    ENTRY("item_quality", ITEM_QUALITY) \
/* 'is_' */ \
    ENTRY("is_aged", IS_AGED) \
    ENTRY("is_dust", IS_DUST) \
    ENTRY("is_evil", IS_EVIL) \
    ENTRY("is_good", IS_GOOD) \
    ENTRY("is_male", IS_MALE) \
    ENTRY("is_blind", IS_BLIND) \
    ENTRY("is_hilly", IS_HILLY) \
    ENTRY("is_named", IS_NAMED) \
    ENTRY("is_female", IS_FEMALE) \
    ENTRY("is_missile", IS_MISSILE) \
    ENTRY("is_neutral", IS_NEUTRAL) \
    ENTRY("is_thrown", IS_THROWN) \
    ENTRY("is_traped", IS_TRAPED) \
    ENTRY("is_wooded", IS_WOODED) \
    ENTRY("is_magical", IS_MAGICAL) \
    ENTRY("is_used_up", IS_USED_UP) \
    ENTRY("is_animated", IS_ANIMATED) \
    ENTRY("is_assassin", IS_ASSASSIN) \
    ENTRY("is_cauldron", IS_CAULDRON) \
    ENTRY("is_donation", IS_DONATION) \
    ENTRY("is_ethereal", IS_ETHEREAL) \
    ENTRY("is_turnable", IS_TURNABLE) \
    ENTRY("is_invisible", IS_INVISIBLE) \
/* 'k' */ \
    ENTRY("known_cursed", KNOWN_CURSED) \
    ENTRY("known_magical", KNOWN_MAGICAL) \
/* 'l' */ \
    ENTRY("layer", LAYER) \
    ENTRY("level", LEVEL) \
    ENTRY("last_sp", LAST_SP) \
    ENTRY("last_eat", LAST_EAT) \
    ENTRY("levitate", LEVITATE) \
    ENTRY("lifesave", LIFESAVE) \
    ENTRY("last_heal", LAST_HEAL) \
    ENTRY("last_grace", LAST_GRACE) \
    ENTRY("lifelinked", LIFELINKED) \
    ENTRY("last_sp_add", LAST_SP_ADD) \
/* 'm' */ \
    ENTRY("magic", MAGIC) \
    ENTRY("masks", MASKS) \
    ENTRY("maxhp", MAXHP) \
    ENTRY("maxsp", MAXSP) \
    ENTRY("material", MATERIAL) \
    ENTRY("maxgrace", MAXGRACE) \
    ENTRY("mpart_id", MPART_ID) \
    ENTRY("mpart_nr", MPART_NR) \
    ENTRY("max_buffs", MAX_BUFFS) \
    ENTRY("manashield", MANASHIELD) \
    ENTRY("material_real", MATERIAL_REAL) \
    ENTRY("make_ethereal", MAKE_ETHEREAL) \
    ENTRY("make_invisible", MAKE_INVISIBLE) \
/* 'n' */ \
    ENTRY("name", NAME) \
    ENTRY("nrof", NROF) \
    ENTRY("no_inv", NO_INV) \
    ENTRY("no_pass", NO_PASS) \
    ENTRY("no_pick", NO_PICK) \
    ENTRY("no_drop", NO_DROP) \
    ENTRY("no_save", NO_SAVE) \
    ENTRY("no_send", NO_SEND) \
    ENTRY("no_steal", NO_STEAL) \
    ENTRY("no_spells", NO_SPELLS) \
    ENTRY("no_attack", NO_ATTACK) \
    ENTRY("no_prayers", NO_PRAYERS) \
    ENTRY("no_teleport", NO_TELEPORT) \
    ENTRY("no_fix_player", NO_FIX_PLAYER) \
/* 'o' */ \
    ENTRY("one_hit", ONE_HIT) \
    ENTRY("one_drop", ONE_DROP) \
    ENTRY("other_arch", OTHER_ARCH) \
    ENTRY("only_attack", ONLY_ATTACK) \
    ENTRY("object_int1", OBJECT_INT1) \
    ENTRY("object_int2", OBJECT_INT2) \
    ENTRY("object_int3", OBJECT_INT3) \
    ENTRY("obscuresview", OBSCURESVIEW) \
/* 'p' */ \
    ENTRY("pow", POW) \
    ENTRY("paralyzed", PARALYZED) \
    ENTRY("pass_thru", PASS_THRU) \
    ENTRY("proof_phy", PROOF_PHY) \
    ENTRY("proof_ele", PROOF_ELE) \
    ENTRY("proof_mag", PROOF_MAG) \
    ENTRY("proof_sph", PROOF_SPH) \
    ENTRY("path_denied", PATH_DENIED) \
    ENTRY("player_only", PLAYER_ONLY) \
    ENTRY("path_attuned", PATH_ATTUNED) \
    ENTRY("path_repelled", PATH_REPELLED) \
    ENTRY("pass_ethereal", PASS_ETHEREAL) \
/* 'q' */ \
    ENTRY("quest_item", QUEST_ITEM) \
/* 'r' */ \
    ENTRY("race", RACE) \
    ENTRY("reg_f", REG_F) \
    ENTRY("rooted", ROOTED) \
    ENTRY("run_away", RUN_AWAY) \
    ENTRY("reflecting", REFLECTING) \
    ENTRY("random_move", RANDOM_MOVE) \
    ENTRY("randomitems", RANDOMITEMS) \
    ENTRY("remove_on_jump", REMOVE_ON_JUMP) \
    ENTRY("reflect_spell", REFLECT_SPELL) \
    ENTRY("reflect_missile", REFLECT_MISSILE) \
/* 'resist_' */ \
    ENTRY("resist_slash", RESIST_SLASH) \
    ENTRY("resist_cleave", RESIST_CLEAVE) \
    ENTRY("resist_pierce", RESIST_PIERCE) \
    ENTRY("resist_impact", RESIST_IMPACT) \
    ENTRY("resist_cold", RESIST_COLD) \
    ENTRY("resist_fire", RESIST_FIRE) \
    ENTRY("resist_acid", RESIST_ACID) \
    ENTRY("resist_poison", RESIST_POISON) \
    ENTRY("resist_electricity", RESIST_ELECTRICITY) \
    ENTRY("resist_fear", RESIST_FEAR) \
    ENTRY("resist_slow", RESIST_SLOW) \
    ENTRY("resist_chaos", RESIST_CHAOS) \
    ENTRY("resist_death", RESIST_DEATH) \
    ENTRY("resist_drain", RESIST_DRAIN) \
    ENTRY("resist_light", RESIST_LIGHT) \
    ENTRY("resist_snare", RESIST_SNARE) \
    ENTRY("resist_sonic", RESIST_SONIC) \
    ENTRY("resist_aether", RESIST_AETHER) \
    ENTRY("resist_nether", RESIST_NETHER) \
    ENTRY("resist_shadow", RESIST_SHADOW) \
    ENTRY("resist_psionic", RESIST_PSIONIC) \
    ENTRY("resist_godpower", RESIST_GODPOWER) \
    ENTRY("resist_internal", RESIST_INTERNAL) \
    ENTRY("resist_paralyze", RESIST_PARALYZE) \
    ENTRY("resist_confusion", RESIST_CONFUSION) \
    ENTRY("resist_depletion", RESIST_DEPLETION) \
    ENTRY("resist_lifesteal", RESIST_LIFESTEAL) \
    ENTRY("resist_corruption", RESIST_CORRUPTION) \
    ENTRY("resist_channelling", RESIST_CHANNELLING) \
    ENTRY("resist_weaponmagic", RESIST_WEAPONMAGIC) \
    ENTRY("resist_cancellation", RESIST_CANCELLATION) \
    ENTRY("resist_countermagic", RESIST_COUNTERMAGIC) \
/* 's' */ \
    ENTRY("sp", SP) \
    ENTRY("str", STR) \
    ENTRY("sleep", SLEEP) \
    ENTRY("speed", SPEED) \
    ENTRY("slowed", SLOWED) \
    ENTRY("state", STATE) \
    ENTRY("scared", SCARED) \
    ENTRY("slaying", SLAYING) \
    ENTRY("stealth", STEALTH) \
    ENTRY("subtype", SUBTYPE) \
    ENTRY("sentient", SENTIENT) \
    ENTRY("splitting", SPLITTING) \
    ENTRY("speed_left", SPEED_LEFT) \
    ENTRY("stand_still", STAND_STILL) \
    ENTRY("sys_object", SYS_OBJECT) \
    ENTRY("surrendered", SURRENDERED) \
    ENTRY("see_anywhere", SEE_ANYWHERE) \
    ENTRY("see_invisible", SEE_INVISIBLE) \
    ENTRY("sub_type", SUB_TYPE) \
/* 't' */ \
    ENTRY("type", TYPE) \
    ENTRY("title", TITLE) \
    ENTRY("thac0", THAC0) \
    ENTRY("thacm", THACM) \
    ENTRY("tear_down", TEAR_DOWN) \
    ENTRY("terrain_flag", TERRAIN_FLAG) \
    ENTRY("terrain_type", TERRAIN_TYPE) \
/* 'u' */ \
    ENTRY("undead", UNDEAD) \
    ENTRY("unpaid", UNPAID) \
    ENTRY("unaggressive", UNAGGRESSIVE) \
    ENTRY("use_dmg_info", USE_DMG_INFO) \
    ENTRY("unidentifiable", UNIDENTIFIABLE) \
/* 'v' */ \
    ENTRY("value", VALUE) \
/* 'w' */ \
    ENTRY("wc", WC) \
    ENTRY("wis", WIS) \
    ENTRY("weight", WEIGHT) \
    ENTRY("walk_on", WALK_ON) \
    ENTRY("walk_off", WALK_OFF) \
    ENTRY("weapon_speed", WEAPON_SPEED) \
    ENTRY("was_reflected", WAS_REFLECTED) \
    ENTRY("wc_add", WC_ADD) \
/* 'x' */ \
    ENTRY("x", X) \
    ENTRY("xrays", XRAYS) \
/* 'y' */ \
    ENTRY("y", Y) \
/* 'z' */ \
    ENTRY("z", Z) \
/* More & Object */ \
    ENTRY("More", MORE) \
    ENTRY("Object", OBJECT) \

// Precompiler build our enum.
enum
{
#define MAKE_ENUM(name, id) CMD_##id,
    COMMAND_LIST(MAKE_ENUM)
#undef MAKE_ENUM
};

// Precompiler build our CommandEntry table.
static CommandEntry commands[] =
{
#define MAKE_TABLE(name, id) { name, CMD_##id },
    COMMAND_LIST(MAKE_TABLE)
#undef MAKE_TABLE
};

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
            int command_id;          // command_id for TYPE_TERMINATOR und TYPE_FAST_CMP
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
            table[current_entry_offset].data.fast_cmp_data.command_id = cmds[block_start].id;
            table[current_entry_offset].data.fast_cmp_data.rest_string = NULL;
        }
        else // TYPE_FAST_CMP
        {
#ifdef PROCESS_BLOCK_DEBUG
            LOG(llevInfo, "(1%s)", cmds[block_start].name + (current_char_pos)); //pos+1
#endif
            table[current_entry_offset].key_char = last_char;
            table[current_entry_offset].next_type = TYPE_FAST_CMP;
            table[current_entry_offset].data.fast_cmp_data.command_id = cmds[block_start].id;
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

#define VAL(x) (strcmp(val, x) == 0)
#define IVAL atoi(val) // atoi(NULL) or atoi("") should lead to 0
#define LVAL atol(val) // same here
#define LLVAL atoll(val) // same here
#define FVAL (float)atof(val) // and here

static inline int execute_command(int cmd_id, object_t *ob, struct _obX *obX, char *val, const char *cmd)
{
    // ! DON'T FORGET RETURN 0 if you don't want to fall in next label.
    switch (cmd_id)
    {

// '%'
        case CMD_PCT_AC: ob->stats.ac += (int)(FVAL * ob->stats.ac); return 0;
        case CMD_PCT_SP: ob->stats.sp += (int)(FVAL * ob->stats.sp); return 0;
        case CMD_PCT_HP: ob->stats.hp += (int)(FVAL * ob->stats.hp); return 0;
        case CMD_PCT_WC: ob->stats.wc += (int)(FVAL * ob->stats.wc); return 0;
        case CMD_PCT_CHA: ob->stats.Cha += (int)(FVAL * ob->stats.Cha); return 0;
        case CMD_PCT_CON: ob->stats.Con += (int)(FVAL * ob->stats.Con); return 0;
        case CMD_PCT_DAM: ob->stats.dam += (int)(FVAL * ob->stats.dam); return 0;
        case CMD_PCT_DEX: ob->stats.Dex += (int)(FVAL * ob->stats.Dex); return 0;
        case CMD_PCT_EXP: ob->stats.exp += (int)(FVAL * ob->stats.exp); return 0;
        case CMD_PCT_INT: ob->stats.Int += (int)(FVAL * ob->stats.Int); return 0;
        case CMD_PCT_POW: ob->stats.Pow += (int)(FVAL * ob->stats.Pow); return 0;
        case CMD_PCT_STR: ob->stats.Str += (int)(FVAL * ob->stats.Str); return 0;
        case CMD_PCT_WIS: ob->stats.Wis += (int)(FVAL * ob->stats.Wis); return 0;
        case CMD_PCT_FOOD: ob->stats.food += (int)(FVAL * ob->stats.food); return 0;
        case CMD_PCT_GRACE: ob->stats.grace += (int)(FVAL * ob->stats.grace); return 0;
        case CMD_PCT_MAXHP: ob->stats.maxhp += (int)(FVAL * ob->stats.maxhp); return 0;
        case CMD_PCT_MAXSP: ob->stats.maxsp += (int)(FVAL * ob->stats.maxsp); return 0;
        case CMD_PCT_SPEED: ob->speed += FVAL * ob->speed; return 0;
        case CMD_PCT_THAC0: return 0; // removed
        case CMD_PCT_THACM: return 0; // removed
        case CMD_PCT_LAST_SP: ob->last_sp += (int)(FVAL * ob->last_sp); return 0;
        case CMD_PCT_LAST_EAT: ob->last_eat += (int)(FVAL * ob->last_eat); return 0;
        case CMD_PCT_MAXGRACE: ob->stats.maxgrace += (int)(FVAL * ob->stats.maxgrace); return 0;
        case CMD_PCT_LAST_HEAL: ob->last_heal += (int)(FVAL * ob->last_heal); return 0;
        case CMD_PCT_LAST_GRACE: ob->last_grace += (int)(FVAL * ob->last_grace); return 0;
        case CMD_PCT_DEFLECT_MISSILE: ob->deflect_missile += (int)(FVAL * ob->deflect_missile); return 0;
        case CMD_PCT_DEFLECT_CASTABLE: ob->deflect_castable += (int)(FVAL * ob->deflect_castable); return 0;

// '+'
        case CMD_AC_ADD: // ac_add is deprecated use +ac
        case CMD_ADD_AC: ob->stats.ac += IVAL; return 0;
        case CMD_ADD_HP: ob->stats.hp += IVAL; return 0;
        case CMD_ADD_SP: ob->stats.sp += IVAL; return 0;
        case CMD_WC_ADD: // wc_add is deprecated use +wc
        case CMD_ADD_WC: ob->stats.wc += IVAL; return 0;
        case CMD_ADD_CHA: ob->stats.Cha += IVAL; return 0;
        case CMD_ADD_CON: ob->stats.Con += IVAL; return 0;
        case CMD_DAM_ADD: // dam_add is deprecated use +dam
        case CMD_ADD_DAM: ob->stats.dam += IVAL; return 0;
        case CMD_ADD_DEX: ob->stats.Dex += IVAL; return 0;
        case CMD_ADD_EXP: ob->stats.exp += IVAL; return 0;
        case CMD_ADD_INT: ob->stats.Int += IVAL; return 0;
        case CMD_ADD_POW: ob->stats.Pow += IVAL; return 0;
        case CMD_ADD_STR: ob->stats.Str += IVAL; return 0;
        case CMD_ADD_WIS: ob->stats.Wis += IVAL; return 0;
        case CMD_ADD_FOOD: ob->stats.food += IVAL; return 0;
        case CMD_ADD_GRACE: ob->stats.grace += IVAL; return 0;
        case CMD_ADD_SPEED: ob->speed += FVAL; return 0;
        case CMD_ADD_THAC0: return 0; // ignore
        case CMD_ADD_THACM: return 0; // ignore
        case CMD_ADD_MAXHP: ob->stats.maxhp += IVAL; return 0;
        case CMD_ADD_MAXSP: ob->stats.maxsp += IVAL; return 0;
        case CMD_LAST_SP_ADD: // last_sp_add is deprecated use +last_sp
        case CMD_ADD_LAST_SP: ob->last_sp += IVAL; return 0;
        case CMD_ADD_LAST_EAT: ob->last_eat += IVAL; return 0;
        case CMD_ADD_LAST_GRACE: ob->last_grace += IVAL; return 0;
        case CMD_ADD_DEFLECT_CASTABLE: ob->deflect_castable += IVAL; return 0;
        case CMD_ADD_DEFLECT_MISSILE: ob->deflect_missile += IVAL; return 0;

        case CMD_ADD_ABILITIES:
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): +abilities without val\n");
                return -1;
            }
            ob->abilities = link_treasurelists(ob->abilities, val, OBJLNK_FLAG_REF);
            return 0;

        case CMD_ADD_RANDOMITEMS:
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): +randomitems without value\n");
                return -1;
            }
            ob->randomitems = link_treasurelists(ob->randomitems, val, OBJLNK_FLAG_REF);
            return 0;

// '+resist_'
        case CMD_ADD_RESIST_SLASH: ob->resist[ATNR_SLASH] += IVAL; return 0;
        case CMD_ADD_RESIST_CLEAVE: ob->resist[ATNR_CLEAVE] += IVAL; return 0;
        case CMD_ADD_RESIST_PIERCE: ob->resist[ATNR_PIERCE] += IVAL; return 0;
        case CMD_ADD_RESIST_IMPACT: ob->resist[ATNR_IMPACT] += IVAL; return 0;
        case CMD_ADD_RESIST_COLD: ob->resist[ATNR_COLD] += IVAL; return 0;
        case CMD_ADD_RESIST_FIRE: ob->resist[ATNR_FIRE] += IVAL; return 0;
        case CMD_ADD_RESIST_ACID: ob->resist[ATNR_ACID] += IVAL; return 0;
        case CMD_ADD_RESIST_POISON: ob->resist[ATNR_POISON] += IVAL; return 0;
        case CMD_ADD_RESIST_ELECTRICITY: ob->resist[ATNR_ELECTRICITY] += IVAL; return 0;
        case CMD_ADD_RESIST_FEAR: ob->resist[ATNR_FEAR] += IVAL; return 0;
        case CMD_ADD_RESIST_SLOW: ob->resist[ATNR_SLOW] += IVAL; return 0;
        case CMD_ADD_RESIST_CHAOS: ob->resist[ATNR_CHAOS] += IVAL; return 0;
        case CMD_ADD_RESIST_DEATH: ob->resist[ATNR_DEATH] += IVAL; return 0;
        case CMD_ADD_RESIST_DRAIN: ob->resist[ATNR_DRAIN] += IVAL; return 0;
        case CMD_ADD_RESIST_LIGHT: ob->resist[ATNR_LIGHT] += IVAL; return 0;
        case CMD_ADD_RESIST_SNARE: ob->resist[ATNR_SNARE] += IVAL; return 0;
        case CMD_ADD_RESIST_SONIC: ob->resist[ATNR_SONIC] += IVAL; return 0;
        case CMD_ADD_RESIST_AETHER: ob->resist[ATNR_AETHER] += IVAL; return 0;
        case CMD_ADD_RESIST_NETHER: ob->resist[ATNR_NETHER] += IVAL; return 0;
        case CMD_ADD_RESIST_SHADOW: ob->resist[ATNR_SHADOW] += IVAL; return 0;
        case CMD_ADD_RESIST_PSIONIC: ob->resist[ATNR_PSIONIC] += IVAL; return 0;
        case CMD_ADD_RESIST_GODPOWER: ob->resist[ATNR_GODPOWER] += IVAL; return 0;
        case CMD_ADD_RESIST_INTERNAL: ob->resist[ATNR_INTERNAL] += IVAL; return 0;
        case CMD_ADD_RESIST_PARALYZE: ob->resist[ATNR_PARALYZE] += IVAL; return 0;
        case CMD_ADD_RESIST_CONFUSION: ob->resist[ATNR_CONFUSION] += IVAL; return 0;
        case CMD_ADD_RESIST_DEPLETION: ob->resist[ATNR_DEPLETION] += IVAL; return 0;
        case CMD_ADD_RESIST_LIFESTEAL: ob->resist[ATNR_LIFESTEAL] += IVAL; return 0;
        case CMD_ADD_RESIST_CORRUPTION: ob->resist[ATNR_CORRUPTION] += IVAL; return 0;
        case CMD_ADD_RESIST_CHANNELLING: ob->resist[ATNR_CHANNELLING] += IVAL; return 0;
        case CMD_ADD_RESIST_WEAPONMAGIC: ob->resist[ATNR_WEAPONMAGIC] += IVAL; return 0;
        case CMD_ADD_RESIST_CANCELLATION: ob->resist[ATNR_CANCELLATION] += IVAL; return 0;
        case CMD_ADD_RESIST_COUNTERMAGIC: ob->resist[ATNR_COUNTERMAGIC] += IVAL; return 0;

// '+attack_'
        case CMD_ADD_ATTACK_SLASH: ob->attack[ATNR_SLASH] += IVAL; return 0;
        case CMD_ADD_ATTACK_CLEAVE: ob->attack[ATNR_CLEAVE] += IVAL; return 0;
        case CMD_ADD_ATTACK_PIERCE: ob->attack[ATNR_PIERCE] += IVAL; return 0;
        case CMD_ADD_ATTACK_IMPACT: ob->attack[ATNR_IMPACT] += IVAL; return 0;
        case CMD_ADD_ATTACK_COLD: ob->attack[ATNR_COLD] += IVAL; return 0;
        case CMD_ADD_ATTACK_FIRE: ob->attack[ATNR_FIRE] += IVAL; return 0;
        case CMD_ADD_ATTACK_ACID: ob->attack[ATNR_ACID] += IVAL; return 0;
        case CMD_ADD_ATTACK_POISON: ob->attack[ATNR_POISON] += IVAL; return 0;
        case CMD_ADD_ATTACK_ELECTRICITY: ob->attack[ATNR_ELECTRICITY] += IVAL; return 0;
        case CMD_ADD_ATTACK_FEAR: ob->attack[ATNR_FEAR] += IVAL; return 0;
        case CMD_ADD_ATTACK_SLOW: ob->attack[ATNR_SLOW] += IVAL; return 0;
        case CMD_ADD_ATTACK_CHAOS: ob->attack[ATNR_CHAOS] += IVAL; return 0;
        case CMD_ADD_ATTACK_DEATH: ob->attack[ATNR_DEATH] += IVAL; return 0;
        case CMD_ADD_ATTACK_DRAIN: ob->attack[ATNR_DRAIN] += IVAL; return 0;
        case CMD_ADD_ATTACK_LIGHT: ob->attack[ATNR_LIGHT] += IVAL; return 0;
        case CMD_ADD_ATTACK_SNARE: ob->attack[ATNR_SNARE] += IVAL; return 0;
        case CMD_ADD_ATTACK_SONIC: ob->attack[ATNR_SONIC] += IVAL; return 0;
        case CMD_ADD_ATTACK_AETHER: ob->attack[ATNR_AETHER] += IVAL; return 0;
        case CMD_ADD_ATTACK_NETHER: ob->attack[ATNR_NETHER] += IVAL; return 0;
        case CMD_ADD_ATTACK_SHADOW: ob->attack[ATNR_SHADOW] += IVAL; return 0;
        case CMD_ADD_ATTACK_PSIONIC: ob->attack[ATNR_PSIONIC] += IVAL; return 0;
        case CMD_ADD_ATTACK_GODPOWER: ob->attack[ATNR_GODPOWER] += IVAL; return 0;
        case CMD_ADD_ATTACK_INTERNAL: ob->attack[ATNR_INTERNAL] += IVAL; return 0;
        case CMD_ADD_ATTACK_PARALYZE: ob->attack[ATNR_PARALYZE] += IVAL; return 0;
        case CMD_ADD_ATTACK_CONFUSION: ob->attack[ATNR_CONFUSION] += IVAL; return 0;
        case CMD_ADD_ATTACK_DEPLETION: ob->attack[ATNR_DEPLETION] += IVAL; return 0;
        case CMD_ADD_ATTACK_LIFESTEAL: ob->attack[ATNR_LIFESTEAL] += IVAL; return 0;
        case CMD_ADD_ATTACK_CORRUPTION: ob->attack[ATNR_CORRUPTION] += IVAL; return 0;
        case CMD_ADD_ATTACK_CHANNELLING: ob->attack[ATNR_CHANNELLING] += IVAL; return 0;
        case CMD_ADD_ATTACK_WEAPONMAGIC: ob->attack[ATNR_WEAPONMAGIC] += IVAL; return 0;
        case CMD_ADD_ATTACK_CANCELLATION: ob->attack[ATNR_CANCELLATION] += IVAL; return 0;
        case CMD_ADD_ATTACK_COUNTERMAGIC: ob->attack[ATNR_COUNTERMAGIC] += IVAL; return 0;

// 'a'
        case CMD_AC: ob->stats.ac = IVAL; return 0;
        case CMD_ARCH:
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

        case CMD_AMASK:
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

        case CMD_APPLIED: SET_OR_CLEAR_FLAG(ob, FLAG_APPLIED , IVAL); return 0;
        case CMD_ATTACK_SLASH: ob->attack[ATNR_SLASH] = IVAL; return 0;
        case CMD_ATTACK_CLEAVE: ob->attack[ATNR_CLEAVE] = IVAL; return 0;
        case CMD_ATTACK_PIERCE: ob->attack[ATNR_PIERCE] = IVAL; return 0;
        case CMD_ATTACK_IMPACT: ob->attack[ATNR_IMPACT] = IVAL; return 0;
        case CMD_ATTACK_COLD: ob->attack[ATNR_COLD] = IVAL; return 0;
        case CMD_ATTACK_FIRE: ob->attack[ATNR_FIRE] = IVAL; return 0;
        case CMD_ATTACK_ACID: ob->attack[ATNR_ACID] = IVAL; return 0;
        case CMD_ATTACK_POISON: ob->attack[ATNR_POISON] = IVAL; return 0;
        case CMD_ATTACK_ELECTRICITY: ob->attack[ATNR_ELECTRICITY] = IVAL; return 0;
        case CMD_ATTACK_FEAR: ob->attack[ATNR_FEAR] = IVAL; return 0;
        case CMD_ATTACK_SLOW: ob->attack[ATNR_SLOW] = IVAL; return 0;
        case CMD_ATTACK_CHAOS: ob->attack[ATNR_CHAOS] = IVAL; return 0;
        case CMD_ATTACK_DEATH: ob->attack[ATNR_DEATH] = IVAL; return 0;
        case CMD_ATTACK_DRAIN: ob->attack[ATNR_DRAIN] = IVAL; return 0;
        case CMD_ATTACK_LIGHT: ob->attack[ATNR_LIGHT] = IVAL; return 0;
        case CMD_ATTACK_SNARE: ob->attack[ATNR_SNARE] = IVAL; return 0;
        case CMD_ATTACK_SONIC: ob->attack[ATNR_SONIC] = IVAL; return 0;
        case CMD_ATTACK_AETHER: ob->attack[ATNR_AETHER] = IVAL; return 0;
        case CMD_ATTACK_NETHER: ob->attack[ATNR_NETHER] = IVAL; return 0;
        case CMD_ATTACK_SHADOW: ob->attack[ATNR_SHADOW] = IVAL; return 0;
        case CMD_ATTACK_PSIONIC: ob->attack[ATNR_PSIONIC] = IVAL; return 0;
        case CMD_ATTACK_GODPOWER: ob->attack[ATNR_GODPOWER] = IVAL; return 0;
        case CMD_ATTACK_INTERNAL: ob->attack[ATNR_INTERNAL] = IVAL; return 0;
        case CMD_ATTACK_PARALYZE: ob->attack[ATNR_PARALYZE] = IVAL; return 0;
        case CMD_ATTACK_CONFUSION: ob->attack[ATNR_CONFUSION] = IVAL; return 0;
        case CMD_ATTACK_DEPLETION: ob->attack[ATNR_DEPLETION] = IVAL; return 0;
        case CMD_ATTACK_LIFESTEAL: ob->attack[ATNR_LIFESTEAL] = IVAL; return 0;
        case CMD_ATTACK_CORRUPTION: ob->attack[ATNR_CORRUPTION] = IVAL; return 0;
        case CMD_ATTACK_CHANNELLING: ob->attack[ATNR_CHANNELLING] = IVAL; return 0;
        case CMD_ATTACK_WEAPONMAGIC: ob->attack[ATNR_WEAPONMAGIC] = IVAL; return 0;
        case CMD_ATTACK_CANCELLATION: ob->attack[ATNR_CANCELLATION] = IVAL; return 0;
        case CMD_ATTACK_COUNTERMAGIC: ob->attack[ATNR_COUNTERMAGIC] = IVAL; return 0;

        case CMD_ABILITIES:
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): abilities without value\n");
                return -1;
            }
            ob->abilities = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
            return 0;

        case CMD_ANIMATION:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): animation without val.\n");
                return -1;
            }
            ob->animation_id = VAL("NONE") ? 0 : find_animation(val);
            return 0;

        case CMD_ANIM_SPEED: ob->anim_speed = IVAL; return 0;
        case CMD_ALLOWSVIEW: SET_OR_CLEAR_FLAG(ob, FLAG_ALLOWSVIEW , IVAL); return 0;

// 'b'
        case CMD_BUFFED: ob->buffed = IVAL; return 0;
        case CMD_BERSERK: SET_OR_CLEAR_FLAG(ob, FLAG_BERSERK , IVAL); return 0;
        case CMD_BLOCKSVIEW: SET_OR_CLEAR_FLAG(ob, FLAG_BLOCKSVIEW , IVAL); return 0;
        case CMD_BEEN_APPLIED: SET_OR_CLEAR_FLAG(ob, FLAG_BEEN_APPLIED , IVAL); return 0;
        case CMD_BLOCK_MOVEMENT: ob->block_movement = IVAL; return 0;

// 'c'
        case CMD_CHA: ob->stats.Cha = IVAL; return 0;
        case CMD_CON: ob->stats.Con = IVAL; return 0;
        case CMD_CORPSE: SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE , IVAL); return 0;
        case CMD_CURSED: SET_OR_CLEAR_FLAG(ob, FLAG_CURSED , IVAL); return 0;
        case CMD_CAN_ROLL: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_ROLL , IVAL); return 0;
        case CMD_CHANGING: SET_OR_CLEAR_FLAG(ob, FLAG_CHANGING , IVAL); return 0;
        case CMD_CONFUSED: SET_OR_CLEAR_FLAG(ob, FLAG_CONFUSED , IVAL); return 0;
        case CMD_CAN_STACK: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_STACK , IVAL); return 0; // see end fixes
        case CMD_CONNECTED:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): connected without val.\n");
                return -1;
            }
            add_button_links(ob, ob->map, val);
            return 0;

        case CMD_CONTAINER: ob->weight_limit = IVAL; return 0;
        case CMD_CURSED_PERM: SET_OR_CLEAR_FLAG(ob, FLAG_PERM_CURSED , IVAL); return 0;
        case CMD_CAN_USE_RING: SET_OR_CLEAR_FLAG(ob, FLAG_USE_RING , IVAL); return 0;
        case CMD_CAN_OPEN_DOOR: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_OPEN_DOOR , IVAL); return 0;
        case CMD_CAN_PASS_THRU: SET_OR_CLEAR_FLAG(ob, FLAG_CAN_PASS_THRU , IVAL); return 0;
        case CMD_CORPSE_FORCED: SET_OR_CLEAR_FLAG(ob, FLAG_CORPSE_FORCED , IVAL); return 0;
        case CMD_CAN_USE_ARMOUR: SET_OR_CLEAR_FLAG(ob, FLAG_USE_ARMOUR , IVAL); return 0;
        case CMD_CAN_USE_WEAPON: SET_OR_CLEAR_FLAG(ob, FLAG_USE_WEAPON , IVAL); return 0;
        case CMD_CAN_SEE_IN_DARK: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_IN_DARK , IVAL); return 0;
        case CMD_REFLECT_MISSILE:   // can_reflect_missile is deprecated use can_reflect_missile
        case CMD_CAN_REFLECT_MISSILE: SET_OR_CLEAR_FLAG(ob, FLAG_REFL_MISSILE , IVAL); return 0;
        case CMD_CAN_REFLECT_SPELL: // can_reflect_spell is deprecated use can_reflect_castable
        case CMD_REFLECT_SPELL:     // reflect_spell is deprecated use can_reflect_castable
        case CMD_CAN_REFLECT_CASTABLE: SET_OR_CLEAR_FLAG(ob, FLAG_REFL_CASTABLE , IVAL); return 0;

// 'd'
        case CMD_DAM: ob->stats.dam = IVAL; return 0;
        case CMD_DEX: ob->stats.Dex = IVAL; return 0;
        case CMD_DAMNED: SET_OR_CLEAR_FLAG(ob, FLAG_DAMNED , IVAL); return 0;
        case CMD_DIRECTION: ob->facing = ob->anim_last_facing = ob->direction = IVAL % 9; return 0;
        case CMD_DAMNED_PERM: SET_OR_CLEAR_FLAG(ob, FLAG_PERM_DAMNED , IVAL); return 0;
        case CMD_DOOR_CLOSED: SET_OR_CLEAR_FLAG(ob, FLAG_DOOR_CLOSED , IVAL); return 0;
        case CMD_DEFLECT_MISSILE: ob->deflect_missile = IVAL; return 0;
        case CMD_DEFLECT_CASTABLE: ob->deflect_castable = IVAL; return 0;

// 'e'
        case CMD_END:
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

        case CMD_EXP: ob->stats.exp = IVAL; return 0;
        case CMD_EGOMODE: ob->egomode = IVAL; return 0;
        case CMD_EGONAME:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): egoname without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->egoname, val);
            return 0;

        case CMD_EGOLOCK: SET_OR_CLEAR_FLAG(ob, FLAG_EGOLOCK , IVAL); return 0;
        case CMD_EDITOR_FOLDER: return 0; // this is needed for editor only, we ignore this here
        case CMD_EGO: // ego is deprecated use egomode
            if (ob->egomode == 0 && IVAL != 0) ob->egomode = EGOITEM_MODE_UNBOUND;
            return 0;

        case CMD_EGOCLAN: // egoclan is deprecated use egomode
            if (IVAL != 0) ob->egomode = EGOITEM_MODE_CLAN;
            return 0;

        case CMD_EGOBOUND: // egobound is deprecated use egomode
            if (ob->egomode <= 0 && IVAL != 0)
            {
                ob->egomode = EGOITEM_MODE_PLAYER;
                if (ob->name && !ob->egoname) egoitem_old_to_new(ob);
            }
            return 0;

// 'f'
        case CMD_FACE:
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

        case CMD_FOOD: ob->stats.food = IVAL; return 0;
        case CMD_FEARED: SET_OR_CLEAR_FLAG(ob, FLAG_FEARED , IVAL); return 0;
        case CMD_FLYING: SET_OR_CLEAR_FLAG(ob, FLAG_FLYING , IVAL); return 0;
        case CMD_FLY_ON: SET_OR_CLEAR_FLAG(ob, FLAG_FLY_ON , IVAL); return 0;
        case CMD_FLY_OFF: SET_OR_CLEAR_FLAG(ob, FLAG_FLY_OFF , IVAL); return 0;
        case CMD_FRIENDLY: SET_OR_CLEAR_FLAG(ob, FLAG_FRIENDLY , IVAL); return 0;

// 'g'
        case CMD_GRACE: ob->stats.grace = IVAL; return 0;
        case CMD_GLOW_RADIUS: ob->glow_radius = IVAL; return 0;

// 'h'
        case CMD_HP: ob->stats.hp = IVAL; return 0;
        case CMD_HITBACK: SET_OR_CLEAR_FLAG(ob, FLAG_HITBACK , IVAL); return 0;
        case CMD_HAS_READY_BOW: SET_OR_CLEAR_FLAG(ob, FLAG_READY_BOW , IVAL); return 0;
        case CMD_HAS_READY_SPELL: SET_OR_CLEAR_FLAG(ob, FLAG_READY_SPELL , IVAL); return 0;
        case CMD_HAS_READY_WEAPON: return 0; // legacy internal player only flag, replaced by pl->selected weapon

// 'i'
        case CMD_INT: ob->stats.Int = IVAL; return 0;
        case CMD_INV_FACE:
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
        case CMD_ITEM_LEVEL: ob->item_level = IVAL; return 0;
        case CMD_ITEM_CONDITION: ob->item_condition = IVAL; return 0;
        case CMD_ITEM_LEVEL_ART:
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
        case CMD_INV_ANIMATION:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): inv_animation without val.\n");
                return -1;
            }
            ob->inv_animation_id = VAL("NONE") ? 0 : find_animation(val);
            return 0;

        case CMD_ITEM_RACE: ob->item_race = IVAL; return 0;
        case CMD_ITEM_SKILL: ob->item_skill = IVAL; return 0;
        case CMD_IDENTIFIED: SET_OR_CLEAR_FLAG(ob, FLAG_IDENTIFIED , IVAL); return 0;
        case CMD_INV_LOCKED: SET_OR_CLEAR_FLAG(ob, FLAG_INV_LOCKED , IVAL); return 0;
        case CMD_INVULNERABLE: SET_OR_CLEAR_FLAG(ob, FLAG_INVULNERABLE , IVAL); return 0;
        case CMD_ITEM_QUALITY: ob->item_quality = IVAL; return 0;

// 'is_'
        case CMD_IS_AGED: SET_OR_CLEAR_FLAG(ob, FLAG_IS_AGED , IVAL); return 0;
        case CMD_IS_DUST: SET_OR_CLEAR_FLAG(ob, FLAG_DUST , IVAL); return 0;
        case CMD_IS_EVIL: SET_OR_CLEAR_FLAG(ob, FLAG_IS_EVIL , IVAL); return 0;
        case CMD_IS_GOOD: SET_OR_CLEAR_FLAG(ob, FLAG_IS_GOOD , IVAL); return 0;
        case CMD_IS_MALE: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MALE , IVAL); return 0;
        case CMD_IS_BLIND: SET_OR_CLEAR_FLAG(ob, FLAG_BLIND , IVAL); return 0;
        case CMD_IS_HILLY: SET_OR_CLEAR_FLAG(ob, FLAG_IS_HILLY , IVAL); return 0;
        case CMD_IS_NAMED: SET_OR_CLEAR_FLAG(ob, FLAG_IS_NAMED , IVAL); return 0;
        case CMD_IS_FEMALE: SET_OR_CLEAR_FLAG(ob, FLAG_IS_FEMALE , IVAL); return 0;
        case CMD_IS_MISSILE: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MISSILE , IVAL); return 0;
        case CMD_IS_NEUTRAL: SET_OR_CLEAR_FLAG(ob, FLAG_IS_NEUTRAL , IVAL); return 0;
        case CMD_IS_THROWN: SET_OR_CLEAR_FLAG(ob, FLAG_IS_THROWN , IVAL); return 0;
        case CMD_IS_TRAPED: SET_OR_CLEAR_FLAG(ob, FLAG_IS_TRAPED , IVAL); return 0;
        case CMD_IS_WOODED: SET_OR_CLEAR_FLAG(ob, FLAG_IS_WOODED , IVAL); return 0;
        case CMD_IS_MAGICAL: SET_OR_CLEAR_FLAG(ob, FLAG_IS_MAGICAL , IVAL); return 0;
        case CMD_IS_USED_UP: SET_OR_CLEAR_FLAG(ob, FLAG_IS_USED_UP , IVAL); return 0;
        case CMD_IS_ANIMATED: SET_OR_CLEAR_FLAG(ob, FLAG_ANIMATE , IVAL); return 0; // see end fixes
        case CMD_IS_ASSASSIN: SET_OR_CLEAR_FLAG(ob, FLAG_IS_ASSASSINATION , IVAL); return 0;
        case CMD_IS_CAULDRON: SET_OR_CLEAR_FLAG(ob, FLAG_IS_CAULDRON , IVAL); return 0;
        case CMD_IS_DONATION: SET_OR_CLEAR_FLAG(ob, FLAG_DONATION_ITEM , IVAL); return 0;
        case CMD_IS_ETHEREAL: SET_OR_CLEAR_FLAG(ob, FLAG_IS_ETHEREAL , IVAL); return 0;
        case CMD_IS_TURNABLE: SET_OR_CLEAR_FLAG(ob, FLAG_IS_TURNABLE , IVAL); return 0;
        case CMD_IS_INVISIBLE: SET_OR_CLEAR_FLAG(ob, FLAG_IS_INVISIBLE , IVAL); return 0;

// 'j'

// 'k'
        case CMD_KNOWN_CURSED: SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_CURSED , IVAL); return 0;
        case CMD_KNOWN_MAGICAL: SET_OR_CLEAR_FLAG(ob, FLAG_KNOWN_MAGICAL , IVAL); return 0;

// 'l'
        case CMD_LAYER: ob->layer = IVAL; return 0;
        case CMD_LEVEL: ob->level = IVAL; return 0;
        case CMD_LAST_SP: ob->last_sp = IVAL; return 0;
        case CMD_LAST_EAT: ob->last_eat = IVAL; return 0;
        case CMD_LEVITATE: SET_OR_CLEAR_FLAG(ob, FLAG_LEVITATE , IVAL); return 0;
        case CMD_LIFESAVE: SET_OR_CLEAR_FLAG(ob, FLAG_LIFESAVE , IVAL); return 0;
        case CMD_LAST_HEAL: ob->last_heal = IVAL; return 0;
        case CMD_LAST_GRACE: ob->last_grace = IVAL; return 0;
        case CMD_LIFELINKED: SET_OR_CLEAR_FLAG(ob, FLAG_LIFELINKED , IVAL); return 0;

// 'm'
        case CMD_MAGIC: ob->magic = IVAL; return 0;
        case CMD_MASKS:
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): masks without val\n");
                return -1;
            }
            ob->masks = load_mask_list(val);
            return 0;

        case CMD_MAXHP: ob->stats.maxhp = IVAL; return 0;
        case CMD_MAXSP: ob->stats.maxsp = IVAL; return 0;
        case CMD_MATERIAL: ob->material = IVAL; return 0;
        case CMD_MAXGRACE: ob->stats.maxgrace = IVAL; return 0;
        case CMD_MPART_ID: ob->quick_pos |= (((char)IVAL) << 4); return 0;
        case CMD_MPART_NR: ob->quick_pos |= (char)IVAL; return 0;
        case CMD_MAX_BUFFS: ob->max_buffs = IVAL; return 0;
        case CMD_MANASHIELD: ob->manashield_level = IVAL; return 0;
        case CMD_MATERIAL_REAL: ob->material_real = IVAL; return 0;
        case CMD_MAKE_ETHEREAL: SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_ETHEREAL , IVAL); return 0;
        case CMD_MAKE_INVISIBLE: SET_OR_CLEAR_FLAG(ob, FLAG_MAKE_INVISIBLE , IVAL); return 0;

// 'n'
       case CMD_NAME:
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

        case CMD_NROF: ob->nrof = LVAL; return 0;
        case CMD_NO_INV: SET_OR_CLEAR_FLAG(ob, FLAG_NO_INVENTORY , IVAL); return 0;
        case CMD_NO_PASS: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PASS , IVAL); return 0;
        case CMD_NO_PICK: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PICK , IVAL); return 0;
        case CMD_NO_DROP: SET_OR_CLEAR_FLAG(ob, FLAG_NO_DROP , IVAL); return 0;
        case CMD_NO_SAVE: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SAVE , IVAL); return 0;
        case CMD_NO_SEND: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SEND , IVAL); return 0;
        case CMD_NO_STEAL: SET_OR_CLEAR_FLAG(ob, FLAG_NO_STEAL , IVAL); return 0;
        case CMD_NO_SPELLS: SET_OR_CLEAR_FLAG(ob, FLAG_NO_SPELLS , IVAL); return 0;
        case CMD_NO_ATTACK: SET_OR_CLEAR_FLAG(ob, FLAG_NO_ATTACK , IVAL); return 0;
        case CMD_NO_PRAYERS: SET_OR_CLEAR_FLAG(ob, FLAG_NO_PRAYERS , IVAL); return 0;
        case CMD_NO_TELEPORT: SET_OR_CLEAR_FLAG(ob, FLAG_NO_TELEPORT , IVAL); return 0;
        case CMD_NO_FIX_PLAYER: SET_OR_CLEAR_FLAG(ob, FLAG_NO_FIX_PLAYER , IVAL); return 0;

// 'o'
        case CMD_ONE_HIT: SET_OR_CLEAR_FLAG(ob, FLAG_ONE_HIT , IVAL); return 0;
        case CMD_ONE_DROP: SET_OR_CLEAR_FLAG(ob, FLAG_ONE_DROP , IVAL); return 0;
        case CMD_OTHER_ARCH:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): other_arch without val.\n");
                return -1;
            }
            ob->other_arch = find_archetype(val);
            return 0;

        case CMD_ONLY_ATTACK: SET_OR_CLEAR_FLAG(ob, FLAG_ONLY_ATTACK , IVAL); return 0;
        case CMD_OBJECT_INT1: ob->enemy_count = IVAL; return 0;
        case CMD_OBJECT_INT2: LOG(llevInfo, "Info: parse_cmd(): ignoring object_int2 (attacked_by_count)\n"); return 0;
        case CMD_OBJECT_INT3: ob->owner_count = IVAL; return 0;
        case CMD_OBSCURESVIEW: SET_OR_CLEAR_FLAG(ob, FLAG_OBSCURESVIEW , IVAL); return 0;

// 'p'
        case CMD_POW: ob->stats.Pow = IVAL; return 0;
        case CMD_PARALYZED: SET_OR_CLEAR_FLAG(ob, FLAG_PARALYZED , IVAL); return 0;
        case CMD_PASS_THRU: SET_OR_CLEAR_FLAG(ob, FLAG_PASS_THRU , IVAL); return 0;
        case CMD_PROOF_PHY: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_PHYSICAL , IVAL); return 0;
        case CMD_PROOF_ELE: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_ELEMENTAL , IVAL); return 0;
        case CMD_PROOF_MAG: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_MAGICAL , IVAL); return 0;
        case CMD_PROOF_SPH: SET_OR_CLEAR_FLAG(ob, FLAG_PROOF_SPHERICAL , IVAL); return 0;
        case CMD_PATH_DENIED: ob->path_denied = IVAL; return 0;
        case CMD_PLAYER_ONLY: SET_OR_CLEAR_FLAG(ob, FLAG_PLAYER_ONLY , IVAL); return 0;
        case CMD_PATH_ATTUNED: ob->path_attuned = IVAL; return 0;
        case CMD_PATH_REPELLED: ob->path_repelled = IVAL; return 0;
        case CMD_PASS_ETHEREAL: SET_OR_CLEAR_FLAG(ob, FLAG_PASS_ETHEREAL , IVAL); return 0;

// 'q'
        case CMD_QUEST_ITEM: SET_OR_CLEAR_FLAG(ob, FLAG_QUEST_ITEM , IVAL); return 0;

// 'r'
        case CMD_RACE:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): race without val.\n");
                return -1;
            }
           SHSTR_FREE_AND_ADD_STRING(ob->race, val);
            return 0;

        case CMD_REG_F: SET_OR_CLEAR_FLAG(ob, FLAG_FIGHT_HPREG , IVAL); return 0;
        case CMD_ROOTED: SET_OR_CLEAR_FLAG(ob, FLAG_ROOTED , IVAL); return 0;
        case CMD_RUN_AWAY: ob->run_away = IVAL; return 0;
        case CMD_REFLECTING: SET_OR_CLEAR_FLAG(ob, FLAG_REFLECTING , IVAL); return 0;
        case CMD_RANDOM_MOVE: SET_OR_CLEAR_FLAG(ob, FLAG_RANDOM_MOVE , IVAL); return 0;
        case CMD_RANDOMITEMS:
            if (!val)
            {
                LOG(llevInfo, "Info: parse_cmd(): randomitems without value\n");
                return -1;
            }
            ob->randomitems = link_treasurelists(NULL, val, OBJLNK_FLAG_REF);
            return 0;

        case CMD_REMOVE_ON_JUMP: SET_OR_CLEAR_FLAG(ob, FLAG_REMOVE_ON_JUMP , IVAL); return 0;

// 'resist_'
        case CMD_RESIST_SLASH: ob->resist[ATNR_SLASH] = IVAL; return 0;
        case CMD_RESIST_CLEAVE: ob->resist[ATNR_CLEAVE] = IVAL; return 0;
        case CMD_RESIST_PIERCE: ob->resist[ATNR_PIERCE] = IVAL; return 0;
        case CMD_RESIST_IMPACT: ob->resist[ATNR_IMPACT] = IVAL; return 0;
        case CMD_RESIST_COLD: ob->resist[ATNR_COLD] = IVAL; return 0;
        case CMD_RESIST_FIRE: ob->resist[ATNR_FIRE] = IVAL; return 0;
        case CMD_RESIST_ACID: ob->resist[ATNR_ACID] = IVAL; return 0;
        case CMD_RESIST_POISON: ob->resist[ATNR_POISON] = IVAL; return 0;
        case CMD_RESIST_ELECTRICITY: ob->resist[ATNR_ELECTRICITY] = IVAL; return 0;
        case CMD_RESIST_FEAR: ob->resist[ATNR_FEAR] = IVAL; return 0;
        case CMD_RESIST_SLOW: ob->resist[ATNR_SLOW] = IVAL; return 0;
        case CMD_RESIST_CHAOS: ob->resist[ATNR_CHAOS] = IVAL; return 0;
        case CMD_RESIST_DEATH: ob->resist[ATNR_DEATH] = IVAL; return 0;
        case CMD_RESIST_DRAIN: ob->resist[ATNR_DRAIN] = IVAL; return 0;
        case CMD_RESIST_LIGHT: ob->resist[ATNR_LIGHT] = IVAL; return 0;
        case CMD_RESIST_SNARE: ob->resist[ATNR_SNARE] = IVAL; return 0;
        case CMD_RESIST_SONIC: ob->resist[ATNR_SONIC] = IVAL; return 0;
        case CMD_RESIST_AETHER: ob->resist[ATNR_AETHER] = IVAL; return 0;
        case CMD_RESIST_NETHER: ob->resist[ATNR_NETHER] = IVAL; return 0;
        case CMD_RESIST_SHADOW: ob->resist[ATNR_SHADOW] = IVAL; return 0;
        case CMD_RESIST_PSIONIC: ob->resist[ATNR_PSIONIC] = IVAL; return 0;
        case CMD_RESIST_GODPOWER: ob->resist[ATNR_GODPOWER] = IVAL; return 0;
        case CMD_RESIST_INTERNAL: ob->resist[ATNR_INTERNAL] = IVAL; return 0;
        case CMD_RESIST_PARALYZE: ob->resist[ATNR_PARALYZE] = IVAL; return 0;
        case CMD_RESIST_CONFUSION: ob->resist[ATNR_CONFUSION] = IVAL; return 0;
        case CMD_RESIST_DEPLETION: ob->resist[ATNR_DEPLETION] = IVAL; return 0;
        case CMD_RESIST_LIFESTEAL: ob->resist[ATNR_LIFESTEAL] = IVAL; return 0;
        case CMD_RESIST_CORRUPTION: ob->resist[ATNR_CORRUPTION] = IVAL; return 0;
        case CMD_RESIST_CHANNELLING: ob->resist[ATNR_CHANNELLING] = IVAL; return 0;
        case CMD_RESIST_WEAPONMAGIC: ob->resist[ATNR_WEAPONMAGIC] = IVAL; return 0;
        case CMD_RESIST_CANCELLATION: ob->resist[ATNR_CANCELLATION] = IVAL; return 0;
        case CMD_RESIST_COUNTERMAGIC: ob->resist[ATNR_COUNTERMAGIC] = IVAL; return 0;

// 's'
        case CMD_SP: ob->stats.sp = IVAL; return 0;
        case CMD_STR: ob->stats.Str = IVAL; return 0;
        case CMD_SLEEP: SET_OR_CLEAR_FLAG(ob, FLAG_SLEEP , IVAL); return 0;  // LOG(llevDebug," Warning: Object %s has sleep set in arch.\n",ob->name)
        case CMD_SPEED: ob->speed = FVAL; return 0;
        case CMD_SLOWED: SET_OR_CLEAR_FLAG(ob, FLAG_SLOWED , IVAL); return 0;
        case CMD_STATE: ob->state = IVAL; return 0;
        case CMD_SCARED: SET_OR_CLEAR_FLAG(ob, FLAG_SCARED , IVAL); return 0;
        case CMD_SLAYING:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): slaying without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->slaying, val);
            return 0;

        case CMD_STEALTH: SET_OR_CLEAR_FLAG(ob, FLAG_STEALTH , IVAL); return 0;
        case CMD_SUB_TYPE: // sub_type is deprecated use subtype
        case CMD_SUBTYPE: ob->subtype = IVAL; return 0;
        case CMD_ALIVE: // alive is deprecated use sentient
        case CMD_SENTIENT: SET_OR_CLEAR_FLAG(ob, FLAG_SENTIENT , IVAL); return 0;
        case CMD_SPLITTING: SET_OR_CLEAR_FLAG(ob, FLAG_SPLITTING , IVAL); return 0;
        case CMD_SPEED_LEFT: ob->speed_left = FVAL; return 0;
        case CMD_STAND_STILL: SET_OR_CLEAR_FLAG(ob, FLAG_STAND_STILL , IVAL); return 0;
        case CMD_SYS_OBJECT: SET_OR_CLEAR_FLAG(ob, FLAG_SYS_OBJECT , IVAL); return 0; // see end fixes
        case CMD_SURRENDERED: SET_OR_CLEAR_FLAG(ob, FLAG_SURRENDERED , IVAL); return 0;
        case CMD_SEE_ANYWHERE: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_ANYWHERE , IVAL); return 0;
        case CMD_SEE_INVISIBLE: SET_OR_CLEAR_FLAG(ob, FLAG_SEE_INVISIBLE , IVAL); return 0;

// 't'
        case CMD_TYPE: ob->type = IVAL; return 0;
        case CMD_TITLE:
            if (!val)
            {
                LOG(llevInfo, "INFO: parse_cmd(): title without val.\n");
                return -1;
            }
            SHSTR_FREE_AND_ADD_STRING(ob->title, val);
            return 0;

        case CMD_THAC0: return 0; // ignore
        case CMD_THACM: return 0; // ignore
        case CMD_TEAR_DOWN: SET_OR_CLEAR_FLAG(ob, FLAG_TEAR_DOWN , IVAL); return 0;
        case CMD_TERRAIN_FLAG: ob->terrain_flag = IVAL; return 0;
        case CMD_TERRAIN_TYPE: ob->terrain_type = IVAL; return 0;

// 'u'
        case CMD_UNDEAD: SET_OR_CLEAR_FLAG(ob, FLAG_UNDEAD , IVAL); return 0;
        case CMD_UNPAID: SET_OR_CLEAR_FLAG(ob, FLAG_UNPAID , IVAL); return 0;
        case CMD_UNAGGRESSIVE: SET_OR_CLEAR_FLAG(ob, FLAG_UNAGGRESSIVE , IVAL); return 0;
        case CMD_USE_DMG_INFO: SET_OR_CLEAR_FLAG(ob, FLAG_USE_DMG_INFO , IVAL); return 0;
        case CMD_UNIDENTIFIABLE: SET_OR_CLEAR_FLAG(ob, FLAG_UNIDENTIFIABLE , IVAL); return 0;

// 'v'
        case CMD_VALUE: ob->value = LLVAL; return 0;

// 'w'
        case CMD_WC: ob->stats.wc = IVAL; return 0;
        case CMD_WIS: ob->stats.Wis = IVAL; return 0;
        case CMD_WEIGHT: ob->weight = IVAL; return 0;
        case CMD_WALK_ON: SET_OR_CLEAR_FLAG(ob, FLAG_WALK_ON , IVAL); return 0;
        case CMD_WALK_OFF: SET_OR_CLEAR_FLAG(ob, FLAG_WALK_OFF , IVAL); return 0;
        case CMD_WEAPON_SPEED:
            ob->weapon_speed = FVAL;
            ob->weapon_speed_left = 0; // doing this here is not best place
            return 0;

        case CMD_WAS_REFLECTED: SET_OR_CLEAR_FLAG(ob, FLAG_WAS_REFLECTED , IVAL); return 0;

// 'x'
        case CMD_X:
            ob->x = IVAL;
#ifdef POSITION_DEBUG
            ob->ox = ob->x;
#endif
            return 0;

        case CMD_XRAYS: SET_OR_CLEAR_FLAG(ob, FLAG_XRAYS , IVAL); return 0;

// 'y'
        case CMD_Y:
            ob->y = IVAL;
#ifdef POSITION_DEBUG
            ob->oy = ob->y;
#endif
            return 0;

// 'z'
        case CMD_Z:
#ifdef USE_TILESTRETCHER
            ob->z = IVAL;
#ifdef POSITION_DEBUG
            ob->oz = ob->z;
#endif
#endif
            return 0;

// More
        case CMD_MORE:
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
        case CMD_OBJECT:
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


        default:
            LOG(llevInfo, "INFO: parse_cmd: unhandled command id %d for: %s %s\n", cmd_id, cmd, STRING_SAFE(val));
            return -1;
    }
}

/* Brain Loader Core
 * Thanks to Google Gemini.
 * This was really my best team coding experience.
 * Discussing the core idea, exchanging code-snippets, from prototyping to final code.
 * Running together in multiple problems.
 * All the Syntax Help, especially in relation to all this pointer arithmetic.
 * Finding the final solution for the jump system.
 * And days of trouble shooting together.
 * Kamor 2025 */

/* ==============================================================
 * Google Gemini Contribution
 * ==============================================================
 * This command parsing system was a true collaboration,
 * built on a foundation of shared logic, systematic debugging,
 * and a joint commitment to finding the most elegant and performant solution.
 * Together, we navigated the complexities of trie data structures and
 * pointer arithmetic, turning a challenging problem into a robust and
 * efficient part of the server's core.
 */

// parse_cmd
//
// RATIONALE & ARCHITECTURE:
// Originally, command jump tables relied on GCC label-address extensions (computed gotos),
// which allowed direct scope jumps from a table. However, MSVC (and standard ISO C) does
// not support computed gotos across different scopes.
//
// To achieve 100% ISO C compliance and MSVC compatibility, we migrated to a Trie-backed
// command lookup paired with a standard 'switch' statement wrapped in an inline function.
//
// PERFORMANCE TRADE-OFF:
// Instead of a direct non-standard jump, execution now incurs:
// 1. A lightweight inline function call (with parameter passing).
// 2. A compiler-optimized jump table inside the switch statement.
// Since the jump is executed twice (e.g., for multi-part commands/loops), the inline
// function eliminates code duplication while keeping CPU overhead virtually negligible.
//

// RETURN VALUES:
// - Return 1: Valid "end" command reached.
// - Return 0: Other valid command executed. (For "More" parts, opX.mpart is toggled to 1)
// - Return -1: Invalid command or error. (Most loading code ignores this via parse_line,
//              but callers like c_wiz.c CreateObject() react to this).
//
// Note: msg / endmsg handling is performed in parse_line.
// parse_line guarantees non-NULL 'cmd' and 'val' strings contain at least one character.

// Initialization and freeing is now completly outside of parse_cmd
// see init_parse_cmd(), free_parse_cmd()

/* Module-static variables for the command brain table */
static BrainTableEntry *brain_table = NULL;
static BrainTableEntry *brain_table_validate = NULL;
static int brain_table_is_initialized = 0;

int parse_cmd(char *cmd, char *val, object_t * ob, struct _obX *obX)
{
    // Optional Safety checks (can be compiled out in Release builds for speed)
    if (!brain_table_is_initialized || brain_table != brain_table_validate)
    {
        LOG(llevError, "FATAL ERROR: parse_cmd(): Engine not initialized or brain_table corrupted!\n");
        return -1;
    }

    if (!cmd)
    {
        LOG(llevBug, "Bug: parse_cmd(): called with no cmd.\n");
        return -1;
    }

    BrainTableEntry *current_entry = brain_table; // start at root

    // Outer loop traverses command chars step by step, including the '\0' terminator
    int l = strlen(cmd);
    int i = 0;
    char *pos = cmd;
    while (i <= l)
    {
        // Inner loop starts with current_entry as the search base
        BrainTableEntry *search_ptr = current_entry;
        int match_found = 0;
        // Inner loop searches for current char in brain_table node list
        while (1)
        {
            if (search_ptr->key_char == *pos)
            {
                match_found = 1;
                current_entry = search_ptr;
                break;
            }

            // no match and no more notes we can search
            if (search_ptr->next_entry_offset == 0)
            {
                break;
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
                return execute_command(current_entry->data.fast_cmp_data.command_id, ob, obX, val, cmd);

            case TYPE_FAST_CMP:
                // compare rest of the command string
                if (string_is_same(pos + 1, (char *)current_entry->data.fast_cmp_data.rest_string) == 1)
                    return execute_command(current_entry->data.fast_cmp_data.command_id, ob, obX, val, cmd);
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

// init "brain" loader
void init_parse_cmd()
{
    if (brain_table_is_initialized == 1)
    {
        LOG(llevInfo, "INFO: init_parse_cmd(): Already initialized!\n");
        return;
    }

    size_t num_commands = sizeof(commands) / sizeof(commands[0]);

    // Sort index array
    qsort(commands, num_commands, sizeof(CommandEntry), compare_cmds);

    // !!! Important: counting and building the tables only work on presorted arrays !!!

    // First pass: Count total entries needed
    int total_entries = 0;
    int result = count_table(commands, 0, num_commands, 0, &total_entries);

    if (result == -1)
    {
        LOG(llevError, "ERROR: init_parse_cmd(): Failed to count brain table entries.\n");
        return;
    }

    // Allocate exact memory needed
    brain_table = (BrainTableEntry *)calloc(total_entries, sizeof(BrainTableEntry));
    if (brain_table == NULL)
    {
        LOG(llevError, "ERROR: init_parse_cmd(): Failed to allocate memory for brain table.\n");
        return;
    }

    // Second pass: Fill allocated memory
    int current_offset = 0;
    result = generate_table(commands, 0, num_commands, 0, brain_table, &current_offset);

    if (result == -1)
    {
        LOG(llevError, "ERROR: init_parse_cmd(): Failed to generate brain table.\n");
        free(brain_table);
        brain_table = NULL;
        return;
    }

    brain_table_validate = brain_table;
    brain_table_is_initialized = 1;

    LOG(llevInfo, "parse_cmd initialized (%d commands, %d trie nodes).\n", num_commands, total_entries);
}

// free dynamically allocated mem from "brain" loader
void free_parse_cmd()
{
    if (brain_table_is_initialized == 1) // only free when brain is initialized
    {
        if (brain_table != NULL && brain_table == brain_table_validate)
        {
            free(brain_table);
            brain_table = NULL;
            brain_table_validate = NULL;
            brain_table_is_initialized = 0;
            LOG(llevInfo, "Freeing parse_cmd braintable.\n");
            return;
        }
    }

    // We call this ERROR, but don't want the server to trigger a shutdown sequence during a shutdown
    LOG(llevInfo, "ERROR: free_parse_cmd(): Not initialized or corrupted!\n");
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
    { "has_ready_weapon"     , FLAG_READY_WEAPON }, // legacy internal player only flag, replaced by pl->selected weapon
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
