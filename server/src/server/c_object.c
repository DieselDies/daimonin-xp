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

int command_uskill(object_t *pl, char *params)
{
    if (!params)
        return 1;

    if (pl->type == PLAYER)
        CONTR(pl)->rest_mode = 0;

    if (!use_skill(pl, params))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }
    else
    {
        return COMMANDS_RTN_VAL_OK;
    }
}

int command_rskill(object_t *pl, char *params)
{
    int skillno;

    if (!params)
        return 1;

    if (pl->type == PLAYER)
        CONTR(pl)->rest_mode = 0;

    if ((skillno = lookup_skill_by_name(params)) == -1)
    {
        ndi(NDI_UNIQUE, 0, pl, "Couldn't find the skill %s", params);

        return 0;
    }

    if (!change_skill(pl, skillno))
    {
        return COMMANDS_RTN_VAL_ERROR;
    }
    else
    {
        return COMMANDS_RTN_VAL_OK;
    }
}

#if 0
/* Gecko: added a recursive part to search so that we also search in containers */
static object_t * find_marked_object_rec(object_t *op, object_t **marked, uint32 *marked_count)
{
    object_t *tmp,
           *next,
           *tmp2;

    /* TODO: wouldn't it be more efficient to search the other way? That is:
     * start with the marked item, and search outwards through its env
     * until we find the player? Isn't env always cleared when an object
     * is removed from its container? */

    /* This may seem like overkill, but we need to make sure that they
     * player hasn't dropped the item.  We use count on the off chance that
     * an item got reincarnated at some point.
     */
    FOREACH_OBJECT_IN_OBJECT(tmp, op, next)
    {
        if (QUERY_FLAG(tmp, FLAG_SYS_OBJECT))
        {
            continue;
        }

        if (tmp == *marked)
        {
            if (tmp->count == *marked_count)
                return tmp;
            else
            {
                *marked = NULL;
                *marked_count = 0;
                return NULL;
            }
        }
        else if (tmp->inv)
        {
            tmp2 = find_marked_object_rec(tmp, marked, marked_count);
            if (tmp2)
                return tmp2;
            if (*marked == NULL)
                return NULL;
        }
    }
    return NULL;
}
#endif

// I changed function to not browse anymore player inventory
// with env pointer we can easy check where this item is.
// name of this function would be better validate_marked_object
// op must be a player
// return NULL or marked object
object_t * find_marked_object(object_t *op)
{
    if (!op || op->type != PLAYER)
        return NULL;

    player_t *pl = CONTR(op);

    if (!pl || !pl->mark)
        return NULL;

    if (pl->mark->env != op) // this marked item is on ground, in a container or in another player
        return NULL;

    // this would be a back search (untested), but can only work if mark logic allows to mark an item in a container
    /* object_t *tmp = pl->mark->env;
    while (tmp)
    {
        if (tmp == op)
           return pl->mark; // this marked item is in player or in one of his containers
        tmp = tmp->env;
    }
    return NULL; */

    return pl->mark;
    // return find_marked_object_rec(op, &pl->mark, &pl->mark_count);
}

// examine_monster can be used with intern/extern buffer
// intern buffer functions check for overflow at end and return pointer to intern buffer (start of string)
// extern buffer functions return pos pointer (end of string)

// op is player, only used to output builded string with ndi
// tmp is monster
// flag is same way used, than in examine(examine/probe use flag 1/bestiary flag 0)
#define EXAMINE_MONSTER_BUFFER 1024 // LARGE_BUF
char *examine_monster(object_t *op, object_t *tmp, int flag, char *extern_buffer)
{
    static char buffer[EXAMINE_MONSTER_BUFFER];
    char *pos;
    if (extern_buffer)
    {
        pos = extern_buffer;
    }
    else
    {
        *buffer = '\0';
        pos = buffer;
    }

    int val = 0;

    object_t *mon = (tmp->head) ? tmp->head : tmp,
             *walk,
             *next;
    float     dps;
    char     *gender, *att;
    int       i;

    if (QUERY_FLAG(mon, FLAG_IS_MALE))
    {
        if (QUERY_FLAG(mon, FLAG_IS_FEMALE))
        {
            gender = "hermaphrodite";
            att = "It";
        }
        else
        {
            gender = "male";
            att = "He";
        }
    }
    else if (QUERY_FLAG(mon, FLAG_IS_FEMALE))
    {
        gender = "female";
        att = "She";
    }
    else
    {
        gender = "neuter";
        att = "It";
    }

    if (QUERY_FLAG(mon, FLAG_IS_GOOD))
    {
        val = sprintf(pos, "%s is a good aligned %s %s%s.\n", att, gender, QUERY_FLAG(mon,FLAG_UNDEAD)?"undead ":"", mon->race);
    }
    else if (QUERY_FLAG(mon, FLAG_IS_EVIL))
    {
        val = sprintf(pos, "%s is a evil aligned %s %s%s.\n", att, gender, QUERY_FLAG(mon,FLAG_UNDEAD)?"undead ":"", mon->race);
    }
    else if (QUERY_FLAG(mon, FLAG_IS_NEUTRAL))
    {
        val = sprintf(pos, "%s is a neutral aligned %s %s%s.\n", att, gender, QUERY_FLAG(mon,FLAG_UNDEAD)?"undead ":"", mon->race);
    }
    else
    {
        val = sprintf(pos ,"%s is a %s %s%s.\n", att, gender, QUERY_FLAG(mon,FLAG_UNDEAD)?"undead ":"", mon->race);
    }
    if (val > 0) pos += val;

    if (flag)
    {
        if (mon->type == PLAYER)
        {
            val = sprintf(pos, "%s is level %d and %d years old%s.\n", att, mon->level, CONTR(mon)->age,
                QUERY_FLAG(mon, FLAG_IS_AGED) ? " (magically aged)" : "");
        }
        else
        {
            val = sprintf(pos, "%s is level %d%s.\n", att, mon->level,
                QUERY_FLAG(mon, FLAG_IS_AGED) ? " and unnaturally aged" : "");
        }
        if (val > 0) pos += val;
    }

    if (mon->type == PLAYER)
        dps = ((float)CONTR(mon)->dps) / 10.0f;
    else /* calc it for a monster */
    {
        int tmp_dam = 0;

        dps = (float)mon->stats.dam;
        if (mon->weapon_speed)
            dps /= mon->weapon_speed;
        for (i = 0; i <= LAST_ATNR_ATTACK; i++)
            tmp_dam += mon->attack[i];
        tmp_dam += mon->attack[ATNR_INTERNAL];

        if (tmp_dam)
            dps *= ((float)tmp_dam) / 100.0f;
    }

    val = sprintf(pos, "%s attacks with %.1f dps and has %d hp", att, dps, mon->stats.maxhp);
    if (val > 0) pos += val;
    if (QUERY_FLAG(mon, FLAG_READY_SPELL) || mon->type == PLAYER)
    {
        val = sprintf(pos, ",\nsp of %d and a sp recovery of %d", mon->stats.maxsp, mon->stats.Pow);
        if (val > 0) pos += val;
    }
    val = sprintf(pos, ".\n%s has a wc of %d and an ac of %d.\n", att, mon->stats.wc, mon->stats.ac);
    if (val > 0) pos += val;

    for (i = 0; i < NROFATTACKS; i++)
    {
        if (mon->resist[i] > 0)
        {
            val = sprintf(pos, "%s can naturally resist some attacks.\n", att);
            if (val > 0) pos += val;
            break;
        }
    }

    for (i = 0; i < NROFATTACKS; i++)
    {
        if (mon->resist[i] < 0)
        {
            val = sprintf(pos, "%s is naturally vulnerable to some attacks.\n", att);
            if (val > 0) pos += val;
            break;
        }
    }

    if (mon->deflect_castable)
    {
        val = sprintf(pos, "%s deflects some castable damage.\n", att);
        if (val > 0) pos += val;
    }

    if (mon->deflect_missile)
    {
        val = sprintf(pos, "%s deflects some missile damage.\n", att);
        if (val > 0) pos += val;
    }

    if (flag && (mon->stats.hp + 1)) /* we use this also for general arch description */
    {
        switch ((mon->stats.hp + 1) * 4 / (mon->stats.maxhp + 1))
        {
            /* From 1-4 */
            case 1:
              val = sprintf(pos, "%s is in a bad shape.\n", att);
              break;
            case 2:
              val = sprintf(pos, "%s is hurt.\n", att);
              break;
            case 3:
              val = sprintf(pos, "%s is somewhat hurt.\n", att);
              break;
            default:
              val = sprintf(pos, "%s is in excellent shape.\n", att);
              break;
        }
        if (val > 0) pos += val;
    }

    FOREACH_OBJECT_IN_OBJECT(walk, mon, next)
    {
        if (walk->type == FORCE &&
            walk->subtype == SUBTYPE_FORCE_POISON)
        {
            val = sprintf(pos, "%s looks very ill.\n", att);
            if (val > 0) pos += val;
            break;
        }
    }

    if (op)
        ndi(NDI_UNIQUE, 0, op, "%s", extern_buffer?extern_buffer:buffer);

    if (extern_buffer) return pos;

    if (pos >= buffer + EXAMINE_MONSTER_BUFFER)
        LOG(llevError, "ERROR: examine_monster(): buffer overflow %s\n", STRING_OBJ_NAME(mon));

    return buffer;
}

// op is examining/probing player, tmp the object we examine/probe
// op can be NULL, when we build bestiary books
// flag is 1 for examining/probe calls and 0 for bestiary calls
char *examine(object_t *op, object_t *tmp, int flag)
{
    char     *buf_out = global_string_buf4096;
    char     *pos; // position to write next text in buffer
    int       val; // how many chars sprintf has written (-1 error, we ignore here)

    msp_t    *msp;
    object_t *shop;
    int      i;

    if (tmp == NULL)
        return NULL;

    if (op)
    {
        if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_EXAMINE, tmp, op, NULL, NULL, 0, 0, 0))
        {
            return NULL;
        }
    }

    if (tmp->map)
    {
        msp = MSP_KNOWN(tmp);
        MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

        // If the shop floor is identified, identify any items atop it.
        if (shop && QUERY_FLAG(shop, FLAG_IDENTIFIED) && QUERY_FLAG(tmp, FLAG_UNPAID))
        {
            THING_IDENTIFY(tmp);
        }
    }

    *buf_out = '\0';
    pos = buf_out;
    val = 0;
    if (flag)
    {
        val = sprintf(pos, "%s %s",
                  (tmp->nrof > 1) ? "Those are" : "That is",
                  query_name(tmp, op, tmp->nrof, 0));
        if (val > 0) pos += val;
    }

    /* only add this for usable items, not for objects like walls or floors for example */
    if (!QUERY_FLAG(tmp, FLAG_UNIDENTIFIABLE) &&
        !QUERY_FLAG(tmp, FLAG_IDENTIFIED))
    {
        val = sprintf(pos, " (unidentified)");
        if (val > 0) pos += val;
    }

    if (tmp->type == TYPE_LIGHT_APPLY)
    {
        val = sprintf(pos, " (%s)",
                  (tmp->glow_radius) ? "lit" : "extinguished");
        if (val > 0) pos += val;
    }

    val = sprintf(pos, "\n");
    if (val > 0) pos += val;

    if (tmp->type == MONSTER || tmp->type == PLAYER)
    {
        val = sprintf(pos, "%s\n", describe_object(tmp->head ? tmp->head : tmp));
        if (val > 0) pos += val;

        pos = examine_monster(NULL, tmp, flag, pos);
    }
    else if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
    {
        val = sprintf(pos, "%s", describe_object(tmp));
        if (val > 0) pos += val;

        if (QUERY_FLAG(tmp, FLAG_IS_GOOD))
        {
            val = sprintf(pos, "It is good aligned\n.");
            if (val > 0) pos += val;
        }
        else if (QUERY_FLAG(tmp, FLAG_IS_EVIL))
        {
            val = sprintf(pos, "It is evil aligned\n.");
            if (val > 0) pos += val;
        }
        else if (QUERY_FLAG(tmp, FLAG_IS_NEUTRAL))
        {
            val = sprintf(pos, "It is neutral aligned\n.");
            if (val > 0) pos += val;
        }

        // redundant, we have this at start of description
        /*if (tmp->item_level)
        {
            if (tmp->item_skill)
            {
                val = sprintf(pos, "It needs a level of %d in %s to use.\n", tmp->item_level,
                    STRING_SAFE(CONTR(op)->skillgroup_ptr[tmp->item_skill-1]->name));
            }
            else
            {
                val = sprintf(pos, "It needs a level of %d to use.\n", tmp->item_level);
            }
            if (val > 0) pos += val;
        }*/

        if (tmp->item_quality)
        {
            int tmp_flag = 0;

            if (QUERY_FLAG(tmp, FLAG_PROOF_PHYSICAL))
                tmp_flag += 1;
            if (QUERY_FLAG(tmp, FLAG_PROOF_ELEMENTAL))
                tmp_flag += 2;
            if (QUERY_FLAG(tmp, FLAG_PROOF_MAGICAL))
                tmp_flag += 4;
            if (QUERY_FLAG(tmp, FLAG_PROOF_SPHERICAL))
                tmp_flag += 8;

            if (tmp_flag)
            {
                val = sprintf(pos, "It is ");
                if (val > 0) pos += val;

                if (tmp_flag == 15)
                {
                    val = sprintf(pos, "indestructible");
                    if (val > 0) pos += val;
                }
                else
                {
                    int ft = 0;

                    if (tmp_flag & 1)
                    {
                        val = sprintf(pos, "physical");
                        if (val > 0) pos += val;
                        ft = 1;
                    }
                    if (tmp_flag & 2)
                    {
                        val = sprintf(pos, "%selemental", ft?", ":"");
                        if (val > 0) pos += val;
                        ft = 1;
                    }
                    if (tmp_flag & 4)
                    {
                        val = sprintf(pos, "%smagical", ft?", ":"");
                        if (val > 0) pos += val;
                        ft = 1;
                    }
                    if (tmp_flag & 8)
                    {
                        val = sprintf(pos, "%sspherical", ft?", ":"");
                        if (val > 0) pos += val;
                        ft = 1;
                    }
                    val = sprintf(pos, " proof");
                    if (val > 0) pos += val;
                }
                val = sprintf(pos, ".\n");
                if (val > 0) pos += val;
            }
        }
    }

    if (tmp->item_quality && !tmp->item_condition)
    {
        val = sprintf(pos, "Item is broken!\n");
        if (val > 0) pos += val;
    }

    switch (tmp->type)
    {
        case ANVIL:
            if (tmp->stats.food == -1)
            {
                val = sprintf(pos, "It is a very sturdy anvil.\n");
            }
            else
            {
                val = sprintf(pos, "It looks like it can handle about %d more uses.\n", tmp->stats.food);
            }
            if (val > 0) pos += val;
            break;

        case SPELLBOOK:
            if (QUERY_FLAG(tmp, FLAG_IDENTIFIED) && tmp->stats.sp >= 0 && tmp->stats.sp <= NROFREALSPELLS)
            {
                if (tmp->subtype == SUBTYPE_SPELLBOOK_CLERIC)
                {
                    val = sprintf(pos, "%s is a %d level prayer.", spells[tmp->stats.sp].name, spells[tmp->stats.sp].level);
                }
                else
                {
                    val = sprintf(pos, "%s is a %d level spell.", spells[tmp->stats.sp].name, spells[tmp->stats.sp].level);
                }
                if (val > 0) pos += val;
            }
            break;

        case BOOK:
            if (tmp->msg != NULL)
            {
                val = sprintf(pos, "It is written in %s.\n", get_language(tmp->weight_limit));
                if (val > 0) pos += val;
            }
            break;

        case CONTAINER:
            if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
            {
                if (tmp->race != NULL)
                {
                    if (tmp->weight_limit > 0)
                    {
                        val = sprintf(pos, "It can hold only %s and its weight limit is %.1f kg.\n", tmp->race,
                            (float) tmp->weight_limit / 1000.0f);
                    }
                    else
                    {
                        val = sprintf(pos, "It can hold only %s.\n", tmp->race);
                    }
                    if (val > 0) pos += val;
                }
                else
                {
                    if (tmp->weight_limit > 0)
                    {
                        val = sprintf(pos, "Its weight limit is %.1f kg.\n", (float) tmp->weight_limit / 1000.0f);
                        if (val > 0) pos += val;
                    }
                }

                if (tmp->weapon_speed != 1.0f) // magic modifier
                {
                    if (tmp->weapon_speed > 1.0f)
                    {
                        val = sprintf(pos, "It increases the weight of items inside by %.1f%%.\n", tmp->weapon_speed * 100.0f);
                    }
                    else
                    {
                        val = sprintf(pos, "It decreases the weight of items inside by %.1f%%.\n",
                            100.0f - (tmp->weapon_speed * 100.0f));
                    }
                    if (val > 0) pos += val;
                }
            }
            // this should trigger also for unidentified containers?
            if (tmp->weapon_speed != 1.0f)
            {
                val = sprintf(pos, "It contains %.1f kg reduced to %.1f kg.\n",
                    (float) tmp->carrying / 1000.0f, (float) tmp->damage_round_tag / 1000.0f);
            }
            else
            {
                val = sprintf(pos, "It contains %.1f kg.\n", (float) tmp->carrying / 1000.0f);
            }
            if (val > 0) pos += val;
            break;

        case WAND:
            if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
            {
                val = sprintf(pos, "It has %d charges left.\n", tmp->stats.food);
                if (val > 0) pos += val;
            }
            break;

        case TYPE_LIGHT_APPLY:
            if (!tmp->last_sp || (tmp->last_eat && !tmp->stats.food))
            {
                val = sprintf(pos, "%s no fuel remaining!\n", (tmp->nrof > 1) ? "They each have" : "It has");
            }
            else if (!tmp->last_eat)
            {
                val = sprintf(pos, "%s limitless fuel!\n", (tmp->nrof > 1) ? "They each have" : "It has");
            }
            else
            {
                int minutes = tmp->stats.food / 36 + 1;
                val = sprintf(pos, "%s less than %d minute%s of fuel remaining!\n",
                    (tmp->nrof > 1) ? "They each have" : "It has", minutes, (minutes > 1) ? "s" : "");
            }
            if (val > 0) pos += val;
            break;
    }

    if (tmp->material && QUERY_FLAG(tmp, FLAG_IDENTIFIED))
    {
        val = sprintf(pos, "It's made of: ");
        if (val > 0) pos += val;
        for (i = 0; i < NROFMATERIALS; i++)
        {
            if (tmp->material & (1 << i))
            {
                val = sprintf(pos, "%s ", material[i].name);
                if (val > 0) pos += val;
            }
        }
        val = sprintf(pos, "\n");
        if (val > 0) pos += val;
    }

    if (tmp->weight)
    {
        val = sprintf(pos, tmp->nrof > 1 ? "They weigh %3.3f kg.\n" : "It weighs %3.3f kg.\n",
            (float) (tmp->nrof ? tmp->weight * (sint32)tmp->nrof : tmp->weight) / 1000.0f);
        if (val > 0) pos += val;
    }

    if (QUERY_FLAG(tmp, FLAG_NO_DROP))
    {
        val = sprintf(pos, "** ~NO-DROP item%s~ **\n", tmp->nrof > 1 ? "s" : "");
        if (val > 0) pos += val;
    }

    if (tmp->type != PLAYER && tmp->type != MONSTER)
    {
        if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
        {
            val = sprintf(pos, "You value %s at ~%s~.\n",
                (tmp->nrof > 1) ? "them" : "it",
                (tmp->value) ? query_cost_string(tmp, op, F_TRUE, COSTSTRING_SHORT) : "nothing");
            if (val > 0) pos += val;
        }

        if (tmp->type != MONEY)
        {
            msp = MSP_KNOWN(op);
            MSP_GET_SYS_OBJ(msp, SHOP_FLOOR, shop);

            if (shop)
            {
                if (QUERY_FLAG(tmp, FLAG_UNPAID))
                {
                    val = sprintf(pos, "You can buy %s for ~%s~ from %s.\n",
                        (tmp->nrof > 1) ? "them" : "it",
                        query_cost_string(tmp, op, F_BUY, COSTSTRING_SHORT),
                        query_name(shop, NULL, ARTICLE_NONE, 0));
                }
                else
                {
                    val = sprintf(pos, "You can sell %s for ~%s~ to %s.\n",
                        (tmp->nrof > 1) ? "them" : "it",
                        query_cost_string(tmp, op, F_SELL, COSTSTRING_SHORT),
                        query_name(shop, NULL, ARTICLE_NONE, 0));
                }
                if (val > 0) pos += val;
            }
        }
    }

    if (tmp->msg)
    {
        // exclude some types
        if (!(tmp->type == EXIT ||
              tmp->type == BOOK ||
              tmp->type == CORPSE) ||
             (tmp->type == SIGN && !QUERY_FLAG(tmp, FLAG_WALK_ON)))
        {
            // print only when identified
            if (QUERY_FLAG(tmp, FLAG_IDENTIFIED))
            {
                // for TYPE_LIGHT_APPLY we don't want this initial line
                if (tmp->type != TYPE_LIGHT_APPLY ||
                    !QUERY_FLAG(tmp, FLAG_NO_FIX_PLAYER))
                {
                    val = sprintf(pos, "The object has a story:\n");
                    if (val > 0) pos += val;
                }

                val = sprintf(pos, "%s", tmp->msg);
                if (val > 0) pos += val;
            }
        }
    }
    // default instructions for TYPE_LIGHT_APPLY with no msg
    else if (tmp->type == TYPE_LIGHT_APPLY &&
             !QUERY_FLAG(tmp, FLAG_NO_FIX_PLAYER))
    {
        if (!tmp->glow_radius)
        {
            val = sprintf(pos, "Apply to attempt to light.");
        }
        else if (tmp->env &&
                 tmp->env->type == PLAYER &&
                 !QUERY_FLAG(tmp, FLAG_APPLIED))
        {
            val = sprintf(pos, "Apply to attempt to use as your light source");
        }
        else
        {
            val = sprintf(pos, "Apply to attempt to extinguish.");
        }
        if (val > 0) pos += val;
    }

    if (op)
    {
        ndi(NDI_UNIQUE, 0, op, "%s", buf_out);

        /* Examining signs also applies them (so the player can see what is on
         * them). This is because for signs their whole raison d'etre is to be
         * read and it is logical to equate players examining a sign with them
         * actually reading it. So it is not a useful UI feature to expect
         * players to differentiate between apply and examine in this case.
         * However, internally they are still separate actions. A player
         * examining a sign will generate an EXAMINE event followed by an APPLY
         * event, but a player applying a sign will only generate an APPLY
         * event. -- Smacky 20080426 */
        if (tmp->type == SIGN)
            apply_object(op, tmp, 0);

#ifdef DAI_DEVELOPMENT_CONTENT
        if ((GET_GMASTER_MODE(op) & (GMASTER_MODE_MW | GMASTER_MODE_MM | GMASTER_MODE_SA)))
#else
        if ((GET_GMASTER_MODE(op) & (GMASTER_MODE_MM | GMASTER_MODE_SA)))
#endif
        {
            dump_object(tmp);
            ndi(NDI_UNIQUE, 0, op, "%s", errmsg);
        }
    }
    return buf_out;
}
