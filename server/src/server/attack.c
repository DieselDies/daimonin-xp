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

/* flags for HitPlayerAttacktype() */
/* important: the first 5 bits are the same is in material_base_xx in material.h */
#define HIT_FLAG_PARALYZED_ADD 32
#define HIT_FLAG_NEEDS_FIX     64
#define HIT_FLAG_DMG           128
#define HIT_FLAG_DMG_ACID      256
#define HIT_FLAG_DMG_WMAGIC    512
#define HIT_FLAG_NO_DISPLAY    1024
/* HIT_FLAG_WEAPON      ==    2048 is defined in global.h */

#define ATTACK_HIT_DAMAGE(_op, _anum)       dam=dam*((double)_op->attack[_anum]*(double)0.01);dam>=1.0f?(damage=(int)dam):(damage=1)
#define ATTACK_RESIST_DAMAGE(_op, _anum)    dam=dam*((double)(100-_op->resist[_anum])*(double)0.01)

/* resist use the same names as attacks - they map 1:1 to it */
attack_name_t attack_name[NROFATTACKS] =
{
    { "IM", "impact" },
    { "SL", "slash" },
    { "CL", "cleave" },
    { "PI", "pierce" },
    { "FI", "fire" },
    { "CO", "cold" },
    { "EL", "electricity" },
    { "PO", "poison" },
    { "AC", "acid" },
    { "SO", "sonic" },
    { "CH", "channelling" },
    { "CR", "corruption" },
    { "PS", "psionic" },
    { "LI", "light" },
    { "SH", "shadow" },
    { "LS", "lifesteal" },
    { "AE", "aether" },
    { "NE", "nether" },
    { "CH", "chaos" },
    { "DE", "death" },
    { "WM", "weaponmagic" },
    { "GO", "godpower" },
    { "DR", "drain" },
    { "DP", "depletion" },
    { "CM", "countermagic" },
    { "CA", "cancellation" },
    { "CF", "confusion" },
    { "FE", "fear" },
    { "SW", "slow" },
    { "PA", "paralyze" },
    { "SN", "snare" },
    { "??", "internal" },
};

/* If you want to weight things so certain resistances show up more often than
 * others, just add more entries in the table for the protections you want to
 * show up. */
attack_nr_t resist_table[] =
{
    ATNR_SLASH, ATNR_CLEAVE, ATNR_PIERCE, ATNR_IMPACT, ATNR_CHANNELLING, ATNR_FIRE, ATNR_ELECTRICITY, ATNR_COLD,
    ATNR_CONFUSION, ATNR_ACID, ATNR_DRAIN, ATNR_SHADOW, ATNR_POISON, ATNR_SLOW, ATNR_PARALYZE, ATNR_LIGHT, ATNR_FEAR,
    ATNR_SLASH, ATNR_DEPLETION, ATNR_CLEAVE, ATNR_SONIC, ATNR_IMPACT, ATNR_SNARE, ATNR_LIFESTEAL, ATNR_PSIONIC,
    ATNR_NETHER, ATNR_PIERCE, ATNR_SLASH, ATNR_CLEAVE, ATNR_PIERCE, ATNR_IMPACT, ATNR_CHANNELLING, ATNR_FIRE,
    ATNR_ELECTRICITY, ATNR_COLD, ATNR_CONFUSION, ATNR_ACID, ATNR_DRAIN, ATNR_LIGHT, ATNR_POISON, ATNR_SLOW,
    ATNR_PARALYZE, ATNR_SNARE, ATNR_FEAR, ATNR_CANCELLATION, ATNR_DEPLETION, ATNR_COUNTERMAGIC, ATNR_SONIC, ATNR_CORRUPTION,
    ATNR_SNARE, ATNR_LIFESTEAL, ATNR_PSIONIC, ATNR_NETHER, ATNR_AETHER, ATNR_DEATH, ATNR_CHAOS, ATNR_GODPOWER,
    ATNR_WEAPONMAGIC
};

// Sends combat chat messages to the target and the origin hitter
static inline void SendAttackMsg(object_t *target, object_t *hitter_origin, int attacknum, float raw_damage, float damage)
{
    /* TODO: This is a bit hacky because we need to maintain compatibility with
     * the entire 0.10 series. In 0.11.0 we will just send a small sockbuf of
     * critical numbers and name strings; the client can then produce a full
     * message from that. */
    /* The basic of this is to communicate the attack to 0.10.6 clients. */
    // Note: We are 0.11.1 now and still use this system to inform players.

    float absorbed = raw_damage - damage;

    if (target->type == PLAYER)
    {
        ndi(NDI_PURPLE, 0, target, "%s hits you for %.1f (%+.1f) damage with %s.",
                              hitter_origin->name, damage, absorbed, attack_name[attacknum].name);
    }

    if (hitter_origin->type == PLAYER)
    {
        ndi(NDI_ORANGE, 0, hitter_origin, "You hit %s for %.1f (%+.1f) damage with %s.",
                              target->name, damage, absorbed, attack_name[attacknum].name);
    }
}

static inline void send_resist_msg(object_t *target, object_t *hitter_origin, int attacknum)
{
    if (target->type == PLAYER)
    {
        ndi(NDI_GREY, 0, target, "You resist the %s attack!", attack_name[attacknum].name);
    }
    if (hitter_origin->type == PLAYER)
    {
        ndi(NDI_GREY, 0, hitter_origin, "%s resists the %s attack!", target->name, attack_name[attacknum].name);
    }
}

// helper for damage_ob() to insert/update dmg_obj
// dmg_obj need to be searched before (null we insert a new, not null we update object)
static inline void aggro_set_damage(object_t *target, object_t *hitter, object_t *dmg_obj)
{
    if (dmg_obj)
    {
        dmg_obj->damage_round_tag = pticks;
    }
    else
    {
        aggro_insert_damage(target, hitter);
    }
}

/**
 * damage_ob() is called to generate damage when a monster, player or
 * other attackable object is damaged in terms of hp.
 *
 * @param target   The object receiving damage.
 * @param damage   Raw incoming damage.
 * @param hitter   The object dealing the damage (optional).
 * return 0 or the damage inflicted.
 */
int damage_ob(object_t *target, int damage, object_t *hitter)
{
    /* ========================================================================= */
    /* [STEP 1: SANITY] Initial Checks, Head-Resolving                           */
    /* ========================================================================= */
    if (!hitter || !target)
        return 0;

    if (hitter->head) hitter = hitter->head;
    if (target->head) target = target->head;

    if (target->stats.hp <= 0)
    {
        LOG(llevDebug, "DEBUG:: %s/damage_ob(): victim (%s[%d]) already dead!\n",
            __FILE__, STRING_OBJ_NAME(target), TAG(target));
        return 0;
    }

    /* ========================================================================= */
    /* [STEP 2: AOE FILTER] Multi-Hit / Spell Spam Limiter  & Global Immunities  */
    /* ========================================================================= */
    object_t *dmg_obj = NULL;
    if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
    {
        object_t *dmg_obj = aggro_get_damage(target, hitter);
        if (dmg_obj)
        {
            if (dmg_obj->damage_round_tag + hitter->last_heal >= pticks)
                return 0;
        }
        // We only insert this filter, if needed on early returns or when victim is not a one hit.
        // Prevents "is immune" ndi spam and unnecessary owner and friend checks.
        // Object's hit once when immune, don't get hit later when immunity ends.
    }

    object_t *hitter_origin = get_owner(hitter);
    if (!hitter_origin) hitter_origin = hitter;

    if (QUERY_FLAG(target, FLAG_SPAWN_IMMUNE))
    {
        if (hitter_origin->type == PLAYER)
            ndi(NDI_RED, 0, hitter_origin, "%s is spawn immune.", target->name);

        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
            aggro_set_damage(target, hitter, dmg_obj);

        return 0;
    }

    /* Invulnerable or Grand Master Safe-Mode */
    if (QUERY_FLAG(target, FLAG_INVULNERABLE) || (GET_GMASTER_MODE(target) & GMASTER_MODE_SA))
    {
        if (hitter_origin->type == PLAYER)
            ndi(NDI_RED, 0, hitter_origin, "Whatever you try, you can't hurt %s", target->name);

        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
            aggro_set_damage(target, hitter, dmg_obj);
        return 0;
    }

    object_t *target_origin = get_owner(target);
    if (!target_origin) target_origin = target;

    /* ========================================================================= */
    /* [STEP 3: FRIENDLY] Alliances, Group Protection & PvP Check                */
    /* ========================================================================= */
    // skip the friendcheck when hitter is in target(poison force)
    if (hitter_origin->env != target_origin && get_friendship(hitter_origin, target_origin) >= FRIENDSHIP_HELP)
    {
        LOG(llevDebug, "DEBUG:: %s/damage_ob(): friendly hit (%s[%d] => %s[%d] / %s[%d] => %s[%d]) ignored\n",
            __FILE__, STRING_OBJ_NAME(hitter), TAG(hitter),
            STRING_OBJ_NAME(target), TAG(target), STRING_OBJ_NAME(hitter_origin),
            TAG(hitter_origin), STRING_OBJ_NAME(target_origin), TAG(target_origin));

        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
            aggro_set_damage(target, hitter, dmg_obj);

        return 0;
    }

    /* ========================================================================= */
    /* [STEP 4: MATH] Damage Modifiers (Slaying, Level-Diff, Cap)                */
    /* ========================================================================= */
    float dam = (float)damage;

    // A. Slaying Logic
    // TODO: If we want support this feature more we should add a second flag like FLAG_IS_SLAYING
    // instead of checking names on each ranger shot
    if (hitter->slaying)
    {
        if (((target->race != NULL) && strstr(hitter->slaying, target->race))
         || (target->arch && (target->arch->name != NULL) && strstr(target->arch->name, hitter->slaying)))
        {
            if (QUERY_FLAG(hitter, FLAG_IS_ASSASSINATION))
                dam *= 2.25f;
            else
                dam *= 1.75f;
        }
    }

    // B. Monster Level-Differenz-Bonus
    // Higher level mobs get bonus on lower level targets.
    if (hitter_origin->type == MONSTER && hitter_origin->level > target_origin->level)
    {
        float level_diff_factor = LEVEL_DIFFERENCE_FACTOR * (hitter_origin->level - target_origin->level); // we can't reach <= 0, because of previous if check

        if (level_diff_factor > MAX_LEVEL_DIFFERENCE_FACTOR)
            level_diff_factor = MAX_LEVEL_DIFFERENCE_FACTOR;

        dam += (level_diff_factor * dam);
    }

    /* C. Global Damage Spike Protection */
    if (dam > (float)MAX_FINAL_DAMAGE)
    {
        LOG(llevInfo, "DAMAGE SPIKE: Damage %f exceeds MAX_FINAL_DAMAGE(%d) for hitter %s!",
            dam, MAX_FINAL_DAMAGE, STRING_OBJ_NAME(hitter));
        dam = (float)MAX_FINAL_DAMAGE;
    }

    /* ========================================================================= */
    /* [STEP 5: DEFLECT] Deflect Castables & Projectiles                         */
    /* ========================================================================= */
    if (dam > 0.0f && (target->type == PLAYER || target->type == MONSTER))
    {
        float dam_before = dam;
        int deflect_value = 0;

        /* Magic Effects (Storms, Bolts/Lightnings, Bullets) */
        if (hitter->type == CONE || hitter->type == LIGHTNING || hitter->type == BULLET)
        {
            deflect_value = target->deflect_castable;
        }
        /* Physical Missiles */
        else if (hitter->type == ARROW) // TODO: clean THROWN_OBJ logic
        {
            deflect_value = target->deflect_missile;
        }

        if (deflect_value > 0)
        {
            dam = (1.0f - (0.01f * (float)deflect_value)) * dam;
            float deflected_amount = dam_before - dam;

            if (deflected_amount >= 0.05f)
            {
                if (target->type == PLAYER)
                {
                    ndi(NDI_GREEN, 0, target, "You deflected %.1f damage (%d%%)!",
                        deflected_amount, deflect_value);
                }

                if (hitter_origin->type == PLAYER)
                {
                    ndi(NDI_RED, 0, hitter_origin, "%s deflected %.1f (%d%%) of your damage!",
                        target->name, deflected_amount, deflect_value);
                }
            }
        }
    }

    /* Early Exit if Deflect completely absorbed the attack */
    if (dam <= 0.0f)
    {
        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
            aggro_set_damage(target, hitter, dmg_obj);
        return 0;
    }

    int flags = 0; /* track actions */
    float fmaxdam = 0.0f;

    float slot_raw_damage;
    float slot_damage;
    int resist;

    // I did not build this long "if logic" without comparing it to loops and macros.
    // this is FASTEST solution and if we want add special effects later, we are not chained by macro/loop code

    /* IMPACT */
    if (hitter->attack[ATNR_IMPACT])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_IMPACT]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_PHYSICAL;
            resist = target->resist[ATNR_IMPACT];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    // Todo: rethink this "quick check"
                    // we need a flag on monsters if they are infected or not
                    // and players should only trigger, if they hit bare handed (punch)
                    // check_physically_infect(target, hitter); /* quick check for disease! */

                    SendAttackMsg(target, hitter_origin, ATNR_IMPACT, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_IMPACT);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_IMPACT);
            }
        }
    }

    /* SLASH */
    if (hitter->attack[ATNR_SLASH])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_SLASH]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_PHYSICAL;

            resist = target->resist[ATNR_SLASH];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_SLASH, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_SLASH);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_SLASH);
            }
        }
    }

    /* CLEAVE */
    if (hitter->attack[ATNR_CLEAVE])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_CLEAVE]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_PHYSICAL;

            resist = target->resist[ATNR_CLEAVE];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_CLEAVE, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_CLEAVE);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_CLEAVE);
            }
        }
    }

    /* PIERCE */
    if (hitter->attack[ATNR_PIERCE])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_PIERCE]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_PHYSICAL;

            resist = target->resist[ATNR_PIERCE];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_PIERCE, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_PIERCE);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_PIERCE);
            }
        }
    }

    /* FIRE */
    if (hitter->attack[ATNR_FIRE])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_FIRE]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_ELEMENTAL;

            resist = target->resist[ATNR_FIRE];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_FIRE, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_FIRE);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_FIRE);
            }
        }
    }

    /* COLD */
    if (hitter->attack[ATNR_COLD])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_COLD]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_ELEMENTAL;

            resist = target->resist[ATNR_COLD];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_COLD, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_COLD);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_COLD);
            }
        }
    }

    /* ELECTRICITY */
    if (hitter->attack[ATNR_ELECTRICITY])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_ELECTRICITY]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_ELEMENTAL;

            resist = target->resist[ATNR_ELECTRICITY];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_ELECTRICITY, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_ELECTRICITY);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_ELECTRICITY);
            }
        }
    }

    /* POISON - No more direct damage! Also no item damage! */
    // but we calc the dot damage for the agro_obj
    float poison_raw_damage = 0.0f; // we store raw damage here for later for initial non force poison hits
    float poison_damage = 0.0f;
    if (hitter->attack[ATNR_POISON])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_POISON]);
        if (slot_raw_damage >= 1.0f)
        {
            resist = target->resist[ATNR_POISON];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_POISON, slot_raw_damage, slot_damage);
                    if (hitter->type != FORCE || hitter->subtype != SUBTYPE_FORCE_POISON)
                    {
                        // INITIAL IMPACT
                        poison_raw_damage = slot_raw_damage;
                        poison_damage = slot_damage;
                    }
                    else
                    {
                        // Probably atm not triggering, because the poison redirection via internal attack type.
                        fmaxdam += slot_damage;
                    }
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_POISON);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_POISON);
            }
        }
    }

    /* ACID - Do greater equipment damage! */
    if (hitter->attack[ATNR_ACID])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_ACID]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= (HIT_FLAG_DMG | HIT_FLAG_DMG_ACID | MATERIAL_BASE_ELEMENTAL);

            resist = target->resist[ATNR_ACID];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_ACID, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_ACID);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_ACID);
            }
        }
    }

    /* SONIC */
    if (hitter->attack[ATNR_SONIC])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_SONIC]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_ELEMENTAL;

            resist = target->resist[ATNR_SONIC];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_SONIC, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_SONIC);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_SONIC);
            }
        }
    }

    /* CHANNELLING - Use hitter current mana as raw damage! */
    if (hitter->attack[ATNR_CHANNELLING])
    {
        slot_raw_damage = (float)hitter->stats.sp * (0.01f * (float)hitter->attack[ATNR_CHANNELLING]);
        if (slot_raw_damage >= 1.0f)
        {
            // Independent of enemy resists, this is atm the mana costs.
            hitter->stats.sp -= (int)slot_raw_damage;
            if (hitter->stats.sp < 0) hitter->stats.sp = 0; // can happen on channel attack > 100%

            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_CHANNELLING];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_CHANNELLING, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_CHANNELLING);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_CHANNELLING);
            }
        }
    }

    /* CORRUPTION - Grace leech (Mana leach if monsters are involved)! */
    if (hitter->attack[ATNR_CORRUPTION])
    {
        // Monsters have no clean grace values (wisdom stat is used for hear/aggro range).
        // We redirect grace leech to/from mana (sp) if a monster is involved.
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_CORRUPTION]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_CORRUPTION];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));

                if (slot_damage >= 1.0f)
                {
                    int leech = (int)slot_damage;

                    // --- TARGET (VICTIM) CAP CHECK ---
                    if (target->type != PLAYER)
                    {
                        if (leech > target->stats.sp)
                            leech = target->stats.sp;
                    }
                    else
                    {
                        if (leech > target->stats.grace)
                            leech = target->stats.grace;
                    }

                    if (leech > 0)
                    {
                        // --- DEDUCT FROM VICTIM ---
                        if (target->type != PLAYER)
                        {
                            target->stats.sp -= leech;
                        }
                        else
                        {
                            target->stats.grace -= leech;
                        }

                        // --- IDENTIFY LEECH RECEIVER ---
                        object_t *leech_target = hitter;
                        if (hitter->type != PLAYER && hitter->type != MONSTER)
                        {
                            leech_target = hitter_origin;
                        }

                        // --- APPLY TO RECEIVER ---
                        if (leech_target->type == PLAYER)
                        {
                            leech_target->stats.grace += leech;
                            if (leech_target->stats.grace > leech_target->stats.maxgrace)
                                leech_target->stats.grace = leech_target->stats.maxgrace;
                        }
                        else if (leech_target->type == MONSTER) // Makes no sense that a rune of corruption gets the grace/sp.
                        {
                            leech_target->stats.sp += leech;
                            if (leech_target->stats.sp > leech_target->stats.maxsp)
                                leech_target->stats.sp = leech_target->stats.maxsp;
                        }

                        // --- SUCCESS MESSAGES (Differentiating Grace and Mana) ---
                        if (target->type == PLAYER)
                        {
                            ndi(NDI_PURPLE, 0, target, "%s drains %d of your grace!", hitter->name, leech);
                        }

                        if (leech_target->type == PLAYER)
                        {
                            // Did we steal from a monster (mana) or player (grace)?
                            if (target->type != PLAYER)
                                ndi(NDI_ORANGE, 0, leech_target, "You corrupted %d mana into grace from %s!", leech, target->name);
                            else
                                ndi(NDI_ORANGE, 0, leech_target, "You leeched %d grace from %s!", leech, target->name);
                        }
                        else if (hitter_origin->type == PLAYER && leech_target->type == MONSTER)
                        {
                            ndi(NDI_ORANGE, 0, hitter_origin, "Your %s leeched %d mana from %s!", leech_target->name, leech, target->name);
                        }
                    }
                    else
                    {
                        if (target->type == PLAYER)
                        {
                            ndi(NDI_PURPLE, 0, target, "%s tries to corrupt your grace, but you are empty!", hitter->name);
                        }

                        if (hitter_origin->type == PLAYER)
                        {
                            ndi(NDI_ORANGE, 0, hitter_origin, "%s has no %s left to corrupt!", target->name,
                            (target->type == MONSTER) ? "mana" : "grace");
                        }
                    }
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_CORRUPTION);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_CORRUPTION);
            }
        }
    }

    /* PSIONIC - Mana leech! */
    if (hitter->attack[ATNR_PSIONIC])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_PSIONIC]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_PSIONIC];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    int leech = (int)slot_damage;
                    if (leech > target->stats.sp)
                        leech = target->stats.sp;

                    object_t *leech_target = hitter;
                    if (hitter->type != PLAYER && hitter->type != MONSTER)
                    {
                        leech_target = hitter_origin;
                    }

                    if (leech > 0)
                    {
                        leech_target->stats.sp -= leech;
                        // I think mobs don't check for mana if they cast_spell?
                        // But could be a tool atm to lower enemy channel mage damage : we need to test this more.
                        // TODO: Add mechanics for mobs, so they can't cast if out of mana.

                        leech_target->stats.sp += leech;
                        if (leech_target->stats.sp > leech_target->stats.maxsp)
                            leech_target->stats.sp = leech_target->stats.maxsp;

                        if (target->type == PLAYER)
                        {
                            ndi(NDI_PURPLE, 0, target, "%s drains %d of your mana!", hitter->name, leech);
                        }

                        if (leech_target->type == PLAYER)
                        {
                            ndi(NDI_ORANGE, 0, hitter, "You leeched %d mana from %s!", leech, target->name);
                        }
                        else if (hitter_origin->type == PLAYER && leech_target->type == MONSTER)
                        {
                            ndi(NDI_ORANGE, 0, hitter_origin, "Your %s leeched %d mana from %s!", leech_target->name, leech, target->name);
                        }
                    }
                    else
                    {
                        if (target->type == PLAYER)
                        {
                            ndi(NDI_PURPLE, 0, target, "%s tries to drain your mana, but you are empty!", hitter->name);
                        }

                        if (hitter_origin->type == PLAYER)
                        {
                            ndi(NDI_ORANGE, 0, hitter_origin, "%s has no mana left to leech!", target->name);
                        }
                    }
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_PSIONIC);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_PSIONIC);
            }
        }
    }

    /* LIGHT */
    if (hitter->attack[ATNR_LIGHT])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_LIGHT]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_LIGHT];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_LIGHT, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                    // Todo: Add Blind effect?
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_LIGHT);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_LIGHT);
            }
        }
    }

    /* SHADOW */
    if (hitter->attack[ATNR_SHADOW])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_SHADOW]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_SHADOW];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_SHADOW, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_SHADOW);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_SHADOW);
            }
        }
    }

    /* LIFESTEAL */
    if (hitter->attack[ATNR_LIFESTEAL])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_LIFESTEAL]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_LIFESTEAL];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    int leech = (int)slot_damage;
                    if (leech > target->stats.hp)
                        leech = target->stats.hp;

                    object_t *leech_target = hitter;
                    if (hitter->type != PLAYER && hitter->type != MONSTER)
                        leech_target = hitter_origin;

                    // Monster 0 hp situation should not happen, damage_ob is initial checking for hp <= 0
                    // We don't reduce hp here directly, we return this as damage.

                    leech_target->stats.hp += leech;
                    if (leech_target->stats.hp > leech_target->stats.maxhp)
                        leech_target->stats.hp = leech_target->stats.maxhp;

                    if (target->type == PLAYER)
                    {
                        ndi(NDI_PURPLE, 0, target, "%s drains %d of your life!", hitter->name, leech);
                    }

                    if (leech_target->type == PLAYER)
                    {
                        ndi(NDI_ORANGE, 0, hitter, "You leeched %d life from %s!", leech, target->name);
                    }
                    else if (hitter_origin->type == PLAYER && leech_target->type == MONSTER)
                    {
                        ndi(NDI_ORANGE, 0, hitter_origin, "Your %s leeched %d life from %s!", leech_target->name, leech, target->name);
                    }
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_LIFESTEAL);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_LIFESTEAL);
            }
        }
    }

    /* AETHER */
    if (hitter->attack[ATNR_AETHER])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_AETHER]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_SPHERICAL;

            resist = target->resist[ATNR_AETHER];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_AETHER, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_AETHER);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_AETHER);
            }
        }
    }

    /* NETHER */
    if (hitter->attack[ATNR_NETHER])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_NETHER]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_SPHERICAL;

            resist = target->resist[ATNR_NETHER];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_NETHER, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_NETHER);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_NETHER);
            }
        }
    }

    /* CHAOS */
    if (hitter->attack[ATNR_CHAOS])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_CHAOS]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_SPHERICAL;

            resist = target->resist[ATNR_CHAOS];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_CHAOS, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_CHAOS);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_CHAOS);
            }
        }
    }

    /* DEATH */
    if (hitter->attack[ATNR_DEATH])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_DEATH]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_SPHERICAL;

            resist = target->resist[ATNR_DEATH];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_DEATH, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_DEATH);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_DEATH);
            }
        }
    }

    /* WEAPONMAGIC - Do greater equipment damage! */
    if (hitter->attack[ATNR_WEAPONMAGIC])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_WEAPONMAGIC]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | HIT_FLAG_DMG_WMAGIC | MATERIAL_BASE_SPECIAL;

            resist = target->resist[ATNR_WEAPONMAGIC];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_WEAPONMAGIC, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_WEAPONMAGIC);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_WEAPONMAGIC);
            }
        }
    }

    /* GODPOWER */
    if (hitter->attack[ATNR_GODPOWER])
    {
        slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_GODPOWER]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_SPECIAL;

            resist = target->resist[ATNR_GODPOWER];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    SendAttackMsg(target, hitter_origin, ATNR_GODPOWER, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_GODPOWER);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_GODPOWER);
            }
        }
    }

    /* COUNTERMAGIC */
    if (hitter->attack[ATNR_COUNTERMAGIC] && (target->type == PLAYER || QUERY_FLAG(target, FLAG_READY_SPELL)))
    {
        // Like channel attack but uses targets current mana as raw damage,
        // Only triggers on players or monsters with spell cast abilities.
        slot_raw_damage = (float)target->stats.sp * (0.01f * (float)hitter->attack[ATNR_COUNTERMAGIC]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_COUNTERMAGIC];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    target->stats.sp -= (int)slot_damage;
                    if (target->stats.sp < 0) target->stats.sp = 0;

                    SendAttackMsg(target, hitter_origin, ATNR_COUNTERMAGIC, slot_raw_damage, slot_damage);
                    fmaxdam += slot_damage;
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_COUNTERMAGIC);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_COUNTERMAGIC);
            }
        }
    }

    /* CANCELLATION */
    if (hitter->attack[ATNR_CANCELLATION] && (target->type == PLAYER || QUERY_FLAG(target, FLAG_READY_SPELL)))
    {
        // Same as countermagic, but without damage, so simple mana burner.
        // Only triggers on players or monsters with spell cast abilities.
        slot_raw_damage = (float)target->stats.sp * (0.01f * (float)hitter->attack[ATNR_CANCELLATION]);
        if (slot_raw_damage >= 1.0f)
        {
            flags |= HIT_FLAG_DMG | MATERIAL_BASE_MAGICAL;

            resist = target->resist[ATNR_CANCELLATION];
            if (resist < 100)
            {
                slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                if (slot_damage >= 1.0f)
                {
                    target->stats.sp -= (int)slot_damage;
                    if (target->stats.sp < 0) target->stats.sp = 0;

                    SendAttackMsg(target, hitter_origin, ATNR_CANCELLATION, slot_raw_damage, slot_damage);
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_CANCELLATION);
                }
            }
            else
            {
                send_resist_msg(target, hitter_origin, ATNR_CANCELLATION);
            }
        }
    }

    /* INTERNAL */
    if (hitter->attack[ATNR_INTERNAL])
    {
        // old twisted logic to handle poison via ATNR_INTERNAL
        // todo define poison force with 100% poison attack
        if (hitter->type == FORCE && hitter->subtype == SUBTYPE_FORCE_POISON)
        {
            slot_raw_damage = dam * (0.01f * (float)hitter->attack[ATNR_INTERNAL]);
            if (slot_raw_damage >= 1.0f)
            {
                resist = target->resist[ATNR_POISON];
                if (resist < 100)
                {
                    slot_damage = slot_raw_damage * (0.01f * (float)(100 - resist));
                    if (slot_damage >= 1.0f)
                    {
                        SendAttackMsg(target, hitter_origin, ATNR_POISON, slot_raw_damage, slot_damage);
                        fmaxdam += slot_damage;
                    }
                    else
                    {
                        send_resist_msg(target, hitter_origin, ATNR_POISON);
                    }
                }
                else
                {
                    send_resist_msg(target, hitter_origin, ATNR_POISON);
                }
            }
        }
        else
        {
            // we only suppress the display when nothing other has caused damage before
            if (fmaxdam <= 0.0f)
                flags |= HIT_FLAG_NO_DISPLAY;

            fmaxdam += dam * (0.01f * (float)hitter->attack[ATNR_INTERNAL]);
        }
    }

    /* Cap damage again to MAX_FINAL_DAMAGE. */
     sint32 maxdam;
     if (fmaxdam < (float)MAX_FINAL_DAMAGE)
     {
         maxdam = (sint32)fmaxdam;
     }
     else
     {
         maxdam = MAX_FINAL_DAMAGE;
     }

    /* something hit player - breaks resting/eating */
    if (target->type == PLAYER && CONTR(target)->rest_mode)
        CONTR(target)->rest_mode = 0;

    /* don't get in hp recovery mode when something is hitting you */
    // todo I allowed fast heal during combat, is this still triggering a change?
    if (target->type == PLAYER)
        CONTR(target)->damage_timer = PLAYER_HPGEN_DELAY;

    /* attack is done - lets check we have possible item dmg */
    if (flags & HIT_FLAG_DMG)
    {
        if (target->type == PLAYER)
        {
            int victim_tries = 1;
            int victim_chance = 2; // 2% Base
            if (flags & HIT_FLAG_DMG_ACID)
            {
                victim_tries += 2;
                victim_chance += 4;
            }
            if (flags & HIT_FLAG_DMG_WMAGIC)
            {
                victim_tries += 1;
                victim_chance += 8;
            }
            material_attack_damage(target, victim_tries, victim_chance, flags, (int)dam);
        }

        /* now lets check our attacker is a player - if so, give weapon an extra chance of being damaged */
        if (hitter->type == PLAYER)
        {
            material_attack_damage(hitter, 1, 2, flags | HIT_FLAG_WEAPON, (int)dam); // 2% chance (rolled directly to the weapon slot)
        }
    }

    // only track agro in mobs
    if (target->type == MONSTER)
    {
        /* we insert the aggro data in the mob, and report to the AI system */
        SET_FLAG(target, FLAG_NO_FIX_PLAYER);
        SET_FLAG(hitter, FLAG_NO_FIX_PLAYER);

        sint32 agro_dam;
        if (poison_damage >= 1.0f)
            agro_dam = maxdam + (sint32)poison_damage;
        else
            agro_dam = maxdam;

        if (maxdam > target->stats.hp)
            agro_dam = target->stats.hp;

        object_t *aggro_obj = aggro_update_info(target, hitter, hitter_origin, agro_dam);
        CLEAR_FLAG(hitter, FLAG_NO_FIX_PLAYER);
        CLEAR_FLAG(target, FLAG_NO_FIX_PLAYER);
    }

    // MANA SHIELD LOGIC
    if (maxdam > 0 && target->manashield_level > 0 && target->stats.sp > 0)
    {
        // Efficiency calculation:
        // Higher levels reduce the mana cost per damage point.
        // Formula: Mana_Cost = Damage * (1.5 - (level / 150.0))

        float efficiency = 1.5f - ((float)target->manashield_level / 150.0f);
        if (efficiency < 0.5f) efficiency = 0.5f; // sanity cap

        int mana_needed = 1 + (int)((float)maxdam * efficiency);

        if (target->stats.sp >= mana_needed) // full absorb
        {
            if (target->type == PLAYER)
                ndi(NDI_UNIQUE, 0, target, "Mana Shield absorbs %d damage (-%d mana).", maxdam, mana_needed);

            target->stats.sp -= mana_needed;
            maxdam = 0;
        }
        else // partial absorb
        {
            int absorbed_damage = (int)((float)target->stats.sp / efficiency);
            if (absorbed_damage <= 0) absorbed_damage = 1;

            if (target->type == PLAYER)
                ndi(NDI_UNIQUE, 0, target, "Mana Shield absorbs %d damage (-%d mana).", absorbed_damage, target->stats.sp);

            target->stats.sp = 0;
            maxdam -= absorbed_damage;
        }
    }

    // maxdam can be overridden here. returnvalue 0 means continue damage, but maxdam may be overridden.
    // Note that because this occurs in between displaying damage messages and displaying the floating
    // numbers, the script should explain the difference to the player (similar to Mana Shield above)
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_DAMAGE, target, hitter, hitter->owner, NULL, 0, 0, 0, &maxdam))
    {
        // keep multi-hit protection in place
        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
        {
            aggro_set_damage(target, hitter, dmg_obj);
        }

        return 0;
    }

    /* --- CLIENT DAMAGE DISPLAY HANDLING ---
     * Update target->last_damage accumulator for visual floating damage numbers.
     * We skip this entirely if HIT_FLAG_NO_DISPLAY is set. */
    if (!(flags & HIT_FLAG_NO_DISPLAY))
    {
        if (target->damage_round_tag != pticks)
        {
            target->last_damage = maxdam;
            target->damage_round_tag = pticks;
        }
        else
        {
            target->last_damage += maxdam;
        }
    }

    if (target->type == MONSTER && QUERY_FLAG(target, FLAG_LIFELINKED))
    {
         /* --- LIFE LINK HANDLING ---
         * Calculate actual HP lost by the minion (capped at minion's current HP).
         */
        int life_lost = (target->stats.hp < maxdam) ? target->stats.hp : maxdam;
        if (life_lost > 0)
        {
            object_t *owner = target->owner;
            if (OBJECT_VALID(owner, target->owner_count))
            {
                /* Check if owner was already hit this server tick. */
                if (owner->damage_round_tag != pticks)
                {
                    owner->damage_round_tag = pticks;
                    owner->last_damage = life_lost;
                }
                else
                {
                    owner->last_damage += life_lost;
                }

                /* Accumulate Life Link damage directly to owner */
                owner->stats.hp -= life_lost;

                if (owner->type == PLAYER)
                {
                    ndi(NDI_RED, 0, owner, "You feel a pain surge through your soul link! (-%d HP)", life_lost);
                }

                /* Did the transferred Life Link damage kill the owner? */
                if (owner->stats.hp <= 0)
                {
                    // kill_object (kill player) teleports players to their home spots, so remember this map spot first
                    msp_t *msp = NULL;
                    if (owner->map)
                        msp = MSP_KNOWN(owner);

                    /* Trigger owner kill logic safely */
                    if (kill_object(owner, hitter_origin, "died", "life link drained your last life.") == NULL)
                    {
                        /* Owner actually died (no Lifesave) -> Pass last_damage to map tile */
                        if (msp)
                        {
                            msp->last_damage = owner->last_damage;
                            msp->round_tag = pticks;
                            play_sound_map(msp, SOUND_PLAYER_KILLS, SOUND_NORMAL);
                        }
                    }
                }
            }
        }
    }

    // Add damage
    target->stats.hp -= maxdam;

    // Handle the kill
    if (target->stats.hp <= 0)
    {
        // kill_object (kill player) teleports players to their home spots, so remember this map spot first
        msp_t *msp = NULL;
        if (target->map)
            msp = MSP_KNOWN(target);

        // kill_object returns NULL if victim actually died.
        if (kill_object(target, hitter, NULL, NULL) == NULL)
        {
            // coming here monsters are replaced by their corpses, where a dead player is teleported to his homespot
            // in both cases the damage is written to the map spot directly, so client can show something

            /* Show Damage System for clients
             * whatever is dead now, we check map. If it on map, we redirect last_damage
             * to map space, giving player the chance to see the last hit damage they had
             * done. If there is more as one object killed on a single map tile, we overwrite
             * it now. This visual effect works pretty good. MT */
            /* no pet/player/monster checking now, perhaps not needed */

            if (msp)
            {
                // in situations where only one player is on map, and he is the one who is dying and teleporting to his homespot
                // showing the last damage and triggering the dead sound is unnessarry processing
                // but in 99,9% it is the player killing a monster here, so to check for other players on maps in this 99,9% cases would be a lot more unnessary processing
                if (target->damage_round_tag == pticks) // damage is done this server tick? do we really need this extra check here?
                {
                    // show damage on the spot where the kill was and play the sound there
                    msp->last_damage = target->last_damage; // damage
                    msp->round_tag = target->damage_round_tag; // and ptick stamp
                    play_sound_map(msp, SOUND_PLAYER_KILLS, SOUND_NORMAL);
                }
            }
            return maxdam;
        }
        // Could be we are here because of a LIFESAVE item prevented death-magic
        // or because an event handled the death situation
        // we stop here, we don't add any poison or other forces in this situations

        if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
            aggro_set_damage(target, hitter, dmg_obj);
        
        return maxdam;
    }
    /* Eneq(@csd.uu.se): Check to see if monster runs away. */
    /* TODO: gecko: this should go into a behaviour... */
    else if (target->type == MONSTER && target->run_away &&
            target->stats.hp <= (target->stats.maxhp * (sint32)target->run_away) / 100)
    {
        SET_FLAG(target, FLAG_RUN_AWAY);
    }

    if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO))
        aggro_set_damage(target, hitter, dmg_obj);

    if (poison_damage >= 1.0f) // we check against the resist included damage
    {
        // but we send the full damage without resist calculation to apply_poison
        apply_poison(target, hitter_origin, (sint32)poison_raw_damage, &flags);
    }

    // using a fast, bitwise roll with a built-in ~6% failure chance at max cap (120).
    // and a percentage reduction in attack chance due to resistance
    int net_chance;
    if (hitter->attack[ATNR_DRAIN])
    {
        net_chance = (hitter->attack[ATNR_DRAIN] * (100 - target->resist[ATNR_DRAIN])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You drain %s!", target->name);

            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s drains you!", hitter->name);

            apply_drain(target, 1, &flags); // drain 1 level
        }
    }

    if (hitter->attack[ATNR_DEPLETION])
    {
        net_chance = (hitter->attack[ATNR_DEPLETION] * (100 - target->resist[ATNR_DEPLETION])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You deplete %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s depletes you!", hitter->name);

            apply_depletion(target, -1, 1 , &flags); /* Drain 1 random stats */
        }
    }

    if (hitter->attack[ATNR_CONFUSION])
    {
        net_chance = (hitter->attack[ATNR_CONFUSION] * (100 - target->resist[ATNR_CONFUSION])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You confuse %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s confuses you!", hitter->name);

            apply_confuse(target, hitter);
        }
    }

    if (hitter->attack[ATNR_SLOW])
    {
        net_chance = (hitter->attack[ATNR_SLOW] * (100 - target->resist[ATNR_SLOW])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You slow %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s slows you!", hitter->name);

           apply_slow(target, hitter, &flags);
        }
    }

    if (hitter->attack[ATNR_FEAR])
    {
        net_chance = (hitter->attack[ATNR_FEAR] * (100 - target->resist[ATNR_FEAR])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You scared %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s scares you!", hitter->name);

            apply_fear(target, hitter, &flags);
        }
    }

    if (hitter->attack[ATNR_SNARE])
    {
        net_chance = (hitter->attack[ATNR_SNARE] * (100 - target->resist[ATNR_SNARE])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You snared %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s snares you!", hitter->name);

            apply_snare(target, hitter, &flags);
        }
    }

    if (hitter->attack[ATNR_PARALYZE])
    {
        net_chance = (hitter->attack[ATNR_PARALYZE] * (100 - target->resist[ATNR_PARALYZE])) / 100;
        if (net_chance > (RANDOM() & 127))
        {
            flags |= HIT_FLAG_PARALYZED_ADD;

            if (hitter_origin->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter_origin, "You paralyzed %s!", target->name);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s paralyzes you!", hitter->name);
        }

    }

    // entities in para stun ignore new incoming para hits
    // this prevents a perma para stun situation
    // but this will not break a para effect
    // with no new para hit, we always end an existing para stun
    // so multiply para hits, increase para stun, but max to the default para food value

    if (flags & HIT_FLAG_PARALYZED_ADD)
    {
        if (!QUERY_FLAG(target, FLAG_PARALYZED))
        {
            apply_paralyze(target, hitter, &flags);
        }
    }
    else if (QUERY_FLAG(target, FLAG_PARALYZED))
    {
        remove_paralyze(target);
        if (target->type == PLAYER)
            ndi(NDI_YELLOW, 0, target, "The impact breaks your paralysis!");
    }

    // neccessary fix player/monster call is now only once and only when player/monster survived the damage
    if (flags & HIT_FLAG_NEEDS_FIX)
    {
        if (target->type == MONSTER)
        {
            FIX_MONSTER(target, "damage_ob");
        }
        else if (target->type == PLAYER)
        {
            FIX_PLAYER(target, "damage_ob");
        }
    }

    // allow first add all the forces only to remove monster later?
    // we have no working map scenario for ghost hit or splitting mobs
    // also mobs need spawn points, if they split we generate homeless mobs decaying and loot droping from alone

    // 2026 I deactivate this two "features".
    // Ghost hit and deleting the hitter without checking its a player?
    // Calling an OBJECT_FREE each damage_ob call for a feature we don't support atm?
#if 0
    /* Used to be ghosthit removal - we now use the ONE_HIT flag.  Note
     * that before if the player was immune to ghosthit, the monster
     * remained - that is no longer the case.
     */
    if (QUERY_FLAG(hitter, FLAG_ONE_HIT))
    {
        remove_ob(hitter); /* Remove, but don't drop inventory */
        move_check_off(hitter, NULL, MOVE_FLAG_VANISHED);
    }
    /* Lets handle creatures that are splitting now */
    else if (!OBJECT_FREE(target) && QUERY_FLAG(target, FLAG_SPLITTING))
    {
        /* TODO: this might need some updating for the new AI system
         * gecko 2006-05-01 */
        int     i;
        int     friendly        = QUERY_FLAG(target, FLAG_FRIENDLY);
        int     unaggressive    = QUERY_FLAG(target, FLAG_UNAGGRESSIVE);
        object_t *owner           = get_owner(target);

        if (!target->other_arch)
        {
            LOG(llevBug, "BUG:: %s/damage_ob(): %s[%d] attempted split without other_arch!\n",
                __FILE__, STRING_OBJ_NAME(target), TAG(target));
            return maxdam;
        }

        remove_ob(target);
        if (move_check_off(target, NULL, MOVE_FLAG_VANISHED) == MOVE_RETURN_SUCCESS)
        {
            msp_t *msp = MSP_KNOWN(target);

            for (i = 0; i < NROFNEWOBJS(target); i++)
            {
                /* This doesn't handle target->more yet */
                object_t *tmp = arch_to_object(target->other_arch);
                sint8   j;

                tmp->stats.hp = target->stats.hp;
                if (friendly)
                {
                    SET_FLAG(tmp, FLAG_FRIENDLY);
                    if (owner != NULL)
                        set_owner(tmp, owner);
                }
                if (unaggressive)
                    SET_FLAG(tmp, FLAG_UNAGGRESSIVE);
                j = overlay_find_free(msp, tmp, 1, OVERLAY_7X7, 0);
                if (j != -1)
                {
                    /* Found spot to put this monster */
                    tmp->x = target->x + OVERLAY_X(j);
                    tmp->y = target->y + OVERLAY_Y(j);
                    (void)insert_ob_in_map(tmp, target->map, NULL, 0);
                }
            }
        }
    }
#endif
    return maxdam;
}

// roll the attack in relation to ac/wc

// players hate fumbling, so implementing a to hard fumble logic is always a dislike logic for players
// compared to this, we have always hits on ma attacks, if gear sf is under 0
// where priest with some few wisdom points comes fast to an always fumble 1%

// this function is called from hit_with_arrow, do_skill_attack and ai_melee_attack_enemy
// hitter is the player/monster behind the attack, // hit_obj could be a projectile
// with hit_obj = null function copies hitter to hit_obj
// hitter->type == PLAYER is a player attacking with melee or range
// hit_obj->type == ARROW is a projectile from a player/monster
// hit_obj->type == PLAYER is a player using melee

// return 0 = error and damage = 0
// return > 0 = damage
// return < 0 = fumble in % (-100 or < -100)
int attack_ob(object_t *target, object_t *hitter, object_t *hit_obj)
{
    // caller analysis:
    // we get called by skill_attack with valid target and hitter. hitter is player, attack is melee
    // we get called by attack_ai with valid target and hitter. hitter is monster, attack is melee
    // we get called by hit with arrow, where projectile is for sure incoming as hit_obj and has a guaranteed owner

    /* ========================================================
     * 1. PRE-VALIDATION & MULTI-TILE HEAD RESOLUTION
     * ======================================================== */
    // target/hitter is currently guaranteed non null, but keep this check for now
    if (!target || !hitter) return 0;

    // Resolve Multi-Tile Heads immediately
    if (target->head) target = target->head;
    if (hitter && hitter->head) hitter = hitter->head;

    const uint8 hitter_type = hitter->type;

    /*
     * Identify attack vector:
     * - If hit_obj is NULL, this is a DIRECT / MELEE attack where hitter is the attacking body.
     * - If hit_obj is set (e.g. ARROW/SPELL_MISSILE), hit_obj does the actual impact.
     */

    int is_missile_attack;
    if (!hit_obj)
    {
        /* Sanity Check: Melee hitter must be Player or Monster */
        if (!(hitter_type == PLAYER) && !(hitter_type == MONSTER))
        {
            LOG(llevInfo, "attack_ob(): Invalid hitter type '%s' (not player or monster)\n", STRING_OBJ_NAME(hitter));
            return 0;
        }

        hit_obj = hitter;
        is_missile_attack = 0;
    }
    else
    {
        /* Sanity Check: Range hit_obj must be ARROW or Monster */
        if (!(hit_obj->type == ARROW))
        {
            LOG(llevInfo, "attack_ob(): Invalid hit_obj type '%s' (not arrow)\n", STRING_OBJ_NAME(hit_obj));
            return 0;
        }
        is_missile_attack = 1;
    }

    /* Plugin Event Trigger */
    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, target, hitter, hit_obj, NULL, 0, 0, 0, NULL))
        return 0;

    /* ========================================================
     * 2. STATE UPDATES & ANIMATIONS
     * ======================================================== */
    /* Trigger attack animation for melee players */
    if (hitter_type == PLAYER && !is_missile_attack)
    {
        CONTR(hitter)->anim_flags |= PLAYER_AFLAG_ENEMY; /* do one swing */
    }

    /* Delay HP regeneration for players under attack */
    // todo check if this is still needed
    if (target->type == PLAYER)
        CONTR(target)->damage_timer = PLAYER_HPGEN_DELAY;

    /* ========================================================
     * 3. COMBAT STATS INITIALIZATION
     * ======================================================== */
    int dam = hit_obj->stats.dam; // attacker damage
    int wc = hit_obj->stats.wc;  // attacker wc
    int ac = target->stats.ac; // defender ac

    /* ========================================================
     * 4. DEFENDER & ATTACKER MODIFIERS
     * ======================================================== */
    const uint8 target_type = target->type;

    /* --- MONSTER DEFENDER SPECIALS --- */
    if (target_type == MONSTER)
    {
        // Sleeping Target: Wake up & penalty
        if (QUERY_FLAG(target, FLAG_SLEEP))
        {
            CLEAR_FLAG(target, FLAG_SLEEP); // wake up
            ac -= 100;
        }

        // Fleeing Target: Reduce offensive capability (Legacy behavior preserved)
        if (QUERY_FLAG(target, FLAG_RUN_AWAY))
            wc -= 10;
    }

    /*
     * STEALTH ATTACK (Ranged Only, Player Only)
     * Only applies to aimed projectile hits on non-alerted monsters.
     */
    if (hitter_type == PLAYER &&
        is_missile_attack &&
        target_type == MONSTER &&
        !OBJECT_VALID(target->enemy, target->enemy_count) &&
        MOB_DATA(target) != NULL &&
        !mob_can_see_obj(target, hitter, MOB_DATA(target)->known_mobs))
    {
        ndi(NDI_ORANGE, 0, hitter, "Stealth attack! (increased hit chance)");
        ac -= 100;
    }

    /* --- INVISIBILITY & VISION CHECKS --- */
    // Target is invisible to the actual hitter
    if (IS_NORMAL_INVIS_TO(target, hitter))
    {
        wc -= 100;
    }

    /* Hitter is blind: heavy accuracy penalty */
    // todo blind should be handled in fix player/monster
    // todo target should be also capped, when blind
    // todo blind is currently completely not working, no blind attack, no blind force
    // we could add such a mechanic on light attack type, but wc -100 could be to hard
    // I deactivate this for the moment
    /*if (QUERY_FLAG(hitter, FLAG_BLIND))
    {
        wc -= 100;
    }*/

    /* Target is scared: reduced defense/AC */
    // todo scared should be handled in fix player/monster
    // also monster ai code has a check, that scared monsters don't attack
    if (QUERY_FLAG(target, FLAG_SCARED))
    {
        ac -= 50;
    }

    /* Attack across different altitudes (Airborne vs. Ground only melee) */
    if (!is_missile_attack && IS_AIRBORNE(hitter) != IS_AIRBORNE(target))
    {
        wc -= 10;
    }

    // players don't like missing or fumbling to often
    // so a clean 50:50 chance when wc and ac are same don't work atm
    // I keep the old shift, so a wc == ac is a 100% as base idea
    // but this leads fast to a late game, where high mobs in late game areas mainly miss the whole time against player ac builds
    // we can't ac/wc scale monsters in fix_monster to hard, because we also have a lot of map maker hard set values
    // for example ghostly soldiers in mv have around 70+ ac wc
    // and players can fast reach 150-200+ ac
    // so this hard 100% range need a "weakening" factor
    // let's try gemini's idea and add a division by 3 to bring back late game mobs in game
    // high player ac is still a great help, but no more lead to "immunity" builds
    // with this new "weakening" there is also no more need for this "dynamic" always hit/miss system
    // I tuned it to fix 5% always hit/miss

    int chance = 100 + (wc - ac) / 3;
    int roll = RANDOM_ROLL(0, 100); // dice 100 (0-99), lower the roll, better it is

// #define ATTACK_DEBUG
#ifdef ATTACK_DEBUG
    if (hitter_type == PLAYER)
        ndi(NDI_RED, 0, hitter, "You roll %d chance %d wc %d ac %d", roll, chance, wc, ac);
    if (target_type == PLAYER)
        ndi(NDI_RED, 0, target, "Hitter roll %d chance %d wc %d ac%d", roll, chance, wc, ac);
#endif

    // 5% always hit, 5% always miss
    if (roll < 5 || (roll < 95 && roll < chance))
    {
        /* HIT */
        if (is_missile_attack)
            play_sound_map(MSP_KNOWN(hitter), SOUND_ARROW_HIT, SOUND_NORMAL);
        else
        {
            if (hitter->attack[ATNR_SLASH])
                play_sound_map(MSP_KNOWN(hitter), SOUND_HIT_SLASH, SOUND_NORMAL);
            else if (hitter->attack[ATNR_CLEAVE])
                play_sound_map(MSP_KNOWN(hitter), SOUND_HIT_CLEAVE, SOUND_NORMAL);
            else if (hitter->attack[ATNR_IMPACT])
                play_sound_map(MSP_KNOWN(hitter), SOUND_HIT_IMPACT, SOUND_NORMAL);
            else
                play_sound_map(MSP_KNOWN(hitter), SOUND_HIT_PIERCE, SOUND_NORMAL);
        }

        // Critical Hit logic (Dexterity check)
        // dex 1 is chance 1%, dex 125 is chance 100%
        chance = (int)(0.5f + 0.8f * hitter->stats.Dex);

        if (RANDOM_ROLL(0, 100) < chance)
        {
            // Critical Damage
            // 20% (old direct hit value) and additionally a roll between dex / 2 and dex * 2
            int crit_bonus = 20 + RANDOM_ROLL(hitter->stats.Dex / 2, hitter->stats.Dex * 2);
            if (target_type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s Critical Hit! (+%d%% damage)", hitter->name, crit_bonus);
            if (hitter_type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter, "Critical Hit! (+%d%% damage)", crit_bonus);
            dam = (int)(dam * (1.0f + 0.01f * crit_bonus));
        }
    }
    else
    {
        /* MISS / FUMBLE */
        int fumble = 0;
        if (!is_missile_attack) // Arrows don't fumble
        {
            // Fumble in relation to dex only
            chance = 100 - (int)(0.8f * hitter->stats.Dex);
            if (chance < 1) chance = 1; // at least 1% fumble chance for high dex players
            if (RANDOM_ROLL(0, 100) < chance)
            {
                fumble = - 100; // 100% delay penalty (one full weapon swing)

                if (target_type == PLAYER)
                    ndi(NDI_PURPLE, 0, target, "%s fumbles!", hitter->name);
                if (hitter_type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You fumble!");
            }
            else
            {
                if (target_type == PLAYER)
                    ndi(NDI_PURPLE, 0, target, "%s misses you!", hitter->name);
                if (hitter_type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You miss %s!", target->name);
            }

            if (hitter_type == PLAYER)
                play_sound_map(MSP_KNOWN(hitter), SOUND_MISS_PLAYER, SOUND_NORMAL);
            else
                play_sound_map(MSP_KNOWN(hitter), SOUND_MISS_MOB, SOUND_NORMAL);
        }
        return fumble; // we miss/fumble
    }

    if (hit_obj->type == PLAYER) // (hitter->type == PLAYER && !is_missile_attack)
    {
        player_t *pl = CONTR(hit_obj);

        if (pl && pl->selected_weapon)
        {
            int sw_subtype = pl->selected_weapon->subtype;
            if (target->more)
            {
                if (sw_subtype >= WEAP_POLE_IMPACT) // && sw_subtype <= WEAP_POLE_CLEAVE) // need this if we implement more subtypes
                {
                    dam *= 2; // Polearms deal double damage (+100%) to multi-tile targets
                    ndi(NDI_ORANGE, 0, hitter, "Polearm Strike! (+100%% damage)");
                }
            }
            else
            {
                if (sw_subtype >= WEAP_2H_IMPACT && sw_subtype <= WEAP_2H_CLEAVE)
                {
                    dam = (int)(1.5f * dam); // 2H Weapons deal +50% damage to normal targets (non multi-tile)
                    ndi(NDI_ORANGE, 0, hitter, "2Handed Strike! (+50%% damage)");
                }
            }
        }
    }

    return damage_ob(target, dam ? dam : 1, hit_obj);
}


/* hit_map() causes hitter to damage every damageable object on msp.
 *
 * I'm not entirely sure how useful it really is to have msp as a separate
 * parameter as you probably only want to damage those objects where hitter
 * actually is. It does mean that hitter needn't be there (or even on a map at
 * all), so I guess we have a bit more flexibility in when we call this
 * function, if that's helpful.
 *
 * Before damaging an object any ATTACK script on that object is run and if it
 * returns true it escapes damage.*
 *
 * NOTE (Refactoring 2026):
 * Changed for more speed, removing obsolete visual projectile deflections.
 * This makes deflect_castable gear a universal, individual defensive tool
 * against any area/spell damage. Future testing will show if this balance
 * change brings more advantages or disadvantages.
 *
 * Returns: hit count */

sint32 hit_map(object_t *hitter, msp_t *msp)
{
    tag_t     hitter_tag;
    object_t *owner, *this, *next;
    sint32    hit_count;

    if (!msp || !msp->first) return 0;

    hitter_tag = hitter->count;

    if (!(owner = get_owner(hitter)))
    {
        owner = hitter;
    }

    hit_count = 0;
    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if (this->head)
        {
            this = this->head;
        }

        if (this == hitter || (this->type != PLAYER && this->type != MONSTER))
        {
            continue;
        }

        if (get_friendship(owner, this) >= FRIENDSHIP_HELP)
        {
            continue;
        }

        tag_t this_tag = this->count;

        if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, this, hitter, hitter, NULL, 0, 0, 0, NULL))
        {
            /* If the hitter was deleted by the plugin  */
            if (!OBJECT_VALID(hitter, hitter_tag))
            {
                break;
            }

            /* Apply damage if the victim still exists. */
            if (OBJECT_VALID(this, this_tag))
            {
                damage_ob(this, hitter->stats.dam, hitter);
                hit_count++;
            }

            /* Safety check: Is our projectile still active after impact? */
            if (!OBJECT_VALID(hitter, hitter_tag))
            {
                break;
            }
        }
    }
    return hit_count;
}

/**
 * Processes a missile hitting a victim.
 * Handles reflection, damage application, events, and piercing logic.
 *
 * @param victim  The object being hit (Player/Monster)
 * @param hitter  The entity behind the attack (Player/Monster owner of the missile)
 * @param missile The projectile object (arrow, thrown item)
 *
 * @return 1 on hit/consumed, 0 on miss, -1 if reflected
 */
// Note: Ownerless missile will be removed by move_missile and move_apply
int hit_with_arrow(object_t *victim, object_t *hitter, object_t *missile)
{
    // We have 2 callers, both guarantee non null victim, hitter(owner) and missile
    // Keep this for the moment, till all is stable.
    if (!victim || !hitter || !missile)
    {
        LOG(llevDebug, "Debug: hit_with_arrow called with NULL argument! (v:%p, h:%p, m:%p)\n",
            (void*)victim, (void*)hitter, (void*)missile);
        return 0;
    }

    tag_t missile_tag = missile->count;
    tag_t victim_tag = victim->count;

    /* =========================================================================
     * 1. REFLECTION CHECK
     * ========================================================================= */
    if (QUERY_FLAG(victim, FLAG_REFL_MISSILE) && !QUERY_FLAG(missile, FLAG_WAS_REFLECTED))
    {
        /* Piercing ammo or melee shot breaks/ignores reflection */
        int is_melee_shot = (missile->last_sp == missile->stats.grace);
        int is_piercing   = (missile->last_eat > 0);

        if (!is_piercing && !is_melee_shot)
        {
            SET_FLAG(missile, FLAG_WAS_REFLECTED);
            play_sound_map(MSP_KNOWN(missile), SOUND_MISS_BLOCK, SOUND_NORMAL);
            return -1; /* Signal reflection */
        }
    }

    /* =========================================================================
     * 2. ATTACK EVENT & DAMAGE CALCULATION
     * ========================================================================= */
    int single_tile = (!victim->more);
    int attack_result = 0;
    if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, victim, hitter, missile, NULL, 0, 0, 0, NULL))
    {
        /* attack_ob returns: >0 damage/hit, 0 miss, <0 fumble */
        attack_result = attack_ob(victim, hitter, missile);
    }

    /* Verify missile object is still valid */
    if (!OBJECT_VALID(missile, missile_tag))
    {
        return 1;
    }

    /* =========================================================================
     * 3. PIERCING & MISSILE STOP LOGIC
     * ========================================================================= */
    if (attack_result > 0)
    {
        /* Pierce logic: arrow passes through if pierce count (last_eat) remains
         * and target is single-tile (multi-tile mobs absorb piercing arrows) */
        if (missile->last_eat > 0 && single_tile)
        {
            missile->last_eat--; /* Decrease pierce count, arrow continues flight! */
            return 1;
        }
    }

    /* Arrow missed OR hit without remaining pierce: Stop and destroy/drop missile */
    int victim_alive = OBJECT_VALID(victim, victim_tag);
    plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, missile, victim_alive ? victim : NULL, NULL, NULL, 0, 0, 0, NULL);
    stop_missile(missile);

    /* Return 1 for successful hit/consumed, 0 for miss */
    return (attack_result > 0) ? 1 : 0;
}

/**
 * Merges a new poison effect into an existing active poison force object.
 *
 * Recalculates total remaining poison damage and normalizes it over a shared
 * duration, ensuring neither effect is wasted while preventing exponential stacking.
 *
 * @note Internal helper function for apply_poison().
 *
 * @param force            Pointer to the active poison force object on victim.
 * @param new_ticks        Duration (in ticks/food) of the incoming poison effect.
 * @param new_dmg_per_tick Damage per tick of the incoming poison effect.
 */
static void merge_in_poison_force(object_t *force, sint16 new_ticks, sint32 new_dmg_per_tick)
{
    // Preconditions guaranteed by apply_poison(): force != NULL, new_ticks > 0, new_dmg_per_tick > 0

    sint16 old_ticks = force->stats.food - 1; /* FIX: Sub 1 to account for the engine's early-exit deletion at food == 0 */

    /* Fallback for invalid or expired force ticks */
    if (old_ticks <= 0)
    {
        if (old_ticks < 0)
            LOG(llevDebug, "DEBUG:: %s/merge_in_poison_force(): Force with food < 1.\n", __FILE__);

        force->stats.food = new_ticks + 1; /* FIX: Add +1 to account for the engine's early-exit deletion at food == 0 */
        force->stats.dam = new_dmg_per_tick;
        return;
    }

    sint32 force_dam = force->stats.dam;

    /* Fallback for 0 and invalid existing force damage */
    if (force_dam <= 0)
    {
        // 0 case don't log (atm more theoretically situation)
        if (force_dam < 0)
            LOG(llevDebug, "DEBUG:: %s/merge_in_poison_force(): Force with dam < 0.\n", __FILE__);

        force->stats.food = new_ticks + 1; /* FIX: Add +1 to account for the engine's early-exit deletion at food == 0 */
        force->stats.dam = new_dmg_per_tick;
        return;
    }

    /* Fast path: Both poisons share the exact same duration */
    if (old_ticks == new_ticks)
    {
        force->stats.dam += new_dmg_per_tick;
        return;
    }

    sint16 force_food;
    sint32 missing_dam;

    /* Calculate excess damage volume from the longer-lasting poison */
    if (old_ticks < new_ticks)
    {
        missing_dam = (sint32)(new_ticks - old_ticks) * new_dmg_per_tick;
        force_food = old_ticks;
    }
    else
    {
        missing_dam = (sint32)(old_ticks - new_ticks) * force_dam;
        force_food = new_ticks;
    }

    // Step 1: Base damage sum for overlapping ticks
    force_dam += new_dmg_per_tick;

    // Step 2: Convert excess damage pool into additional duration ticks
    sint32 extra_ticks = (missing_dam / force_dam);
    if (extra_ticks > 0)
    {
        force_food += extra_ticks;
        missing_dam -= force_dam * (sint32)extra_ticks;
    }

    // Step 3: Distribute remaining excess damage evenly across all active ticks
    force->stats.dam = force_dam + (missing_dam / (sint32)force_food);
    force->stats.food = force_food + 1;  /* FIX: Add +1 to account for the engine's early-exit deletion at food == 0 */
}

/**
 * Applies or updates a poison force on a target (Player or Monster).
 * Handles resistance mitigation, immunity messaging, stat loss, and force creation/merging.
 *
 * @param target Pointer to the target being poisoned (Player/Monster).
 * @param hitter Pointer to the object inflicting the poison (Weapon, Spell, Poison item).
 * @param dam    Raw incoming poison damage before target resistance calculation.
 * @param flags  Pointer to attack flags (used to raise HIT_FLAG_NEEDS_FIX on stat loss).
 */
void apply_poison(object_t *target, object_t *hitter, sint32 dam, int *flags)
{
    if (target->type != PLAYER && target->type != MONSTER)
        return;

    /* =========================================================================
     * 1. RESISTANCE & IMMUNITY CHECK (Early Exit)
     * ========================================================================= */
    sint16 poison_res = target->resist[ATNR_POISON];
    if (poison_res >= 100)
    {
        /* Target is fully immune */
        send_resist_msg(target, hitter, ATNR_POISON);
        return;
    }

    /* Calculate actual damage after resistance (supports negative resists for extra dam) */
    if (poison_res != 0)
    {
        dam = (dam * (100 - (sint32)poison_res)) / 100;
    }

    /* Zero or negative damage remaining -> Cancel force creation & inform hitter */
    if (dam <= 0)
    {
        send_resist_msg(target, hitter, ATNR_POISON);
        return;
    }

    /* =========================================================================
     * 2. ARCHETYPE & FORCE LOOKUP
     * ========================================================================= */
    archetype_t *at = archetype_global._poisoning;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_poison(): Global archetype '_poisoning' missing!\n", __FILE__);
        return;
    }

    /* Determine base ticks for this poison source */
    sint16 ticks = (hitter->type == POISON) ? hitter->last_heal : at->clone.stats.food;
    if (ticks < 1)
    {
        LOG(llevDebug, "DEBUG:: %s/apply_poison(): Invalid poison ticks (< 1).\n", __FILE__);
        ticks = 6; /* Safe fallback */
    }

    sint32 tick_dam;
    if (dam < ticks)
    {
        /* The poison is too weak for the standard duration.
         * Compress ticks to match the damage volume so no damage is lost. */
        tick_dam = 1;
        ticks = (sint16)dam;
    }
    else
    {
        tick_dam = dam / (sint32)ticks;
    }

    /* Look for existing poison force in victim's inventory */
    object_t *poisoning = present_arch_in_ob(at, target);

    /* =========================================================================
     * 3. APPLY NEW POISON FORCE
     * ========================================================================= */
    if (poisoning == NULL)
    {
        poisoning = arch_to_object(at);
        if (poisoning == NULL)
        {
            LOG(llevBug, "BUG:: %s/apply_poison(): Failed to clone arch poisoning.\n", __FILE__);
            return;
        }

        poisoning->stats.food = ticks + 1; /* FIX: Add +1 to account for the engine's early-exit deletion at food == 0 */
        poisoning->stats.dam  = tick_dam;

        /* poisoning->level = hitter->level; */
        /* TODO: Currently level is not needed in relation to poison calc/cleaning.
         * Poison intensity is driven purely by damage/ticks and stat loss. */

        /* copy_owner(poisoning, hitter); */
        /* NOTE: We deliberately do NOT copy the owner to the poison force:
         * Since only one poison force exists per target, multi-attacker scenarios
         *    cannot attribution ownership.


        // if (hitter->type == POISON) poisoning->speed_left = poisoning->speed; /* speed of ticks */
        // thats not speed of ticks, thats maximal the initial time factor for the first tick
        // I dont see a sense in here, instead of starting the first tick in 1 second, we start it in 0.150 second?
        // I deactivate this here. I dont see player noticable difference, if they drink for fun/by mistake a poison booze.

        if (target->type == PLAYER)
        {
            if (dam >= 100)
            {
                sint8 base_loss;
                sint8 mental_loss;
                if (dam >= 1000)
                {
                    base_loss = 10;
                    mental_loss = 5;
                }
                else
                {
                    base_loss = (sint8)(dam / 100);
                    mental_loss = base_loss / 2;
                }

                poisoning->stats.Str = -base_loss;
                poisoning->stats.Con = -base_loss;
                poisoning->stats.Dex = -base_loss;

                if (mental_loss > 0)
                {
                    poisoning->stats.Pow = -mental_loss;
                    poisoning->stats.Int = -mental_loss;
                    poisoning->stats.Wis = -mental_loss;
                    poisoning->stats.Cha = -mental_loss;
                }

                *flags |= HIT_FLAG_NEEDS_FIX;
            }

            if (hitter->type == POISON)
            {
                ndi(NDI_UNIQUE, 0, target, "You suddenly feel very ill.");
            }
            else
            {
               ndi(NDI_UNIQUE, 0, target, "%s has poisoned you!", STRING_OBJ_NAME(hitter));
            }
        }

        SET_FLAG(poisoning, FLAG_NO_FIX_OBJECT);
        insert_ob_in_ob(poisoning, target);
        CLEAR_FLAG(poisoning, FLAG_NO_FIX_OBJECT);
        SET_FLAG(poisoning, FLAG_APPLIED);
    }
    else
    /* =========================================================================
     * 4. MERGE WITH EXISTING POISON FORCE
     * ========================================================================= */
    {
        merge_in_poison_force(poisoning, ticks, tick_dam);

        if (target->type == PLAYER)
        {
            if (hitter->type != POISON)
            {
                ndi(NDI_UNIQUE, 0, target, "%s deepens your poisoning!", STRING_OBJ_NAME(hitter));
            }
            else
            {
                /* Player drinks/eats poison again while already poisoned */
                ndi(NDI_UNIQUE, 0, target, "The poison in your system deepens.");
            }

            if (dam >= 100)
            {
                sint8 base_loss;
                sint8 mental_loss;
                if (dam >= 1000)
                {
                    base_loss = 10;
                    mental_loss = 5;
                }
                else
                {
                    base_loss = (sint8)(dam / 100);
                    mental_loss = base_loss / 2;
                }

                if (base_loss > -poisoning->stats.Con)
                {
                    poisoning->stats.Str = -base_loss;
                    poisoning->stats.Con = -base_loss;
                    poisoning->stats.Dex = -base_loss;

                    if (mental_loss > -poisoning->stats.Pow)
                    {
                        poisoning->stats.Pow = -mental_loss;
                        poisoning->stats.Int = -mental_loss;
                        poisoning->stats.Wis = -mental_loss;
                        poisoning->stats.Cha = -mental_loss;
                    }

                    *flags |= HIT_FLAG_NEEDS_FIX;
                }
            }
        }
    }
}

// archetyp default settings : last_heal 25, food 5
void apply_slow(object_t *target, object_t *hitter, int *flags)
{
    archetype_t *at = archetype_global._slowness;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_slow(): Couldn't find archetype slowness.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);
        // we keep the archetyps default settings
        *flags |= HIT_FLAG_NEEDS_FIX; // order a fix player/monster

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "The world suddenly moves faster!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s suddenly moves slower!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }
    else
    {
          // no need to order a fix player/monster when we are at maxed slownesscap
         if (ob->last_heal < 70)
         {
             ob->last_heal += at->clone.last_heal;
             *flags |= HIT_FLAG_NEEDS_FIX;
         }
         ob->stats.food += at->clone.stats.food;
    }

    if (ob->last_heal > 70)  ob->last_heal = 70;
    if (ob->stats.food > 25) ob->stats.food = 25;
}

// archetyp default settings : food 5
void apply_fear(object_t *target, object_t *hitter, int *flags)
{
    archetype_t *at = archetype_global._fear;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_fear(): Couldn't find archetype fear.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);
        // we keep the archetyps default settings
        *flags |= HIT_FLAG_NEEDS_FIX; // order a fix player/monster

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "You are scared to death!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s suddenly looks scared!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }
    else
    {
         ob->stats.food += at->clone.stats.food; /* slow effect last longer */
    }

    if (ob->stats.food >= 25) ob->stats.food = 25;
}

// archetyp default settings : last_heal 25, food 5
void apply_snare(object_t *target, object_t *hitter, int *flags)
{
    archetype_t *at = archetype_global._snare;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_snare(): Couldn't find archetype snare.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);
        // we keep the archetyps default settings
        *flags |= HIT_FLAG_NEEDS_FIX; // order a fix player/monster

        /* NOTE: If the archetype database default for snare is ever set to
         * exactly 100% or higher, the initial hit will still print "snared"
         * instead of "rooted". We intentionally do not check for this edge case
         * here to keep the code fast, clean and linear. 100% initial roots
         * should be handled via PARALYZE or a dedicated ROOT archetype anyway. */

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "You are snared!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s suddenly walks slower!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }

    else
    {
        // no need to order a fix player/monster when we are at maxed snare cap
        if (ob->last_heal < 100)
        {
            ob->last_heal += at->clone.last_heal;
            *flags |= HIT_FLAG_NEEDS_FIX;

            if (ob->last_heal >= 100)
            {
                if (target->type == PLAYER)
                {
                    ndi(NDI_UNIQUE, 0, target, "You are rooted!");
                }

                if (target->map)
                {
                    ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s stops walking!",
                        QUERY_SHORT_NAME(target, NULL));
                }
            }
        }
        ob->stats.food += at->clone.stats.food;
    }

    if (ob->last_heal > 100)  ob->last_heal = 100;
    if (ob->stats.food > 25)  ob->stats.food = 25;
}

// archetyp default settings : food 5
void apply_confuse(object_t *target, object_t *hitter)
{
    archetype_t *at = archetype_global._confusion;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_confuse(): Couldn't find archetype confusion.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "You suddenly feel very confused!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s looks confused!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
        SET_FLAG(target, FLAG_CONFUSED);
    }
    else
    {
        ob->stats.food += at->clone.stats.food;
    }
    if (ob->stats.food >= 25) ob->stats.food = 25;
}

// archetyp default settings : food 5
void apply_blind(object_t *target, object_t *hitter)
{
    archetype_t *at = archetype_global._blindness;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_blind(): Couldn't find archetype blindness.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "You suddenly are blinded!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s looks blinded!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
        SET_FLAG(target, FLAG_BLIND);
    }
    else
    {
        ob->stats.food += at->clone.stats.food; /* slow effect last longer */
    }

    if (ob->stats.food >= 25) ob->stats.food = 25;
}

// archetyp default settings : food 5
void apply_paralyze(object_t *target, object_t *hitter, int *flags)
{
    archetype_t *at = archetype_global._paralyze;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_paralyze(): Couldn't find archetype paralyze.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);
        // we keep the archetyps default settings
        if (ob->stats.food > 25) ob->stats.food = 25;

        *flags |= HIT_FLAG_NEEDS_FIX; // order a fix player/monster

        if (target->type == PLAYER)
        {
            ndi(NDI_UNIQUE, 0, target, "You suddenly feel paralyzed!");
        }

        if (target->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(target), MAP_INFO_NORMAL, NULL, target, "%s suddenly moves slower!",
                QUERY_SHORT_NAME(target, NULL));
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }
}

/* remove paralyze effect and force (if there is one)
 * Note: This is for explicit remove - in time.c the force can
 * auto destruct itself without calling this function. This.
*/
void remove_paralyze(object_t *op)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;

    CLEAR_FLAG(op,FLAG_PARALYZED);

    if (!at)
    {
        at = find_archetype("paralyze");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/remove_paralyze(): Couldn't find archetype paralyze!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
        return;

    SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    remove_ob(tmp);
    CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    ndi(NDI_UNIQUE, 0, op, "You can move again.");

    if (op->map)
    {
        ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s can move again!",
            QUERY_SHORT_NAME(op, NULL));
    }

    FIX_PLAYER(op, "attack - remove paralyze");
}

/**
 * Applies level drain to a target (Player or Monster).
 * Handles level reduction limits (never below Level 1) and sets up temporary
 * decaying force objects for monsters vs. permanent force objects for players.
 *
 * @param target Victim of the level drain.
 * @param levels_to_drain Amount of levels to drain.
 * @param flags Attack flags pointer (sets HIT_FLAG_NEEDS_FIX for deferred recalculation).
 */
void apply_drain(object_t *target, int levels_to_drain, int *flags)
{
    if (target->type != PLAYER && target->type != MONSTER)
        return;

    /* Level 1 targets cannot be drained any further */
    if (target->level <= 1)
        return;

    archetype_t *at = archetype_global._drain;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_drain(): Couldn't find archetype drain.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);

        if (target->type == MONSTER) // make it temporary for mobs
        {
            ob->stats.food = 25; /* Standard cap of 25 ticks */
            ob->speed = 1.0;
            update_ob_speed(ob);
            SET_FLAG(ob, FLAG_IS_USED_UP);
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }
    else if (target->type == MONSTER)
    {
        ob->stats.food = 25; /* Refresh duration */
    }

    /* Ensure we don't drain below level 1 (target->level + ob->level must stay > 1) */
    if (target->level - levels_to_drain < 1)
    {
        ob->level = (target->level - 1);
    }
    else
    {
        ob->level += levels_to_drain;
    }

    /* Messages & Flags */
    if (target->type == PLAYER)
    {
        ndi(NDI_UNIQUE, 0, target, "You feel your life force draining away!");
    }

    if (flags)
    {
        *flags |= HIT_FLAG_NEEDS_FIX;
    }
    else
    {
        FIX_OBJECT(ob, target, "apply_drain");
    }
}

/**
 * Applies or updates stat depletion on a target (Player or Monster).
 *
 * @param target Pointer to the victim object.
 * @param stat_index Stat to drain (0..STAT_NROF-1), or -1 for random stat.
 * @param amount How many points to drain from the stat.
 * @param flags Attack flags (set HIT_FLAG_NEEDS_FIX if stats were lowered).
 */
void apply_depletion(object_t *target, int stat_index, int amount, int *flags)
{
    if (target->type != PLAYER && target->type != MONSTER)
        return;

    if (amount <= 0)
        return;

    archetype_t *at = archetype_global._depletion;
    if (!at)
    {
        LOG(llevBug, "BUG:: %s/apply_depletion(): Couldn't find archetype depletion.\n", __FILE__);
        return;
    }

    object_t *ob = present_arch_in_ob(at, target);
    if (ob == NULL)
    {
        ob = arch_to_object(at);
        SET_FLAG(ob, FLAG_NO_FIX_OBJECT);
        ob = insert_ob_in_ob(ob, target);
        CLEAR_FLAG(ob, FLAG_NO_FIX_OBJECT);

        if (target->type == MONSTER) // make it temporary for mobs
        {
            ob->stats.food = 25; /* Standard cap of 25 ticks */
            ob->speed = 1.0;
            update_ob_speed(ob);
            SET_FLAG(ob, FLAG_IS_USED_UP);
        }

        SET_FLAG(ob, FLAG_APPLIED);
    }
    else if (target->type == MONSTER)
    {
        ob->stats.food = 25; /* Refresh duration */
    }

    /* Apply the stat drain(s) to the depletion force object */
    int i;
    for (i = 0; i < amount; i++)
    {
        int chosen_stat = (stat_index < 0 || stat_index >= STAT_NROF)
                          ? (RANDOM() % STAT_NROF)
                          : stat_index;

        set_stat_value(&ob->stats, chosen_stat, -1);
    }

    if (flags)
    {
        *flags |= HIT_FLAG_NEEDS_FIX;
    }
    else if (target->type == PLAYER)
    {
        /* Fallback if called directly outside of hit/attack pipeline (e.g. potions) */
        FIX_PLAYER(target, "apply_depletion");
    }
}

/* Helper: Inline check for two validated 1x1 parts */
static inline int is_melee_range_part(object_t *hitter_part, object_t *enemy_part)
{
    map_t *hm = hitter_part->map;
    map_t *em = enemy_part->map;

    if (!hm || !em)
    {
        return 0;
    }

    sint16 hx = hitter_part->x;
    sint16 hy = hitter_part->y;
    sint16 ex = enemy_part->x;
    sint16 ey = enemy_part->y;

    /* -------------------------------------------------------------
     * 1. COMMON CASE (~99% of all checks):
     * Both objects are located on the exact same map instance.
     * ------------------------------------------------------------- */
    if (hm == em)
    {
        return (abs(hx - ex) <= 1 && abs(hy - ey) <= 1);
    }

    /* -------------------------------------------------------------
     * 2. MAIN AXES / BORDERS (~95.6% of boundary checks):
     * Check directly connected maps via tiling pointers (W, E, N, S).
     * ------------------------------------------------------------- */

    /* WEST (Attacker on left edge at x = 0) */
    if (hx == 0 && hm->tiling.tile_map[TILING_DIRECTION_WEST] == em)
    {
        if (ex == (sint16)em->width - 1 && abs(hy - ey) <= 1)
            return 1;
    }

    /* NORTH (Attacker on top edge at y = 0) */
    if (hy == 0 && hm->tiling.tile_map[TILING_DIRECTION_NORTH] == em)
    {
        if (ey == (sint16)em->height - 1 && abs(hx - ex) <= 1)
            return 1;
    }

    /* EAST (Attacker on right edge at x = max) */
    if (hx == (sint16)hm->width - 1 && hm->tiling.tile_map[TILING_DIRECTION_EAST] == em)
    {
        if (ex == 0 && abs(hy - ey) <= 1)
            return 1;
    }

    /* SOUTH (Attacker on bottom edge at y = max) */
    if (hy == (sint16)hm->height - 1 && hm->tiling.tile_map[TILING_DIRECTION_SOUTH] == em)
    {
        if (ey == 0 && abs(hx - ex) <= 1)
            return 1;
    }

    /* -------------------------------------------------------------
     * 3. CORNERS / DIAGONALS (~4.4% of boundary checks)
     * Inline checks keep the function zero-cost on missed targets.
     * ------------------------------------------------------------- */

    /* NORTH-WEST (x=0, y=0) */
    if (hx == 0 && hy == 0 && hm->tiling.tile_map[TILING_DIRECTION_NORTHWEST] == em)
    {
        if (ex == (sint16)em->width - 1 && ey == (sint16)em->height - 1)
            return 1;
    }

    /* SOUTH-WEST (x=0, y=max) */
    if (hx == 0 && hy == (sint16)hm->height - 1 && hm->tiling.tile_map[TILING_DIRECTION_SOUTHWEST] == em)
    {
        if (ex == (sint16)em->width - 1 && ey == 0)
            return 1;
    }

    /* NORTH-EAST (x=max, y=0) */
    if (hx == (sint16)hm->width - 1 && hy == 0 && hm->tiling.tile_map[TILING_DIRECTION_NORTHEAST] == em)
    {
        if (ex == 0 && ey == (sint16)em->height - 1)
            return 1;
    }

    /* SOUTH-EAST (x=max, y=max) */
    if (hx == (sint16)hm->width - 1 && hy == (sint16)hm->height - 1 && hm->tiling.tile_map[TILING_DIRECTION_SOUTHEAST] == em)
    {
        if (ex == 0 && ey == 0)
            return 1;
    }

    return 0;
}

/*
 * Checks if a player (1x1) can hit a single- or multi-tile target in melee range.
 * Used by process_players2() for the player autohitter.
 */
int is_melee_range(object_t *hitter, object_t *enemy)
{
    if (!hitter || !enemy)
        return 0;

    /* Always start checking from the head object */
    object_t *head = enemy->head ? enemy->head : enemy;

    /* Iterate through all target body parts (e.g. 4 parts for a 2x2 monster) */
    object_t *part;
    for (part = head; part != NULL; part = part->more)
    {
        if (is_melee_range_part(hitter, part))
        {
            return 1; /* Hit confirmed as soon as any part is within reach */
        }
    }

    return 0;
}
