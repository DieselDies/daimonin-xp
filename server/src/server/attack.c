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
#define HIT_FLAG_PARALYZED_REM 64
#define HIT_FLAG_DMG           128
#define HIT_FLAG_DMG_ACID      256
#define HIT_FLAG_DMG_WMAGIC    512
#define HIT_FLAG_NO_DISPLAY    1024
/* HIT_FLAG_WEAPON      ==    2048 is defined in global.h */

#define ATTACK_HIT_DAMAGE(_op, _anum)       dam=dam*((double)_op->attack[_anum]*(double)0.01);dam>=1.0f?(damage=(int)dam):(damage=1)
#define ATTACK_RESIST_DAMAGE(_op, _anum)    dam=dam*((double)(100-_op->resist[_anum])*(double)0.01)

/* resist use the same names as attacks - they map 1:1 to it */
/* TODO: Re the kill_object() detail (4th column): not all attacks can kill
 * anyway and these needn't be final; I just quicklt worked down the list
 * until I got bored.
 *
 * -- Smacky 20150209 */
attack_name_t attack_name[NROFATTACKS] =
{
    { "IM", "impact", NULL, "beaten to death by" },
    { "SL", "slash", NULL, "sliced 'n' diced by" },
    { "CL", "cleave", NULL, "hacked to pieces by" },
    { "PI", "pierce", NULL, "poked fatally by" },
    { "FI", "fire", NULL, "burned to a crisp by" },
    { "CO", "cold", NULL, "frozen by" },
    { "EL", "electricity", NULL, "electrocuted by" },
    { "PO", "poison", NULL, "poisoned by" },
    { "AC", "acid", NULL, "dissolved by" },
    { "SO", "sonic", NULL, "sonically shattered by" },
    { "CH", "channelling", NULL, "mentally overwhelmed by" },
    { "CR", "corruption", NULL, "spiritually corrupted by" },
    { "PS", "psionic", NULL, "psionically defeated by" },
    { "LI", "light", NULL, NULL },
    { "SH", "shadow", NULL, NULL },
    { "LS", "lifesteal", NULL, "withered by" },
    { "AE", "aether", NULL, NULL },
    { "NE", "nether", NULL, NULL },
    { "CH", "chaos", NULL, NULL },
    { "DE", "death", NULL, NULL },
    { "WM", "weaponmagic", NULL, NULL },
    { "GO", "godpower", NULL, NULL },
    { "DR", "drain", NULL, NULL },
    { "DP", "depletion", NULL, NULL },
    { "CM", "countermagic", NULL, NULL },
    { "CA", "cancellation", NULL, NULL },
    { "CF", "confusion", NULL, NULL },
    { "FE", "fear", NULL, NULL },
    { "SW", "slow", NULL, NULL },
    { "PA", "paralyze", NULL, NULL },
    { "SN", "snare", NULL, NULL },
    { "??", "internal", NULL, NULL },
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

/* some static defines */
static int GetAttackMode(object_t **target, object_t **hitter, attack_envmode_t *env_attack);
static attack_envmode_t  AbortAttack(object_t *target, object_t *hitter, attack_envmode_t env_attack);
static void SendAttackMsg(object_t *op, object_t *hitter, int attacknum, int dam, int damage);
static int  HitPlayerAttacktype(object_t *op, object_t *hitter, int *flags, int damage, uint32 attacknum, int magic);

// validate/adjust attack (check for freed objects, adjust head objects and check if on same tileset)
// return 1 on bug, return 0 on no bug
// return *env_attack ENV_ATTACK_YES or ENV_ATTACK_NO
// ENV_ATTACK_NO is default, where ENV_ATTACK_YES is used in relation attacks out/in envelopes
// only ENV_ATTACK_NO is used by outer function to do more adjusts or process the throwing potion logic
// this need for sure more cleaning
static int GetAttackMode(object_t **target, object_t **hitter, attack_envmode_t *env_attack)
{
    if (OBJECT_FREE(*target) || OBJECT_FREE(*hitter))
    {
        LOG(llevBug, "BUG:: %s/GetAttackMode(): freed object\n", __FILE__);
        return 1;
    }

    // on multitle mobs adjust to the head objects
    if ((*target)->head)
        *target = (*target)->head;
    if ((*hitter)->head)
        *hitter = (*hitter)->head;

    // attack out of an envelope, then return ENV_ATTACK_YES
    // todo do we have still situations where attacker or target is in an envelope?
    if ((*hitter)->env != NULL || (*target)->env != NULL)
    {
        *env_attack = ENV_ATTACK_YES;
        return 0;
    }

    if (QUERY_FLAG(*target, FLAG_REMOVED) ||
        QUERY_FLAG(*hitter, FLAG_REMOVED) ||
        !(*hitter)->map ||
        !on_same_tileset((*hitter)->map, (*target)->map))
    {
        LOG(llevBug, "BUG:: %s/GetAttackMode(): hitter (%s[%d]) with no relation to target (%s[%d])!\n",
            __FILE__, STRING_OBJ_NAME(*hitter), TAG(*hitter),
            STRING_OBJ_NAME(*target), TAG(*target));
        return 1;
    }
    *env_attack = ENV_ATTACK_NO;
    return 0;
}

// todo remove this function
static inline int adj_attackroll(object_t *hitter, object_t *target, int adjust)
{
    return 0;
}

// roll the attack in relation to ac/wc

// players hate fumbling, so implementing a always fumble logic is always a dislike logic for players
// compared to this, we have always hits on ma attacks, if gear sf is under 0
// where priest with some few wisdom points comes fast to an always fumble 1%
// we need an always hit/always fail logic, but I try to adjust the chances in relation to ac/wc
// so players have a way to reduce their fumbles by having high wc

// this function is called 2 times from hit_with_arrow (normal and deflect logic) and one time from do_skill_attack
// there are no traps calling this function, like described inside here
// todo : we have still code for throwing potions in here, we could use this perhaps for exploding ammo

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
    tag_t op_tag = target->count; // todo this is mostly used by older logics in here, do we still need this here
    tag_t hitter_tag = hitter->count; // ..

    attack_envmode_t env_attack;
    if (GetAttackMode(&target, &hitter, &env_attack))
        return 0;

    if (plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, target, hitter, hit_obj, NULL, 0, 0, 0))
        return 0;

    if (!hit_obj)
        hit_obj = hitter;

    if (hitter->type == PLAYER && hit_obj == hitter)
    {
        CONTR(hitter)->anim_flags |= PLAYER_AFLAG_ENEMY; /* do one swing */
    }

    /* don't get in hp recovery mode when something is hitting you */
    if (target->type == PLAYER)
        CONTR(target)->damage_timer = PLAYER_HPGEN_DELAY;

    int dam = hit_obj->stats.dam; // attacker damage
    int wc = hit_obj->stats.wc;  // attacker wc
    int ac = target->stats.ac; // defender ac

    // sleeping target
    if (QUERY_FLAG(target, FLAG_SLEEP))
    {
        CLEAR_FLAG(target, FLAG_SLEEP); // wake up
        ac -= 100;
    }

    /* Missile hits on mobs who are looking the other way are stealth hits and do 1.5x damage. */
    /* TODO: To prevent exploits (A lures the mob so B can follow behind
     * scoring multiple stealth hits) we should only allow a stealth hit when
     * the mob is not alert. */
    /* Done, but the 'new' AI system of ai knowledge and the cf-era ob->enemy
     * are not especially well integrated yet so it may have some problems. */

    if (target->type == MONSTER &&
        !OBJECT_VALID(target->enemy, target->enemy_count) &&
        is_aimed_missile(hit_obj) &&
        MOB_DATA(target) != NULL &&
        !mob_can_see_obj(target, hitter, MOB_DATA(target)->known_mobs))
    {
        ndi(NDI_ORANGE, 0, hitter, "Stealth attack! (increased hit chance)");
        ac -= 100;
    }

    // Adjust special cases. Target is invisible we can't see it? Is levitating?
    // things like blind should not be checked on every hit, this should be done in fix player
    // also excluding ENV_ATTACK_YES/ENV_ATTACK_CHECK looks unclean
    // orginally they used ENV_ATTACK_NO to say, we don't attack out/in an envelope, but this is mutated to an attack/no attack flag in other parts of code
    // this need to get more cleaning here, we have mechanics in here we never trigger atm
    if (env_attack == ENV_ATTACK_NO)
    {
        object_t *attacker = hitter;

        /* aimed missiles use the owning object's sight */
        if (is_aimed_missile(hitter))
        {
            if ((attacker = get_owner(hitter)) == NULL)
                attacker = hitter;
        }
        else if (hitter->type != PLAYER && hitter->type != MONSTER)
        {
            // originaly code returned a dice 0 here, but logic behind could still hit if wc >= ac
            // this looks really messed up for me? I add a loginfo for and stop attack_ob here
            LOG(llevInfo, "Info:: %s/attack_ob(): ENV_ATTACK_NO with hitter is no aimed missile/player/monster: hitter is %s!\n", STRING_OBJ_NAME(hitter));
            return 0;
        }

        // invisible target
        if (IS_NORMAL_INVIS_TO(target, attacker))
        {
            wc -= 100;
        }

        // todo blind should be handled in fix player/monster
        // todo target should be also capped, when blind
        if (QUERY_FLAG(attacker, FLAG_BLIND))
        {
            wc -= 100;
        }

        // todo scared should be handled in fix player/monster
        if (QUERY_FLAG(target, FLAG_SCARED))
        {
            ac -= 50;
        }

        // attack from a different 'altitude'
        if (IS_AIRBORNE(attacker) != IS_AIRBORNE(target))
        {
            wc -= 10;
        }
    }

    // lets try a 50/50 roll when wc and ac is same
    // if wc is that high, that our chance is 100% hitchance, we use the overlap for the critchance

    // on a dice 100 (0-99) when wc and ac are equal we have 50% chance to hit
    // a high roll result is better than a low roll result
    // int result = roll - 50 + target->stats.ac - hit_obj->stats.wc;
    // result 0 is a miss with 0% crit chance and 0% fumble chance

    // wc - ac = 0 (wc == ac) is 50% chance to hit
    // wc - ac < 0 (wc < ac) is < 50%
    // wc - ac > 0 (wc > ac) is > 50%
    // chance = 50% + factor * (wc - ac)
    // I try factor 0.5f, so when wc is 100 above ac we have normal hit chance 100%, when wc is 100 below ac, we have normal hit chance 0%
    // players don't like that, they don't like missing or fumbling to often, I shift this back

    int hit = 0;
    int wc_ac = wc - ac;
    // int chance = 50 + 0.5f * (wc_ac); // wc compared to ac ; -100 = 0% chance, 0 = 50% chance, +100 = 100 chance
    int chance = 100 + wc_ac; // here is old ac/wc check

    int roll = RANDOM_ROLL(0, 100); // dice 100 (0-99), lower the roll, better it is
// #define ATTACK_DEBUG
#ifdef ATTACK_DEBUG
    if (hitter->type == PLAYER)
        ndi(NDI_RED, 0, hitter, "You roll %d chance %d wc %d ac %d", roll, chance, wc, ac);
    if (target->type == PLAYER)
        ndi(NDI_RED, 0, target, "Hitter roll %d chance %d wc %d ac%d", roll, chance, wc, ac);
#endif

    if (roll < chance) // we hit, but ...
    {
        if (roll < 99) // roll 99 is the always 1% miss chance
        {
            int always_miss = 95 - (int)(0.02f * wc_ac);
            // wc_ac -250 is 10% always miss
            // wc_ac -200 is 9% always miss
            // wc_ac -150 is 8% always miss
            // wc_ac -100 is 7% always miss
            // wc_ac  -50 is 6% always miss
            // wc_ac    0 is 5% always miss
            // wc_ac   50 is 4% always miss
            // wc_ac  100 is 3% always miss
            // wc_ac  150 is 2% always miss
            // wc_ac  200 is 1% always miss

            if (always_miss < 99) // no need to check for 99 again
            {
                // cap to max 90% always miss, so really worse fighter can always fail by 10%
                if (always_miss < 90) always_miss = 90;
                if (roll < always_miss) hit = 1; // now we are sure we hit
            }
        }
    }
    else // we miss, but ...
    {
        if (roll < 1) hit = 1; // roll 0 is the always 1% hit chance
        else
        {
            int always_hit = 5 + (int)(0.02f * wc_ac);
            // wc_ac  250 is 10% always hit
            // wc_ac  200 is 9% always hit
            // wc_ac  150 is 8% always hit
            // wc_ac  100 is 7% always hit
            // wc_ac   50 is 6% always hit
            // wc_ac    0 is 5% always hit
            // wc_ac   -50 is 4% always hit
            // wc_ac  -100 is 3% always hit
            // wc_ac  -150 is 2% always hit
            // wc_ac  -200 is 1% always hit
            if (always_hit <= 0) // no need to check for 0 again
            {
                // cap to max 10% always hit, so really good fighter can always hit by 10%
                if (always_hit > 10) always_hit = 10;
                if (roll < always_hit) hit = 1; // we hit
            }
        }
    }

    if (hit)
    {
        if (hit_obj->type == ARROW)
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

        /* we hook thrown potions and stuff in here? we should perhaps move this */
        // todo, is this still triggered somewhere? players can't throw potions
        if (hitter->type == POTION && env_attack == ENV_ATTACK_NO)
        {
            if (hitter->stats.sp != SP_NO_SPELL && spells[hitter->stats.sp].flags & SPELL_DESC_DIRECTION)
                cast_spell(hitter, hitter, hitter->direction, hitter->stats.sp, 1, spellPotion, NULL); /* apply potion ALWAYS fire on the spot the applier stands - good for healing - bad for firestorm */
            decrease_ob_nr(hitter, 1);

            if (!OBJECT_VALID(hitter, hitter_tag) ||
                !OBJECT_VALID(target, op_tag) ||
                AbortAttack(target, hitter, env_attack))
                return 0;
        }

        // we managed to pass the enemy defense
        // now the critchance, it's a pure dexterity test
        // dex 1 is chance 1%, dex 125 is chance 100%
        chance = (int)(0.5f + 0.8f * hitter->stats.Dex);

        if (RANDOM_ROLL(0, 100) < chance)
        {
            // we crit, now the crit damage, also scaling randomly
            // try 20% (old direct hit value) and additionally a roll between dex / 2 and dex * 2
            int df = 20 + RANDOM_ROLL(hitter->stats.Dex / 2, hitter->stats.Dex * 2);
            dam += (int)(0.01f * df);
            if (target->type == PLAYER)
                ndi(NDI_PURPLE, 0, target, "%s Critical Hit! (+%d%% damage)", hitter->name, df);
            if (hitter->type == PLAYER)
                ndi(NDI_ORANGE, 0, hitter, "Critical Hit! (+%d%% damage)", df);
        }
    }
    else // we miss
    {
        int fumble = 0;
        if (hit_obj->type != ARROW) // arrows don't need a fumble logic
        {
            // lets try fumble in relation to dex
            chance = 100 - (int)(0.8f * hitter->stats.Dex);
            if (chance < 1) chance = 1; // at least 1% fumble chance for high dex players
            if (RANDOM_ROLL(0, 100) < chance)
            {
                // we know players don't like missing or long cooldowns
                // try it simple here
                fumble = - 100; // 100% delay (one full weapon swing)

                if (target->type == PLAYER)
                    ndi(NDI_PURPLE, 0, target, "%s fumbles!", hitter->name);
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You fumble!");
            }
            else
            {
                if (target->type == PLAYER)
                    ndi(NDI_PURPLE, 0, target, "%s misses you!", hitter->name);
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You miss %s!", target->name);
            }

            if (hitter->type == PLAYER)
                play_sound_map(MSP_KNOWN(hitter), SOUND_MISS_PLAYER, SOUND_NORMAL);
            else
                play_sound_map(MSP_KNOWN(hitter), SOUND_MISS_MOB, SOUND_NORMAL);
        }
        return fumble; // we miss/fumble
    }

    if (hit_obj->type == PLAYER) // (hitter->type == PLAYER && hit_obj->type != ARROW)
    {
        player_t *pl = CONTR(hit_obj);

        if (pl && pl->selected_weapon)
        {
            int sw_subtype = pl->selected_weapon->subtype;
            if (target->more)
            {
                if (sw_subtype >= WEAP_POLE_IMPACT && sw_subtype <= WEAP_POLE_CLEAVE)
                {
                    dam *= 2; // polearm 100% (double) damage on big enemys (multitile)
                    ndi(NDI_ORANGE, 0, hitter, "Polearm Strike! (+100%% damage)");
                }
            }
            else
            {
                if (sw_subtype >= WEAP_2H_IMPACT && sw_subtype <= WEAP_2H_CLEAVE)
                {
                    dam = (int)(1.5f * dam); // 2H 50% more damage on normal enemys (non multitile)
                    ndi(NDI_ORANGE, 0, hitter, "2Handed Strike! (+50%% damage)");
                }
            }
        }
    }

    if (dam < 1) dam = 1; // do at least 1 damage

    /* the damage is between 70 and 100% of the (adjusted) base damage */
    dam = damage_ob(target, RANDOM_ROLL((int)(0.7f * dam) + 1, dam), hit_obj, env_attack);

    if (!OBJECT_VALID(target, op_tag) ||
        !OBJECT_VALID(hitter, hitter_tag) ||
        AbortAttack(target, hitter, env_attack))
        return 0;

    // I moved the "hitback" behind the hit.

    /* Handle monsters that hit back */
    // todo we should test this
    if (env_attack == ENV_ATTACK_NO &&
        QUERY_FLAG(target, FLAG_HITBACK) &&
        hitter->type == MONSTER)
    {
        if (target->stats.dam > 0)
        {
            damage_ob(hitter, RANDOM_ROLL(1, target->stats.dam), target, env_attack);

            if (!OBJECT_VALID(target, op_tag) ||
                !OBJECT_VALID(hitter, hitter_tag) ||
                AbortAttack(target, hitter, env_attack))
                return 0;
        }
    }

    return dam;
}

/* damage_ob() (old: hit_player()) is called to generate damage - its the main hit function
 * when a monster, player or other "attackable" object is really damaged in terms of hp. */

// env_attack = ENV_ATTACK_CHECK (-1) is calling GetAttackMode() internal
// where ENV_ATTACK_YES and ENV_ATTACK_NO are ignored here
// this means the call to GetAttackMode() must be done before extern or GetAttackMode() is not needed in some situations?
// we have also redundant checks for heads here and in GetAttackMode()
int damage_ob(object_t *op, int dam, object_t *hitter, attack_envmode_t env_attack)
{
    object_t *hit_obj, *target_obj, *aggro_obj, *dmg_obj = NULL;
    int     maxdam = 0, flags = 0;
    int     attacknum, hit_level;
    tag_t   op_tag, hitter_tag;
    int     rtn_kill = 0;

    if (QUERY_FLAG(op, FLAG_SPAWN_IMMUNE))
    {
        if (hitter->type == PLAYER)
        {
            ndi(NDI_RED, 0, hitter, "%s is spawn immune.", op->name);
        }
        else
        {
            object_t *owner = get_owner(hitter);
            if (owner && owner->type == PLAYER)
            {
              ndi(NDI_RED, 0, owner, "%s is spawn immune.", op->name);
            }
        }
        return 0;
    }

    /* if our target is invulnerable, spawn immune or is an SA, we can't hurt him. */
    if (QUERY_FLAG(op, FLAG_INVULNERABLE) ||
        (GET_GMASTER_MODE(op) & GMASTER_MODE_SA))
    {
        if (hitter->type == PLAYER)
        {
            ndi(NDI_RED, 0, hitter, "Whatever you try, you can't hurt %s", op->name);
        }
        else
        {
            object_t *owner = get_owner(hitter);
            if (owner && owner->type == PLAYER)
            {
              ndi(NDI_RED, 0, owner, "Whatever you try, you can't hurt %s", op->name);
            }
        }
        return 0;
    }

    if (hitter->head)
        hitter = hitter->head;
    if (op->head)
        op = op->head;

    /* now we are nasty: we add some "level boni" - in small words: If a high level
     * object hits a lower level object it becomes a level boni depending on the
     * level difference!
     * This will make out of level range fight ALOT harder.
     */

    /* TODO:i must fix here a bit for scrolls, rods, wands and other fix level stuff! */
    /* the trick: we get for the TARGET the real level - even for player.
     * but for hitter, we always use the TYPE_SKILL LEVEL if player!
     */
    if (!(hit_obj = get_owner(hitter)))
        hit_obj = hitter;
    if (!(target_obj = get_owner(op)))
        target_obj = op;

    if (hit_obj->type == PLAYER)
        hit_level = SK_level(hit_obj); /* get from hitter object the right skill level! */
    else
        hit_level = hitter->level;

    if (hit_level == 0 ||
        target_obj->level == 0) /* very useful sanity check! */
    {
        object_t *hown = get_owner(hitter),
               *town = get_owner(target_obj);

        LOG(llevDebug, "DEBUG:: %s/damage_ob(): hit or target object level == 0 (h:%s[%d] o:%s[%d] l->%d, t:%s[%d] o:%s[%d] l->%d)!\n",
            __FILE__, STRING_OBJ_NAME(hitter), TAG(hitter),
            STRING_OBJ_NAME(hown), TAG(hown), hit_level,
            STRING_OBJ_NAME(target_obj), TAG(target_obj),
            STRING_OBJ_NAME(town), TAG(town), target_obj->level);
    }

    /* New (but still very basic) code for avoiding mobs (and players) on
     * the same side to damage each other. */
    if (get_friendship(hit_obj, target_obj) >= FRIENDSHIP_HELP)
    {
        LOG(llevDebug, "DEBUG:: %s/damage_ob(): friendly hit (%s[%d] => %s[%d] / %s[%d] => %s[%d]) ignored\n",
            __FILE__, STRING_OBJ_NAME(hitter), TAG(hitter),
            STRING_OBJ_NAME(op), TAG(op), STRING_OBJ_NAME(hit_obj),
            TAG(hit_obj), STRING_OBJ_NAME(target_obj), TAG(target_obj));
        return 0;
    }

    if (hit_level > target_obj->level && hit_obj->type == MONSTER) /* i turned it now off for players! */
    {
        dam += (int) ((float) (dam / 2) * ((float) (hit_level - target_obj->level)
                           / (target_obj->level > 25 ? 25.0f : (float) target_obj->level)));
        /*LOG(llevDebug,"DMG-ADD: hl:%d tl_%d -> d:%d \n", hit_level,target_obj->level, dam);*/
    }
    /* something hit player - can be disease or poison too - breaks resting or eating force! */
    if (op->type == PLAYER && CONTR(op)->rest_mode)
        CONTR(op)->rest_mode = 0;

    /* Check for pvp! Only when at THIS moment both possible player are in pvp area - then we do damage.
     * This avoid this kind of heros, standing on pvp border, firing in and running back to save.
     * on the other side, running in safe areas will help you when hunted - and thats always a great fun.
     */
    if (hit_obj->type == PLAYER &&
        hit_obj->map &&
        target_obj->type == PLAYER &&
        target_obj->map)
    {
        if (!(MSP_KNOWN(hit_obj)->flags & MSP_FLAG_PVP) ||
            !(MSP_KNOWN(target_obj)->flags & MSP_FLAG_PVP))
        {
            return 0;
        }
    }

    /* this checks objects are valid, on same map and set them to head when needed! */
    /* also, simple_attack is set to 1, when one of the parts hav ->env != null
     * atm, this value is only used in the door attack */
    if (env_attack == ENV_ATTACK_CHECK)
    {
        if (GetAttackMode(&op, &hitter, &env_attack))
            return 0;
    }

    op_tag = op->count;
    hitter_tag = hitter->count;

    /* A last safery check - this happened in the past sometimes */
    if (op->stats.hp <= 0)
    {
        LOG(llevDebug, "DEBUG:: %s/damage_ob(): victim (%s[%d])) already dead!\n",
            __FILE__, STRING_OBJ_NAME(op), TAG(op));
        return 0;
    }

    /* Now - we really hit. Perhaps we do no damage - but our weapons/spell or
     * whatever hits the target. And our target will find that perhaps not so
     * funny... Lets check the aggro/damage marker.
     */

    /* first, we check we have a dmg object.
     * Only a few kind of damage dealing objects need it.
     * AoE spells are one of it.
     */
    if (QUERY_FLAG(hitter, FLAG_USE_DMG_INFO) )
    {
        dmg_obj = aggro_get_damage(op, hitter);
        /* be sure we do damage only all hitter->last_heal ticks */
        if (dmg_obj)
        {
            if (dmg_obj->damage_round_tag + hitter->last_heal >= pticks)
                return 0;
            dmg_obj->damage_round_tag = pticks;
        }
        else
            dmg_obj = aggro_insert_damage(op, hitter);
    }

    flags = 0; /* important flags to track actions BETWEEN single effect hits of ONE attack */

    /* Go through and hit the player with each attacktype, one by one.
    * HitPlayerAttacktype only figures out the damage, doesn't inflict
    * it.  It will do the appropriate action for attacktypes with
    * effects (slow, paralization, etc.
    */
    for (attacknum = 0; attacknum < NROFATTACKS; attacknum++)
    {
        if (hitter->attack[attacknum])
        {
            if (attacknum > 0)
            {
                flags &= ~HIT_FLAG_NO_DISPLAY;
            }
            maxdam += HitPlayerAttacktype(op, hitter, &flags, dam, attacknum, 0);
        }
    }

    /* don't get in hp recovery mode when something is hitting you */
    if (op->type == PLAYER)
        CONTR(op)->damage_timer = PLAYER_HPGEN_DELAY;

    /* attack is done - lets check we have possible item dmg */
    if (flags & HIT_FLAG_DMG)
    {
        int num = 1, chance = 2; /* base dmg chance for an dmg hit = 2% - for one item */

        if (op->type == PLAYER)
        {
            /* evil: bad dmg effects are stacking */
            if (flags & HIT_FLAG_DMG_ACID)
            {
                num +=2; /* base chance for dmg = 3 items */
                chance +=4; /* increase dmg chance by +4% */
            }
            if (flags & HIT_FLAG_DMG_WMAGIC)
            {
                num +=1; /* base chance for dmg = 2 items */
                chance +=8; /* increase dmg chance by 8%  */
            }
            flags &= (MATERIAL_BASE_PHYSICAL|MATERIAL_BASE_ELEMENTAL|MATERIAL_BASE_MAGICAL|MATERIAL_BASE_SPHERICAL|MATERIAL_BASE_SPECIAL);
            material_attack_damage(op, num, chance, flags);
        }

        /* now lets check our attacker is a player - if so, give weapon an extra chance of being damaged */
        if (hitter->type == PLAYER)
        {
            flags = (MATERIAL_BASE_PHYSICAL|MATERIAL_BASE_ELEMENTAL|MATERIAL_BASE_MAGICAL|MATERIAL_BASE_SPHERICAL|MATERIAL_BASE_SPECIAL|HIT_FLAG_WEAPON);
            material_attack_damage(hitter, num, chance/2, flags);
        }
    }

    /* we insert the aggro data in the mob, and report to the AI system */
    SET_FLAG(op, FLAG_NO_FIX_PLAYER);
    SET_FLAG(hitter, FLAG_NO_FIX_PLAYER);
    aggro_obj = aggro_update_info(op, hitter, hit_obj, maxdam < op->stats.hp ? maxdam : op->stats.hp);
    CLEAR_FLAG(hitter, FLAG_NO_FIX_PLAYER);
    CLEAR_FLAG(op, FLAG_NO_FIX_PLAYER);

    /* this is needed to send the hit number animations to the clients */
    if (op->damage_round_tag != pticks && !(flags & HIT_FLAG_NO_DISPLAY))
    {
        op->last_damage = 0;
        op->damage_round_tag = pticks;
    }
    op->last_damage += maxdam;

    /*LOG(llevNoLog,"DMG: %d\n", maxdam);*/
    op->stats.hp -= maxdam; /* thats the damage the target got */

    /* lets kill, kill, kill... */
    if (op->stats.hp <= 0)
    {
        /* TODO: This is just a quick and ugly hack to make kill messages
         * semi-random for entertainment. I'll tidy and rewrite this whole
         * function one day so the message reflects the attack that actually
         * caused death.
         *
         * -- Smacky 20150209 */
        const char *headline = NULL,
                   *detail = NULL;

        if (hitter->type == ARROW)
        {
            if (!RANDOM_ROLL(0, 9))
            {
                detail = "struck down by";
            }
        }
        else
        {
            sint8  i;

            for (i = 0; i < NROFATTACKS; i++)
            {
                uint8 v = hitter->attack[i];

                if (v &&
                    !RANDOM_ROLL(0, 9))
                {
                    headline = attack_name[i].kill_headline;
                    detail = attack_name[i].kill_detail;
                    break;
                }
            }
        }

        // kill_object (kill player) teleports players to their home spots, so remember this map spot first
        msp_t *msp = NULL;
        if (op->map)
            msp = MSP_KNOWN(op);

        if (kill_object(op, hitter, headline, detail) == NULL) // kill_object returns NULL when killed something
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
                if (op->damage_round_tag == pticks) // damage is done this server tick? do we really need this extra check here?
                {
                    // show damage on the spot where the kill was and play the sound there
                    msp->last_damage = op->last_damage; // damage
                    msp->round_tag = pticks; // and ptick stamp
                    play_sound_map(msp, SOUND_PLAYER_KILLS, SOUND_NORMAL);
                }
            }

            return maxdam;
        }
    }
    /* Eneq(@csd.uu.se): Check to see if monster runs away. */
    /* TODO: gecko: this should go into a behaviour... */
    else if (op->type == MONSTER && op->run_away &&
             op->stats.hp < (signed short)(0.01f * op->run_away * op->stats.maxhp))
    {
        SET_FLAG(op, FLAG_RUN_AWAY);
    }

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
    else if (!OBJECT_FREE(op) && QUERY_FLAG(op, FLAG_SPLITTING))
    {
        /* TODO: this might need some updating for the new AI system
         * gecko 2006-05-01 */
        int     i;
        int     friendly        = QUERY_FLAG(op, FLAG_FRIENDLY);
        int     unaggressive    = QUERY_FLAG(op, FLAG_UNAGGRESSIVE);
        object_t *owner           = get_owner(op);

        if (!op->other_arch)
        {
            LOG(llevBug, "BUG:: %s/damage_ob(): %s[%d] attempted split without other_arch!\n",
                __FILE__, STRING_OBJ_NAME(op), TAG(op));
            return maxdam;
        }

        remove_ob(op);
        if (move_check_off(op, NULL, MOVE_FLAG_VANISHED) == MOVE_RETURN_SUCCESS)
        {
            msp_t *msp = MSP_KNOWN(op);

            for (i = 0; i < NROFNEWOBJS(op); i++)
            {
                /* This doesn't handle op->more yet */
                object_t *tmp = arch_to_object(op->other_arch);
                sint8   j;

                tmp->stats.hp = op->stats.hp;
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
                    tmp->x = op->x + OVERLAY_X(j);
                    tmp->y = op->y + OVERLAY_Y(j);
                    (void)insert_ob_in_map(tmp, op->map, NULL, 0);
                }
            }
        }
    }
    return maxdam;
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
 * returns true it escapes damage. */
sint32 hit_map(object_t *hitter, msp_t *msp)
{
    tag_t     hitter_tag;
    object_t *owner,
             *this,
             *next;
    sint32    r = 0;
    sint16    tmp_dam = 0;
    sint8     deflection = 0;

    if (!msp->first)
    {
        return 0; // nothing here
    }

    hitter_tag = hitter->count;

    if (!(owner = get_owner(hitter)))
    {
        owner = hitter;
    }

    FOREACH_OBJECT_IN_MSP(this, msp, next)
    {
        if (this->head)
        {
            this = this->head;
        }

        tag_t this_tag = this->count;

        if (this == hitter ||                                 // don't hurt self
            get_friendship(owner, this) >= FRIENDSHIP_HELP || // friends don't hurt friends
            (this->type != PLAYER &&
             this->type != MONSTER))                                   // can only hit live objects (for now)
        {
            continue;
        }

        if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, this, hitter, hitter, NULL, 0, 0, 0))
        {
            /* If hitter is no longer valid, that's an end to the function. */
            if (!OBJECT_VALID(hitter, hitter_tag))
            {
                break;
            }

            /* As long as this is still valid, damage it. */
            if (OBJECT_VALID(this, this_tag))
            {
                if (hitter->type == LIGHTNING && this->deflect_castable)
                {
                    deflection = MAX(deflection, this->deflect_castable);
                    tmp_dam = (int)((float)hitter->stats.dam * (1.0f - ((float)this->deflect_castable / 100.0f)));
                    damage_ob(this, tmp_dam, hitter, ENV_ATTACK_CHECK);
                }
                else
                {
                    damage_ob(this, hitter->stats.dam, hitter, ENV_ATTACK_CHECK);
                }

                r++;
            }

            /* If hitter is no longer valid, that's an end to the function. */
            if (!OBJECT_VALID(hitter, hitter_tag))
            {
                break;
            }
        }
    }

    if (deflection)
    {
        hitter->stats.dam = (int)((float)hitter->stats.dam * ((float)deflection / 100.0f));

        if (RANDOM() % 2)
        {
            OBJECT_TURN(hitter, absdir(hitter->direction + RANDOM_ROLL(1, 3)));
        }
        else
        {
            OBJECT_TURN(hitter, absdir(hitter->direction + RANDOM_ROLL(5, 7)));
        }
    }

    return r;
}

/* we need this called spread in the function before because sometimes we want drop
* a message BEFORE we tell the damage and sometimes we want a message after it.
*/
static inline void send_resist_msg(object_t *op, object_t *hitter, int attacknum)
{
    if (op->type == PLAYER)
    {
        ndi(NDI_GREY, 0, op, "You resist the %s attack!", attack_name[attacknum].name);
    }
    /* i love C... ;) */
    if (hitter->type == PLAYER || ((hitter = get_owner(hitter)) && hitter->type == PLAYER))
    {
        ndi(NDI_GREY, 0, hitter, "%s resists the %s attack!", op->name, attack_name[attacknum].name);
    }
}

/* This returns the amount of damage hitter does to op with the
 * appropriate attacktype.  Only 1 attacktype should be set at a time.
 * This doesn't damage the player, but returns how much it should
 * take.  However, it will do other effects (paralyzation, slow, etc.)
 * Note - changed for PR code - we now pass the attack number and not
 * the attacktype.  Makes it easier for the PR code.  */
static int HitPlayerAttacktype(object_t *op, object_t *hitter, int *flags, int damage, uint32 attacknum, int magic)
{
    double dam = (double) damage;
    int    doesnt_slay = 1;
    uint8  chance;

    /* just a sanity check */
    if (dam < 0)
    {
        LOG(llevBug, "BUG:: %s/HitPlayerAttacktype(): called with negative damage: %d from object %s[%d]!\n",
            __FILE__, (int)dam, STRING_OBJ_NAME(op), TAG(op));
        return 0;
    }

    /* any damage or "touch" will break the paralyze - except the effect was done in the same loop */
    if( !(*flags&HIT_FLAG_PARALYZED_ADD) && attacknum != ATNR_PARALYZE && QUERY_FLAG(op,FLAG_PARALYZED))
    {
        *flags |=HIT_FLAG_PARALYZED_REM; /* so we can track stacked hits */
        remove_paralyze(op);
    }

    if (hitter->slaying)
    {
        if (((op->race != NULL) && strstr(hitter->slaying, op->race))
         || (op->arch && (op->arch->name != NULL) && strstr(op->arch->name, hitter->slaying)))
        {
            doesnt_slay = 0;
            if (QUERY_FLAG(hitter, FLAG_IS_ASSASSINATION))
                damage = (int) ((double) damage * 2.25);
            else
                damage = (int) ((double) damage * 1.75);
            dam = (double) damage;
        }
    }

    /* AT_INTERNAL is supposed to do exactly dam.  Put a case here so
     * people can't mess with that or it otherwise get confused.  */
    /* I extended this  function - it now maps the special damage to the
     * depending on the attacking object. For example we fake a poison attack
     * from a poison object - we need to handle this here because we don't want
     * repoison the target every time recursive.
     */
    if (attacknum == ATNR_INTERNAL)
    {
        /* adjust damage */
        dam = dam * ((double) hitter->attack[ATNR_INTERNAL] / 100.0);

        /* handle special object attacks */
        if (hitter->type == FORCE &&
            hitter->subtype == SUBTYPE_FORCE_POISON) /* we have a poison force object (thats the poison we had inserted) */
        {
            attacknum = ATNR_POISON; /* map to poison... */
            if (op->resist[attacknum] == 100)
            {
                dam = 0;
                SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
                return (int) dam;
            }

            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum); /* reduce to % resistance */
        }
        else
        {
            *flags |= HIT_FLAG_NO_DISPLAY;
        }

        if (damage && dam < 1.0)
            dam = 1.0;

        return (int) dam;
    }

    /* quick check for immunity - if so, we skip here.
        * our formula is (100-resist)/100 - so test for 100 = zero division
     */
    if (op->resist[attacknum] == 100)
    {
        switch (attacknum)
        {
            case ATNR_IMPACT:
            case ATNR_SLASH:
            case ATNR_CLEAVE:
            case ATNR_PIERCE:
                *flags |=HIT_FLAG_DMG|MATERIAL_BASE_PHYSICAL; /* we are maybe immun - but some items not */
                /* be sure we remove paralyze when we do a "immun paralyze hit" */
                if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED))
                    remove_paralyze(op);
                break;

            case ATNR_COLD:
            case ATNR_FIRE:
            case ATNR_ELECTRICITY:
            case ATNR_POISON:
            case ATNR_ACID:
            case ATNR_SONIC:
                *flags |=HIT_FLAG_DMG|MATERIAL_BASE_ELEMENTAL; /* we are maybe immun - but some items not */
                /* be sure we remove paralyze when we do a "immun paralyze hit" */
                if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED))
                    remove_paralyze(op);
                break;

            case ATNR_CHANNELLING:
            case ATNR_CORRUPTION:
            case ATNR_LIGHT:
            case ATNR_SHADOW:
            case ATNR_PSIONIC:
            case ATNR_LIFESTEAL:
                *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL; /* we are maybe immun - but some items not */
                /* be sure we remove paralyze when we do a "immun paralyze hit" */
                if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED))
                    remove_paralyze(op);
                break;

            case ATNR_DEATH:
            case ATNR_CHAOS:
            case ATNR_AETHER:
            case ATNR_NETHER:
                *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPHERICAL; /* we are maybe immun - but some items not */
                /* be sure we remove paralyze when we do a "immun paralyze hit" */
                if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED))
                    remove_paralyze(op);
                break;

            case ATNR_WEAPONMAGIC:
            case ATNR_GODPOWER:
                *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPECIAL; /* we are maybe immun - but some items not */
                /* be sure we remove paralyze when we do a "immun paralyze hit" */
                if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED))
                    remove_paralyze(op);
            break;
        }
        send_resist_msg(op, hitter, attacknum);
        return 0;
    }

    chance = MAX(0, hitter->attack[attacknum] - op->resist[attacknum]);

    switch (attacknum)
    {
        case ATNR_IMPACT:
            check_physically_infect(op, hitter); /* quick check for disease! */
        // fall through
        /* these are "pure" damage attacks */
        case ATNR_SLASH:
        case ATNR_CLEAVE:
        case ATNR_PIERCE:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_PHYSICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            break;

        case ATNR_COLD:
        case ATNR_FIRE:
        case ATNR_ELECTRICITY:
        case ATNR_SONIC:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_ELEMENTAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            break;

        case ATNR_CHANNELLING:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            dam = hitter->stats.sp; // use mana to directly damage
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */

            // channel attack costs mana
            hitter->stats.sp -= (dam >= 1.0 ? (int) dam : 1);
            if (hitter->stats.sp < 0)  hitter->stats.sp = 0;

            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            break;

        case ATNR_WEAPONMAGIC:
            *flags |=(HIT_FLAG_DMG|HIT_FLAG_DMG_WMAGIC|MATERIAL_BASE_SPECIAL);
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            break;

        case ATNR_POISON:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_ELEMENTAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            if (dam)
                poison_player(op, hitter, (float) dam);
            break;

        case ATNR_ACID: /* do greater equipment damage */
            *flags |=(HIT_FLAG_DMG|HIT_FLAG_DMG_ACID|MATERIAL_BASE_ELEMENTAL);
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /*
            if (RANDOM_ROLL(0, (int)dam + 4) > RANDOM_ROLL(0, 39) + 2 * tmp->magic)
            {
                if (op->type == PLAYER)
                {
                    ndi(NDI_UNIQUE | NDI_RED, 0, op, "%s's acid corrodes %s!",
                        QUERY_SHORT_NAME(hitter, NULL),
                        QUERY_SHORT_NAME(tmp, op));
                }

                flag = 1;
                tmp->magic--;
                esrv_send_item(tmp);
            }
            */
            break;

        case ATNR_CORRUPTION:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            leech_hind(hitter, op, attacknum, (int)dam, damage, chance);
            dam = 0.0; // don't do actual (hp) damage
            break;

        case ATNR_LIGHT: /* has a chance to blind the target */
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add blinding effect */
            break;

        case ATNR_SHADOW:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            break;

        case ATNR_PSIONIC:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            leech_hind(hitter, op, attacknum, (int)dam, damage, chance);
            dam = 0.0; // don't do actual (hp) damage
            break;

        case ATNR_LIFESTEAL:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_MAGICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            leech_hind(hitter, op, attacknum, (int)dam, damage, chance);
            dam = 0.0; // don't do actual (hp) damage
            break;

        case ATNR_DEATH:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPHERICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add special effects */
            break;
        case ATNR_CHAOS:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPHERICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add special effects */
            break;
        case ATNR_AETHER:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPHERICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add special effects */
            break;
        case ATNR_NETHER:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPHERICAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add special effects */
            break;
        case ATNR_GODPOWER:
            *flags |=HIT_FLAG_DMG|MATERIAL_BASE_SPECIAL;
            ATTACK_HIT_DAMAGE(hitter, attacknum);       /* get % of dam from this attack form */
            if (op->resist[attacknum])
                ATTACK_RESIST_DAMAGE(op, attacknum);    /* reduce to % resistance */
            if (damage && dam < 1.0)
                dam = 1.0;
            SendAttackMsg(op, hitter, attacknum, (int) dam, damage);
            /* TODO: add special effects */
            break;

        /* all the following attacks does no damage but effects */
        case ATNR_DRAIN:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You drain %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s drains you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists the drain!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                    drain_level(op, 1, op->type == PLAYER?0:1, 85+(RANDOM()%70));
            }
            break;

        case ATNR_DEPLETION:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You deplete %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s depletes you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists depletion!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                    drain_stat(op);
            }
            break;
        case ATNR_CONFUSION:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You confuse %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s confuses you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resist!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resists confusion!");
                }
                else /* effect has hit! */
                    confuse_player(op, hitter, 160);
            }
            break;
        case ATNR_SLOW:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You slow %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s slows you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resist the slow effect!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                    slow_player(op,hitter, 5);
            }
            break;
        case ATNR_FEAR:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You scared %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s scares you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists fear!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                    fear_player(op,hitter, 5);
            }
            break;
        case ATNR_SNARE:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You snared %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s snares you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists the snare!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                    snare_player(op,hitter, 5);
            }
            break;

        case ATNR_PARALYZE:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You paralyzed %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s paralyzes you!", hitter->name);

                /* give the target the chance to resist */
                if(op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists the paralyzation effect!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");

                    if(!(*flags&HIT_FLAG_PARALYZED_ADD) && QUERY_FLAG(op,FLAG_PARALYZED)) /* well, shit happens */
                        remove_paralyze(op);
                }
                else /* effect has hit! */
                {
                    /* to avoid stacking paralyze effects, we can use here the flags settings */
                    paralyze_player(op,hitter, 5);
                    *flags |=HIT_FLAG_PARALYZED_ADD; /* so we can track stacked hits */

                }
            }
            break;
        case ATNR_COUNTERMAGIC:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You use countermagic on %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s uses countermagic on you!", hitter->name);

                /* give the target the chance to resist */
                if(1 && op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resists the countermagic!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                {
                    /* not implemented ATM */
                }
            }
            break;
        case ATNR_CANCELLATION:
            dam = 0.0;
            if(hitter->attack[attacknum] > (RANDOM()%100)) /* we hit with effect? */
            {
                if (hitter->type == PLAYER)
                    ndi(NDI_ORANGE, 0, hitter, "You cancellate %s!", op->name);
                if (op->type == PLAYER)
                    ndi(NDI_PURPLE, 0, op, "%s cancellates you!", hitter->name);

                /* give the target the chance to resist */
                if(1 && op->resist[attacknum] > (RANDOM()%100)) /* resisted? */
                {
                    if (hitter->type == PLAYER)
                        ndi(NDI_YELLOW, 0, hitter, "%s resist the cancellation!", op->name);
                    if (op->type == PLAYER)
                        ndi(NDI_YELLOW, 0, op, "You resist!");
                }
                else /* effect has hit! */
                {
                    /* not implemented ATM */
                }
            }
            break;
        default:
            LOG(llevBug,"BUG:: %s/HitPlayerAttacktype(): Unknown attack: %d on %s[%d]!\n",
                __FILE__, attacknum, STRING_OBJ_NAME(hitter), TAG(hitter));
          break;
    }

    return (int) dam;
}

/* we need this called spread in the function before because sometimes we want drop
 * a message BEFORE we tell the damage and sometimes we want a message after it.
 */
static void SendAttackMsg(object_t *op, object_t *hitter, int attacknum, int dam,
                          int damage)
{
    /* TODO: This is a bit hacky because we need to maintain compatibility with
     * the entire 0.10 series. In 0.11.0 we will just send a small sockbuf of
     * critical numbers and name strings; the client can then produce a full
     * message from that. */
    /* The basic of this is to communicate the attack to 0.10.6 clients. */
    if (op->type == PLAYER)
    {
        ndi(NDI_PURPLE, 0, op, "%s hits you for %d (%+d) damage with %s.",
                      hitter->name, (int)dam, ((int)dam) - damage,
                      attack_name[attacknum].name);
    }

    if (hitter->type == PLAYER ||
        ((hitter = get_owner(hitter)) &&
        hitter->type == PLAYER))
    {
        ndi(NDI_ORANGE, 0, hitter, "You hit %s for %d (%+d) damage with %s.",
                      op->name, (int)dam, ((int)dam) - damage,
                      attack_name[attacknum].name);
    }
}

/* Check if target and hitter are still in a relation similar to the one
 * determined by GetAttackMode(). */
static attack_envmode_t AbortAttack(object_t *target, object_t *hitter, attack_envmode_t env_attack)
{
    if (QUERY_FLAG(target, FLAG_REMOVED) ||
        QUERY_FLAG(hitter, FLAG_REMOVED) ||
        !(hitter->env == target &&
          target->env == hitter &&
          hitter->map &&
          on_same_tileset(hitter->map, target->map)))
    {
        // we use ENV_ATTACK_YES here as error code, where it is used in GetAttackMode() for attacks out/in envs
        // something is for sure wrong here
        return ENV_ATTACK_YES;
    }

    return env_attack != ENV_ATTACK_NO;
    // great we have
    // ENV_ATTACK_CHECK = -1
    // ENV_ATTACK_YES = 0
    // ENV_ATTACK_NO = 1
    // so all this nonsense above to return 0 for ENV_ATTACK_YES (in sanity check)
    // return 1(true) for ENV_ATTACK_YES, ENV_ATTACK_CHECK
    // return 0(false) for ENV_ATTACK_NO
    // todo this mess need to be cleaned, this can't be correct
}

/* hit_with_arrow() disassembles the missile, attacks the victim and
 * reassembles the missile.
 *
 * It returns a pointer to the reassembled missile, or NULL if the missile
 * isn't available anymore.
 */
/* A new logic for missiles in B4 and beyond.
 * Instead of disassembles a payload missile, attack and reassembles
 * we have now 2 classes of missiles: "native" missiles like arrow
 * objects or payload objects... for example a chair throwing around.
 * In that case we don't disassemble the item anymore now, because
 * the "missile" object is the THROW_OBJ itself and not their payload.
 * we just send the missile object to attack and all and if needed
 * we call stop_missile() which will handle all the stuff like disassemble
 * and putting arrows and map and all.
 */
object_t * hit_with_arrow(object_t *op, object_t *victim)
{
    object_t *owner;
    int     hit_something   = 0;
    tag_t   owner_tag;

    owner = op->owner;
    owner_tag = op->owner_count;

    if (!plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_ATTACK, victim, owner, op, NULL, 0, 0, 0))
    {
        sint16 tmp_dam = op->stats.dam;

        // todo fix deflect on multitiles that they can't hit themselves again
        if (victim->deflect_missile)
        {
            op->stats.dam = (sint16)((float)op->stats.dam * (1.0f - ((float)victim->deflect_missile / 100.0f)));
            attack_ob(victim, owner, op);
            op->stats.dam = tmp_dam - op->stats.dam;

            if (RANDOM() % 2)
            {
                op->direction = absdir(op->direction + RANDOM_ROLL(1, 3));
            }
            else
            {
                op->direction = absdir(op->direction + RANDOM_ROLL(5, 7));
            }

            if (GET_ANIM_ID(op))
            {
                SET_ANIMATION(op, (NUM_ANIMATIONS(op) / NUM_FACINGS(op)) * op->direction);
            }
        }
        else
        {
            if (attack_ob(victim, owner, op) > 0)
                hit_something = 1;
        }
    }

    /* hopefully the walk_off event was triggered somewhere there */
    if (!OBJECT_VALID(owner, owner_tag) || owner->env != NULL)
        return NULL;

    /* Missile hit victim */
    if (hit_something)
    {
        if (op->last_eat > 0 && !victim->more) // pierce ammo and not a big mob (multitile) ?
        {
            op->last_eat--; // decrease pierce count
        }
        else
        {
            plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, op, victim, NULL, NULL, 0, 0, 0);

            stop_missile(op);
            return NULL;
        }
    }
    else
    {
        // when missed a mob, stop the arrow
        plugin_trigger_object_event(PLUGIN_EVENT_OBJECT_STOP, op, victim, NULL, NULL, 0, 0, 0);

        stop_missile(op);
        return NULL;
    }

    return op;
}

void poison_player(object_t *op, object_t *hitter, float dam)
{

/* TODO: i have not the time now - but later we should do this: a marker value
 * in the poison force flags kind of poison - food/poison force or weapon/spell
 * poison. Weapon/spell force will block now poisoning, but will not be blocked
 * by food/poison forces - and food/poison forces can stack. MT-2003
 * NOTE: only poison now insert a poison force - food&drink insert different forces.
 * For Poison objects, we use simply the base dam * level
 *
 * _people_: I changed it so that poison foods use the same object as a poison attack.
 *           Poison object stats are still handled the same way, though.
 */

    archetype_t  *at  = find_archetype("poisoning");
    object_t     *tmp = present_arch_in_ob(at, op);

    /* this is to avoid stacking poison forces... Like we get hit 10 times
     * by a spell and sword and get 10 poison force in us
     * The bad point is, that we can cheat here... Lets say we poison us self
     * with a mild food poison and then we battle the god of poison - he can't
     * hurt us with poison until the food poison wears out
     */

    /* we only poison players and mobs! */
    if (op->type != PLAYER && op->type != MONSTER)
        return;

    if (tmp == NULL || hitter->type == POISON)
    {
        if ((tmp = arch_to_object(at)) == NULL)
        {
            LOG(llevBug, "BUG:: %s/poison_player(): Failed to clone arch poisoning.\n",
                __FILE__);
            return;
        }
        else
        {
            if (hitter->type == POISON)
            {
                dam /= 2.0f;
                tmp->stats.dam = (int) (((dam + RANDOM() % ((int) dam + 1)) * LEVEL_DAMAGE(hitter->level)) * 0.9f);
                if (tmp->stats.dam > op->stats.maxhp / 3)
                    tmp->stats.dam = op->stats.maxhp / 3;
                if (tmp->stats.dam < 1)
                    tmp->stats.dam = 1;
            }
            else /* spell or weapon will be handled different! */
            {
                dam /= 2.0f;
                tmp->stats.dam = (int) ((int) dam + RANDOM() % (int) (dam + 1));
                if (tmp->stats.dam > op->stats.maxhp / 3)
                    tmp->stats.dam = op->stats.maxhp / 3;
                if (tmp->stats.dam < 1)
                    tmp->stats.dam = 1;
            }

            tmp->level = hitter->level;
            copy_owner(tmp, hitter);   /*  so we get credit for poisoning kills */

            /* now we adjust numbers of ticks of the DOT force and speed of DOT ticks */
            if (hitter->type == POISON)
            {
                tmp->stats.food = hitter->last_heal; /* # of ticks */
                tmp->speed_left = tmp->speed; /* speed of ticks */
            }

            if (op->type == PLAYER)
            {
                /* spells should add here too later */
                /* her we handle consuming poison */
                if (hitter->type == POISON)
                {
                    //create_food_buf_force(op, hitter, tmp); /* this calculates the food force and inserts it into the player */
                    ndi(NDI_UNIQUE, 0, op, "You suddenly feel very ill.");
                }
                else /* and here we have hit with weapon or something */
                {
                    /* this is where we deal with stat loss from poison attacks */
                    if (op->stats.Con > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Con = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Con *= -1;
                    }
                    if (op->stats.Str > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Str = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Str *= -1;
                    }
                    if (op->stats.Dex > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Dex = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Dex *= -1;
                    }
                    if (op->stats.Int > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Int = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Int *= -1;
                    }
                    if (op->stats.Cha > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Cha = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Cha *= -1;
                    }
                    if (op->stats.Pow > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Pow = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Pow *= -1;
                    }
                    if (op->stats.Wis > 1 && !(RANDOM() % 2))
                    {
                        tmp->stats.Wis = (sint8) (hitter->level / 10 + RANDOM() % (hitter->level * 8) / 100.0f + 2.0f);
                        tmp->stats.Wis *= -1;
                    }

                    ndi(NDI_UNIQUE, 0, op, "%s has poisoned you!",
                        QUERY_SHORT_NAME(hitter, NULL));
                }
                tmp = check_obj_stat_buffs(tmp, op);
                SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
                insert_ob_in_ob(tmp, op);
                CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
                FIX_PLAYER(op , "attack - poison");
            }
            else /* its a mob! */
            {
                if (hitter->type == POISON) /* mob eats poison.. */
                {
                    /* TODO */
                }
                else /* is hit from poison force! */
                {
                    SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
                    insert_ob_in_ob(tmp, op);
                    CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
                    SET_FLAG(tmp, FLAG_APPLIED);
                    FIX_MONSTER(op, "poison_player");
                    if (hitter->type == PLAYER)
                        ndi(NDI_UNIQUE, 0, hitter, "You poisoned %s!",
                            QUERY_SHORT_NAME(op, NULL));
                    else if (get_owner(hitter) && hitter->owner->type == PLAYER)
                        ndi(NDI_UNIQUE, 0, hitter->owner, "%s poisoned %s!",
                            QUERY_SHORT_NAME(hitter, NULL),
                            QUERY_SHORT_NAME(op, NULL));
                }
            }
        }
    }
    else
        tmp->stats.food++;
}

void slow_player(object_t *op, object_t *hitter, int dam)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;
    int        max_slow = 0;

    if (!at)
    {
        at = find_archetype("slowness");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/slow_player(): Couldn't find archetype slowness.\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
        tmp = insert_ob_in_ob(tmp, op);
        CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    }
    else
    {
        tmp->last_heal += dam; /* increase the "slowness" factor by dam% */
        if (tmp->last_heal>70)
        {
            max_slow = 1;
            tmp->last_heal = 70;
        }
    }

    tmp->stats.food += 8; /* slow effect last longer */
    if (tmp->stats.food >= 25)
        tmp->stats.food = 25;


    if (!max_slow)
    {
        ndi(NDI_UNIQUE, 0, op, "The world suddenly moves faster!");

        if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
             op->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s suddenly moves slower!",
                QUERY_SHORT_NAME(op, NULL));
        }

        SET_FLAG(tmp, FLAG_APPLIED);
        FIX_PLAYER(op ," attack - slow"); /* will set FLAG_SLOWED */
    }

}

void fear_player(object_t *op, object_t *hitter, int dam)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;
    int        max_slow = 0;

    if (!at)
    {
        at = find_archetype("fear");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/fear_player(): Couldn't find archetype fear!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
        tmp = insert_ob_in_ob(tmp, op);
        CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    }

    tmp->stats.food += 8; /* slow effect last longer */
    if (tmp->stats.food >= 25)
        tmp->stats.food = 25;


    if (!max_slow)
    {
        ndi(NDI_UNIQUE, 0, op, "You are scared to death!");

        if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
            op->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s suddenly looks scared!",
                QUERY_SHORT_NAME(op, NULL));
        }

        SET_FLAG(tmp, FLAG_APPLIED);
        FIX_PLAYER(op ,"attack fear"); /* will set FLAG_FEAR */
    }

}

void snare_player(object_t *op, object_t *hitter, int dam)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;
    int        max_slow = 0;

    if (!at)
    {
        at = find_archetype("snare");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/snare_player(): Couldn't find archetype snare!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
        tmp = insert_ob_in_ob(tmp, op);
        CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    }
    else
    {
        if (tmp->last_heal+dam>100)
        {
            if (tmp->last_heal<100)
                max_slow = 1;
            tmp->last_heal = 100;
        }
        else
            tmp->last_heal += dam; /* increase the "slowness" factor by dam% */
    }

    tmp->stats.food += 8; /* slow effect last longer */
    if (tmp->stats.food >= 25)
        tmp->stats.food = 25;


    if (!max_slow)
    {
       ndi(NDI_UNIQUE, 0, op, "You are %s!",
           (tmp->last_heal < 100) ? "snared" : "rooted");

        if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
            op->map)
        {
            ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s suddenly %s!",
                QUERY_SHORT_NAME(op, NULL)                                                              ,
                (tmp->last_heal < 100) ? "walks slower" : "stops walking");
        }

        SET_FLAG(tmp, FLAG_APPLIED);
        FIX_PLAYER(op ,"attack snear "); /* will set FLAG_SNEAR */
    }

}

void confuse_player(object_t *op, object_t *hitter, int ticks)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;

    if (!at)
    {
        at = find_archetype("confusion");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/confuse_player(): Couldn't find archetype confusion!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        tmp = insert_ob_in_ob(tmp, op);
    }

    tmp->stats.food += 8;
    if(tmp->stats.food >= 25)
        tmp->stats.food = 25;

    ndi(NDI_UNIQUE, 0, op, "You suddenly feel very confused!");

    if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
        op->map)
    {
        ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s looks confused!",
            QUERY_SHORT_NAME(op, NULL));
    }

    SET_FLAG(tmp, FLAG_APPLIED);
    SET_FLAG(op, FLAG_CONFUSED);
}

void blind_player(object_t *op, object_t *hitter, int dam)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;

    if (!at)
    {
        at = find_archetype("blindness");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/blind_player(): Couldn't find archetype blindness!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        tmp = insert_ob_in_ob(tmp, op);
    }

    tmp->stats.food += 8;
    if(tmp->stats.food >= 25)
        tmp->stats.food = 25;

    ndi(NDI_UNIQUE, 0, op, "You suddenly are blinded!");

    if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
         op->map)
    {
        ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s looks blinded!",
            QUERY_SHORT_NAME(op, NULL));
    }

    SET_FLAG(tmp, FLAG_APPLIED);
    SET_FLAG(op, FLAG_BLIND);
}


void paralyze_player(object_t *op, object_t *hitter, int dam)
{
    static archetype_t  *at  = NULL;
    object_t     *tmp;

    if (!at)
    {
        at = find_archetype("paralyze");
        if (!at)
        {
            LOG(llevBug, "BUG:: %s/paralyze_player(): Couldn't find archetype paralyze!\n",
                __FILE__);
            return;
        }
    }

    if ((tmp = present_arch_in_ob(at, op)) == NULL)
    {

        tmp = arch_to_object(at);
        SET_FLAG(tmp, FLAG_NO_FIX_OBJECT);
        tmp = insert_ob_in_ob(tmp, op);
        CLEAR_FLAG(tmp, FLAG_NO_FIX_OBJECT);
    }
    else
    {
        /* paralyze effects don't stack - means don't increase when hit. */
        return;
    }

    ndi(NDI_UNIQUE, 0, op, "You suddenly feel paralyzed!");

    if (!QUERY_FLAG(op, FLAG_CONFUSED) &&
        op->map)
    {
        ndi_map(NDI_UNIQUE | NDI_GREY, MSP_KNOWN(op), MAP_INFO_NORMAL, NULL, op, "%s looks paralyzed!",
            QUERY_SHORT_NAME(op, NULL));
    }

    SET_FLAG(tmp, FLAG_APPLIED);
    FIX_PLAYER(op ,"attach paralyze"); /* will set FLAG_PARALYZE */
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

/* determine if the object is an 'aimed' missile */
int is_aimed_missile(object_t *op)
{
    if (op &&
        QUERY_FLAG(op, FLAG_FLYING) &&
        IS_ARROW(op))
    {
        return 1;
    }

    return 0;
}

/* improved melee test function.
 * test for objects are in range for melee attack.
 * used from attack() functions but also from animation().
 * Return:
 * 0: enemy target is not in melee range.
 * 1: target is in range and we face it.
 * TODO: 2: target is range but not in front.
 * TODO: 3: target is in back
 * NOTE: check for valid target outside here. */
int is_melee_range(object_t *hitter, object_t *enemy)
{
    uint8 i;

    for (i = 0; i < 9; i++) /* check squares around AND our own position */
    {
        map_t *m = hitter->map;
        sint16     x = hitter->x + OVERLAY_X(i),
                   y = hitter->y + OVERLAY_Y(i);
        msp_t  *msp = MSP_GET2(m, x, y);
        object_t    *this;

        if (!msp)
        {
            continue;
        }

        for (this = enemy; this; this = this->more)
        {
            if (this->map == m &&
                this->x == x &&
                this->y == y)
            {
                return 1;
            }
        }
    }

    return 0;
}
