-------------------------------------------------------------------------------
-- guilds.lua | module to handle guilds.
-------------------------------------------------------------------------------
---------------------------------------
-- module_guildsLOADED can be checked to see if the module has previously
-- been loaded. If true, it has. If nil, it has not.
---------------------------------------
module_guildsLOADED = true
---------------------------------------
---------------------------------------
-- Use bitmasks for flags such as no_archery and no_spells.
---------------------------------------
require "bitmasks"

local F_NO_MAGIC = 1
local F_NO_PRAYER = 2
local F_NO_ARCHERY = 4
local F_NO_2H = 8
local F_NO_POLEARM = 16

---------------------------------------
---------------------------------------
-- _guilds{} contains details about all guilds in the game.
-- name is the guild name.
-- primary, secondary, and tertiary are the base_skill_groups for members of
-- that guild (when the player gets exp by being in a group but himself did
-- nothing, the exp is shared between his skill groups in the percentages given
-- in value).
-- ranks is a table of rank names within a guild (eg, Member, Acolyte, Fellow,
-- Lieutenant, Grand Poobah, and so on).
-- dues will contain information on how much guild members must contribute to
-- the guild, and how regularly payments should be made, and so on.
-- rejoinable is whether or not this guild allows ex-members to rejoin.
-- excluded.is is a table of numbers (elements of other guilds in this table),
-- current members of which are excluded from joining this guild, and
-- excluded.was is the same but members past and current are excluded from
-- joining.
-- TODO: Obviously most of it. For example, excluded and ranks are undeveloped
-- and all guilds are rejoinable ATM).

-- weapon_max_level -- max allowed weapon level, 0 all weapons allowed, -x no weapons allowed
-- spell_max_difficulty -- max allowed spell level(mage/priest), 0 all spells allowed, -x no spells allowed
---------------------------------------------------
_guilds = {
    [1] = {
        name = "Mercenary",
        primary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 55,
        },
        secondary = {
            group = game.SKILLGROUP_AGILITY,
            value = 45,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        rejoinable = true,
        dues = nil,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Str = 3,
            Con = 3,
            Dex = 3,
            Int = -2,
            Pow = -3,
            Wis = -3,
            wc  = 3,
            dam = 15,
            hp = 20,
            sp = -10,
            grace = -10,
            resists = {
                slash = 10,
                impact = 10,
                cleave = 10,
                pierce = 10,
                fire = 10,
                cold = 10,
                electricity = 10,
                poison = 10,
                acid = 10,
                sonic = 10,
                channelling = 10,
                corruption = 10,
                psionic = 10,
                light = 10,
                shadow = 10,
                lifesteal = 10,
                aether = 10,
                nether = 10,
                chaos = 10,
                death = 10,
                weaponmagic = 10,
                godpower = 10,
                drain = 10,
                depletion = 10,
                countermagic = 10,
                cancellation = 10,
                confusion = 10,
                fear = 10,
                slow = 10,
                paralyze = 10,
                snare = 10,
            },
            weapon_speed = 0.125,
            attacks = {
            },
            path_attuned = 0,
        },

        flags = Byte(8, {0}), --Byte(8, {F_NO_MAGIC, F_NO_PRAYER}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    },
    [2] = {
        name = "Wizard",
        primary = {
            group = game.SKILLGROUP_MAGIC,
            value = 65,
        },
        secondary = {
            group = game.SKILLGROUP_MENTAL,
            value = 35,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Int = 3,
            Pow = 3,
            Str = -3,
            Con = -3,
            sp = 10,
            maxsp = 30,
            hp = -5,
            grace = -5,
            resists = {
                cold = 50,
                fire = 50,
                electricity = 50,
                poison = 50,
                acid = 50,
            },
            attacks = {
            },
            path_attuned = 4,
        },
        -- flags = Byte(8, {0}), --Byte(8, {F_NO_2H, F_NO_POLEARM, F_NO_PRAYER, F_NO_ARCHERY}),
        flags = Byte(8, {F_NO_2H, F_NO_POLEARM}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    },
    [3] = {
        name = "Priest",
        primary = {
            group = game.SKILLGROUP_WISDOM,
            value = 80,
        },
        secondary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 20,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Con = 2,
            Wis = 3,
            Cha = 2,
            Dex = -2,
            Int = -3,
            Pow = -5,
            grace = 15,
            maxgrace = 30,
            sp = -10,
            resists = {
                drain = 10,
                depletion = 10,
                corruption = 10,
            },
            attacks = {
                godpower = 5
            },
            path_attuned = 65,
        },
        --flags = Byte(8, {0}), --Byte(8, {F_NO_ARCHERY, F_NO_MAGIC, F_NO_2H, F_NO_POLEARM}),
        flags = Byte(8, {F_NO_2H, F_NO_POLEARM}),
        weapon_max_level = 0,
        spell_max_difficulty = 0, -- TODO: Add a prayer max difficulty.
    },
    [4] = {
        name = "Ranger",
        primary = {
            group = game.SKILLGROUP_AGILITY,
            value = 80,
        },
        secondary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 20,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Dex = 8,
            Str = 2,
            Con = 2,
            Wis = -4,
            Cha = -2,
            Int = -2,
            Pow = -4,
            dam = 15,
            hp = 10,
            sp = -5,
            grace = -5,
            resists = {
            },
            weapon_speed = 0.125, -- this goes to melee and range TODO
            attacks = {
            },
            path_attuned = 0,
        },
        flags = Byte(8, {0}), --Byte(8, {F_NO_ARCHERY, F_NO_MAGIC, F_NO_2H, F_NO_POLEARM}),
        weapon_max_level = 0,
        spell_max_difficulty = 0, -- TODO: Add a prayer max difficulty.
    },
    [5] = {
        name = "Battle Mage",
        primary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 50,
        },
        secondary = {
            group = game.SKILLGROUP_MAGIC,
            value = 50,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Int = 1,
            Pow = 1,
            Str = 1,
            Con = 1,
            Wis = -2,
            Cha = -2,
            sp = 10,
            maxsp = 20,
            hp = 5,
            maxhp = 10,
            grace = -10,
            maxgrace = -20,
            resists = {
                slash = 5,
                impact = 5,
                cleave = 5,
                pierce = 5,
                fire = 5,
                cold = 5,
                electricity = 5,
                poison = 5,
                acid = 5,
                sonic = 5,
                channelling = 5,
                corruption = 5,
                psionic = 5,
                light = 5,
                shadow = 5,
                lifesteal = 5,
                aether = 5,
                nether = 5,
                chaos = 5,
                death = 5,
                weaponmagic = 5,
                godpower = 5,
                drain = 5,
                depletion = 5,
                countermagic = 5,
                cancellation = 5,
                confusion = 5,
                fear = 5,
                slow = 5,
                paralyze = 5,
                snare = 5,
            },
            attacks = {
                channelling = 10,
            },
            path_attuned = 0,
        },
        flags = Byte(8, {F_NO_MAGIC, F_NO_PRAYER}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    },
    [6] = {
        name = "Warrior",
        primary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 100,
        },
        secondary = {
            group = -1,
            value = 0,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Str = 5,
            Con = 5,
            Dex = 5,
            ac  = 10,
            wc  = 10, -- this only works for punch, other weapons overwrite this
            dam = 30, -- this is damage for melee and range, this is a little less than damage + 3 gear
            hp = 100,
            maxhp = 200,
            sp = -50,
            maxsp = -100,
            grace = -50,
            maxgrace = -100,
            resists = {
                slash = 30,
                impact = 30,
                cleave = 30,
                pierce = 30,
                fire = 30,
                cold = 30,
                electricity = 30,
                poison = 30,
                acid = 30,
                sonic = 30,
                channelling = 30,
                corruption = 30,
                psionic = 30,
                light = 30,
                shadow = 30,
                lifesteal = 30,
                aether = 30,
                nether = 30,
                chaos = 30,
                death = 30,
                weaponmagic = 30,
                godpower = 30,
                drain = 30,
                depletion = 30,
                countermagic = 30,
                cancellation = 30,
                confusion = 30,
                fear = 30,
                slow = 30,
                paralyze = 30,
                snare = 30,
            },
            weapon_speed = 0.125, -- this goes to melee and range TODO
            attacks = {
            },
            path_attuned = 0,
        },
        flags = Byte(8, {F_NO_MAGIC, F_NO_PRAYER}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    },
    [7] = {
        name = "Paladin",
        primary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 50,
        },
        secondary = {
            group = game.SKILLGROUP_WISDOM,
            value = 50,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        dues = nil,
        rejoinable = true,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Str = 3,
            Con = 3,
            Dex = 3,
            Wis = 3,
            Cha = 3,
            ac  = 5,
            wc  = 5, -- this only works for punch, other weapons overwrite this
            dam = 30, -- this is damage for melee and range, this is a little less than damage + 3 gear
            hp = 50,
            maxhp = 100,
            sp = -50,
            maxsp = -100,
            resists = {
                slash = 20,
                impact = 20,
                cleave = 20,
                pierce = 20,
                fire = 20,
                cold = 20,
                electricity = 20,
                poison = 20,
                acid = 20,
                sonic = 20,
                channelling = 20,
                corruption = 20,
                psionic = 20,
                light = 20,
                shadow = 20,
                lifesteal = 20,
                aether = 20,
                nether = 20,
                chaos = 20,
                death = 20,
                weaponmagic = 20,
                godpower = 20,
                drain = 20,
                depletion = 20,
                countermagic = 20,
                cancellation = 20,
                confusion = 20,
                fear = 20,
                slow = 20,
                paralyze = 20,
                snare = 20,
            },
            weapon_speed = 0.125, -- this goes to melee and range TODO
            attacks = { light = 10
            },
            path_attuned = 64,
        },
        flags = Byte(8, {F_NO_MAGIC}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    },
    [8] = {
        name = "Guard",
        primary = {
            group = game.SKILLGROUP_PHYSIQUE,
            value = 70,
        },
        secondary = {
            group = game.SKILLGROUP_AGILITY,
            value = 30,
        },
        tertiary = {
            group = -1,
            value = 0,
        },
        ranks = nil,
        rejoinable = true,
        dues = nil,
        excluded = {
            is = nil,
            was = nil,
        },
        stats = {
            Str = 4,
            Con = 5,
            Dex = 2,
            Int = -5,
            Pow = -5,
            Wis = -5,
            ac = 15,
            wc  = 5,
            dam = 10,
            hp = 50,
            sp = -20,
            grace = -20,
            resists = {
                slash = 15,
                impact = 15,
                cleave = 15,
                pierce = 15,
                fire = 10,
                cold = 10,
                electricity = 10,
                poison = 15,
                acid = 10,
                sonic = 10,
                channelling = 10,
                corruption = 10,
                psionic = 10,
                light = 10,
                shadow = 10,
                lifesteal = 10,
                aether = 10,
                nether = 10,
                chaos = 10,
                death = 10,
                weaponmagic = 10,
                godpower = 10,
                drain = 10,
                depletion = 10,
                countermagic = 10,
                cancellation = 10,
                confusion = 10,
                fear = 20,
                slow = 25,
                paralyze = 25,
                snare = 25,
            },
            weapon_speed = 0.100,
            attacks = {
            },
            path_attuned = 0,
        },

        flags = Byte(8, {F_NO_MAGIC, F_NO_PRAYER}),
        weapon_max_level = 0,
        spell_max_difficulty = 0,
    }
}

---------------------------------------
-- INTERNAL FUNCTIONS: These functions are ONLY to be used within the module
-- (indeed, being local they are not even visible externally). They are written
-- more for speed of execution than for user-friendliness, so there are no
-- argument checks for example -- valid values are assumed to have been passed.
-- Moreover, all functions other than _isvalid(), will only accept a number for
-- the guilds argument (which is the element number in _guilds{}).
---------------------------------------
-------------------
-- _isvalid() checks that guild is a valid guild in Daimonin and
-- that it is correctly mapped in the table above, generating an error if
-- either test fails.
-- On success it returns the guild number (1-n) if guild is a string or the
-- guild name if guild is a number.
-- guild is the name or number of the guild in question.
-------------------
local function _isvalid(guild)
    local nr

    if type(guild) == "number" then
        nr = guild
    else
        nr = 0
        for i, v in ipairs(_guilds) do
            if string.lower(v.name) == string.lower(guild) then
                nr = i
                break
            end
        end
    end

    assert(nr >= 1 and
           nr <= table.getn(_guilds), "Unrecognised guild: " .. guild .. "!")

    return nr
end

-------------------
-- _getstatus() returns the status of player in guild.
-- guild is the number of the guild in question.
-- player is the player in question.
-- The first return is one of game.GUILD_NO, game.GUILD_OLD, or game.GUILD_IN.
-- The second return is the guild force (if player is not a member this will be
-- nil).
-------------------
local function _getstatus(guild, player)
    local gtnr = _guilds[guild]
    local force = player:GetGuild(gtnr.name)
    local status = game.GUILD_NO

    if force then
        status = force.subtype
    end

    return status, force
end

-------------------
-- _isexcluded() returns true or false to indicate whether player is excluded
-- from joining guild due to his current or past membership of other guilds.
-- guild is the number of the guild in question.
-- player is the player in question.
-------------------
local function _isexcluded(guild, player)
    local gtnr = _guilds[guild]
    if type(gtnr.excluded) == "table" then
        if type(gtnr.excluded.is) == "table" then
            for i, v in ipairs(gtnr.excluded.is) do
                if _getstatus(v, player) == game.GUILD_IN then
                    return true
                end
            end
        end

        if type(gtnr.excluded.was) == "table" then
            for i, v in ipairs(gtnr.excluded.was) do
                if _getstatus(v, player) ~= game.GUILD_NO then
                    return true
                end
            end
        end
    end

    return false
end

local function _GetGuildForce(guild, pl)
    for obj in obj_inventory(pl) do
        if obj.name == "GUILD_FORCE" and obj.f_sys_object then
            if obj.slaying == _guilds[guild].name then
            -- We have confirmed that this obj is the guild force (or a clever impostor).
            -- So return it!
                return obj
            end
        end
    end
end

local function _AddGuildStats(guild, player)
    local gtnr = _guilds[guild]
    local guild_force = _GetGuildForce(guild, player)

    -- Go through all stats and change them appropriately.
    if gtnr.stats.Str ~= nil then guild_force.strength =  gtnr.stats.Str end
    if gtnr.stats.Dex ~= nil then guild_force.dexterity          = gtnr.stats.Dex end
    if gtnr.stats.Con ~= nil then guild_force.constitution       = gtnr.stats.Con end
    if gtnr.stats.Int ~= nil then guild_force.intelligence       = gtnr.stats.Int end
    if gtnr.stats.Wis ~= nil then guild_force.wisdom             = gtnr.stats.Wis end
    if gtnr.stats.Pow ~= nil then guild_force.power              = gtnr.stats.Pow end
    if gtnr.stats.Cha ~= nil then guild_force.charisma           = gtnr.stats.Cha end
    if gtnr.stats.ac ~= nil then guild_force.armour_class       = gtnr.stats.ac end
    if gtnr.stats.wc ~= nil then guild_force.weapon_class       = gtnr.stats.wc end
    if gtnr.stats.dam ~= nil then guild_force.damage             = gtnr.stats.dam end
    if gtnr.stats.thac0 ~= nil then    guild_force.thac0              = gtnr.stats.thac0 end
    if gtnr.stats.thacm ~= nil then    guild_force.thacm        = gtnr.stats.thacm end
    if gtnr.stats.weapon_speed ~= nil then    guild_force.weapon_speed = gtnr.stats.weapon_speed end
    if gtnr.stats.maxhp ~= nil then    guild_force.max_hitpoints        = gtnr.stats.maxhp end
    if gtnr.stats.hp ~= nil then    guild_force.hitpoints           = gtnr.stats.hp end
    if gtnr.stats.maxsp ~= nil then    guild_force.max_spellpoints        = gtnr.stats.maxsp end
    if gtnr.stats.sp ~= nil then    guild_force.spellpoints           = gtnr.stats.sp end
    if gtnr.stats.maxgrace ~= nil then    guild_force.max_grace     = gtnr.stats.maxgrace end
    if gtnr.stats.grace ~= nil then    guild_force.grace        = gtnr.stats.grace end
    if gtnr.weapon_max_level ~= nil then guild_force.value        = gtnr.weapon_max_level end
    if gtnr.spell_max_difficulty ~= nil then guild_force.level        = gtnr.spell_max_difficulty end
    if gtnr.flags ~= nil then guild_force.weight_limit = gtnr.flags:ToNumber() end
    if gtnr.stats.resists.impact ~= nil then    guild_force.resist_impact= gtnr.stats.resists.impact end
    if gtnr.stats.resists.cleave ~= nil then    guild_force.resist_cleave= gtnr.stats.resists.cleave end
    if gtnr.stats.resists.slash ~= nil then    guild_force.resist_slash = gtnr.stats.resists.slash end
    if gtnr.stats.resists.pierce ~= nil then    guild_force.resist_pierce= gtnr.stats.resists.pierce end
    if gtnr.stats.resists.cold ~= nil then    guild_force.resist_cold  = gtnr.stats.resists.cold end
    if gtnr.stats.resists.fire ~= nil then    guild_force.resist_fire  = gtnr.stats.resists.fire end
    if gtnr.stats.resists.electricity ~= nil then    guild_force.resist_electricity = gtnr.stats.resists.electricity end
    if gtnr.stats.resists.poison ~= nil then    guild_force.resist_poison= gtnr.stats.resists.poison end
    if gtnr.stats.resists.acid ~= nil then    guild_force.resist_acid  = gtnr.stats.resists.acid end
    if gtnr.stats.resists.sonic ~= nil then    guild_force.resist_sonic = gtnr.stats.resists.sonic end
    if gtnr.stats.resists.channelling ~= nil then    guild_force.resist_channelling = gtnr.stats.resists.channelling end
    if gtnr.stats.resists.corruption ~= nil then    guild_force.resist_corruption = gtnr.stats.resists.corruption end
    if gtnr.stats.resists.psionic ~= nil then    guild_force.resist_psionic = gtnr.stats.resists.psionic end
    if gtnr.stats.resists.light ~= nil then    guild_force.resist_light = gtnr.stats.resists.light end
    if gtnr.stats.resists.shadow ~= nil then    guild_force.resist_shadow= gtnr.stats.resists.shadow end
    if gtnr.stats.resists.lifesteal ~= nil then    guild_force.resist_lifesteal = gtnr.stats.resists.lifesteal end
    if gtnr.stats.resists.aether ~= nil then    guild_force.resist_aether = gtnr.stats.resists.aether end
    if gtnr.stats.resists.nether ~= nil then    guild_force.resist_nether = gtnr.stats.resists.nether end
    if gtnr.stats.resists.chaos ~= nil then    guild_force.resist_chaos = gtnr.stats.resists.chaos end
    if gtnr.stats.resists.death ~= nil then    guild_force.resist_death = gtnr.stats.resists.death end
    if gtnr.stats.resists.weaponmagic ~= nil then    guild_force.resist_weaponmagic = gtnr.stats.resists.weaponmagic end
    if gtnr.stats.resists.godpower ~= nil then    guild_force.resist_godpower = gtnr.stats.resists.godpower end
    if gtnr.stats.resists.drain ~= nil then    guild_force.resist_drain = gtnr.stats.resists.drain end
    if gtnr.stats.resists.depletion ~= nil then    guild_force.resist_depletion = gtnr.stats.resists.depletion end
    if gtnr.stats.resists.countermagic ~= nil then    guild_force.resist_countermagic = gtnr.stats.resists.countermagic end
    if gtnr.stats.resists.cancellation ~= nil then    guild_force.resist_cancellation = gtnr.stats.resists.cancellation end
    if gtnr.stats.resists.confusion ~= nil then    guild_force.resist_confusion = gtnr.stats.resists.confusion end
    if gtnr.stats.resists.fear ~= nil then    guild_force.resist_fear = gtnr.stats.resists.fear end
    if gtnr.stats.resists.slow ~= nil then    guild_force.resist_slow = gtnr.stats.resists.slow end
    if gtnr.stats.resists.paralyze ~= nil then    guild_force.resist_paralyze = gtnr.stats.resists.paralyze end
    if gtnr.stats.resists.snare ~= nil then    guild_force.resist_snare = gtnr.stats.resists.snare end
    if gtnr.stats.attacks.impact ~= nil then    guild_force.attack_impact= gtnr.stats.attacks.impact end
    if gtnr.stats.attacks.cleave ~= nil then    guild_force.attack_cleave= gtnr.stats.attacks.cleave end
    if gtnr.stats.attacks.slash ~= nil then    guild_force.attack_slash = gtnr.stats.attacks.slash end
    if gtnr.stats.attacks.pierce ~= nil then    guild_force.attack_pierce= gtnr.stats.attacks.pierce end
    if gtnr.stats.attacks.cold ~= nil then    guild_force.attack_cold  = gtnr.stats.attacks.cold end
    if gtnr.stats.attacks.fire ~= nil then    guild_force.attack_fire  = gtnr.stats.attacks.fire end
    if gtnr.stats.attacks.electricity ~= nil then    guild_force.attack_electricity = gtnr.stats.attacks.electricity end
    if gtnr.stats.attacks.poison ~= nil then    guild_force.attack_poison= gtnr.stats.attacks.poison end
    if gtnr.stats.attacks.acid ~= nil then    guild_force.attack_acid  = gtnr.stats.attacks.acid end
    if gtnr.stats.attacks.sonic ~= nil then    guild_force.attack_sonic = gtnr.stats.attacks.sonic end
    if gtnr.stats.attacks.channelling ~= nil then    guild_force.attack_channelling = gtnr.stats.attacks.channelling end
    if gtnr.stats.attacks.corruption ~= nil then    guild_force.attack_corruption = gtnr.stats.attacks.corruption end
    if gtnr.stats.attacks.psionic ~= nil then    guild_force.attack_psionic = gtnr.stats.attacks.psionic end
    if gtnr.stats.attacks.light ~= nil then    guild_force.attack_light = gtnr.stats.attacks.light end
    if gtnr.stats.attacks.shadow ~= nil then    guild_force.attack_shadow= gtnr.stats.attacks.shadow end
    if gtnr.stats.attacks.lifesteal ~= nil then    guild_force.attack_lifesteal = gtnr.stats.attacks.lifesteal end
    if gtnr.stats.attacks.aether ~= nil then    guild_force.attack_aether = gtnr.stats.attacks.aether end
    if gtnr.stats.attacks.nether ~= nil then    guild_force.attack_nether = gtnr.stats.attacks.nether end
    if gtnr.stats.attacks.chaos ~= nil then    guild_force.attack_chaos = gtnr.stats.attacks.chaos end
    if gtnr.stats.attacks.death ~= nil then    guild_force.attack_death = gtnr.stats.attacks.death end
    if gtnr.stats.attacks.weaponmagic ~= nil then    guild_force.attack_weaponmagic = gtnr.stats.attacks.weaponmagic end
    if gtnr.stats.attacks.godpower ~= nil then    guild_force.attack_godpower = gtnr.stats.attacks.godpower end
    if gtnr.stats.attacks.drain ~= nil then    guild_force.attack_drain = gtnr.stats.attacks.drain end
    if gtnr.stats.attacks.depletion ~= nil then    guild_force.attack_depletion = gtnr.stats.attacks.depletion end
    if gtnr.stats.attacks.countermagic ~= nil then    guild_force.attack_countermagic = gtnr.stats.attacks.countermagic end
    if gtnr.stats.attacks.cancellation ~= nil then    guild_force.attack_cancellation = gtnr.stats.attacks.cancellation end
    if gtnr.stats.attacks.confusion ~= nil then    guild_force.attack_confusion = gtnr.stats.attacks.confusion end
    if gtnr.stats.attacks.fear ~= nil then    guild_force.attack_fear = gtnr.stats.attacks.fear end
    if gtnr.stats.attacks.slow ~= nil then    guild_force.attack_slow = gtnr.stats.attacks.slow end
    if gtnr.stats.attacks.paralyze ~= nil then    guild_force.attack_paralyze = gtnr.stats.attacks.paralyze end
    if gtnr.stats.attacks.snare ~= nil then    guild_force.attack_snare = gtnr.stats.attacks.snare end
    if gtnr.stats.path_attuned ~= nil then    guild_force.path_attuned = gtnr.stats.path_attuned end
    -- That wasn't fun. There has to be a better way.
end

local function _RemoveGuildStats(guild, player)
    local gtnr = _guilds[guild]
    local guild_force = _GetGuildForce(guild, player)

    -- Go through all stats and change them appropriately.
    if gtnr.stats.Str ~= nil then guild_force.strength =  0 end
    if gtnr.stats.Dex ~= nil then guild_force.dexterity          = 0 end
    if gtnr.stats.Con ~= nil then guild_force.constitution       = 0 end
    if gtnr.stats.Int ~= nil then guild_force.intelligence       = 0 end
    if gtnr.stats.Wis ~= nil then guild_force.wisdom             = 0 end
    if gtnr.stats.Pow ~= nil then guild_force.power              = 0 end
    if gtnr.stats.Cha ~= nil then guild_force.charisma           = 0 end
    if gtnr.stats.wc ~= nil then guild_force.armour_class       = 0 end
    if gtnr.stats.ac ~= nil then guild_force.weapon_class       = 0 end
    if gtnr.stats.dam ~= nil then guild_force.damage             = 0 end
    if gtnr.stats.thacnil ~= nil then    guild_force.thacnil              = 0 end
    if gtnr.stats.thacm ~= nil then    guild_force.thacm        = 0 end
    if gtnr.stats.weapon_speed ~= nil then    guild_force.weapon_speed = 0 end
    if gtnr.stats.maxhp ~= nil then    guild_force.max_hitpoints        = 0 end
    if gtnr.stats.hp ~= nil then    guild_force.hitpoints           = 0 end
    if gtnr.stats.maxsp ~= nil then    guild_force.max_spellpoints        = 0 end
    if gtnr.stats.sp ~= nil then    guild_force.spellpoints           = 0 end
    if gtnr.stats.maxgrace ~= nil then    guild_force.max_grace     = 0 end
    if gtnr.stats.grace ~= nil then    guild_force.grace        = 0 end
    guild_force.value        = 0
    guild_force.level        = 0
    guild_force.weight_limit = 0
    if gtnr.stats.resists.impact ~= nil then    guild_force.resist_impact= 0 end
    if gtnr.stats.resists.cleave ~= nil then    guild_force.resist_cleave= 0 end
    if gtnr.stats.resists.slash ~= nil then    guild_force.resist_slash = 0 end
    if gtnr.stats.resists.pierce ~= nil then    guild_force.resist_pierce= 0 end
    if gtnr.stats.resists.cold ~= nil then    guild_force.resist_cold  = 0 end
    if gtnr.stats.resists.fire ~= nil then    guild_force.resist_fire  = 0 end
    if gtnr.stats.resists.electricity ~= nil then    guild_force.resist_electricity = 0 end
    if gtnr.stats.resists.poison ~= nil then    guild_force.resist_poison= 0 end
    if gtnr.stats.resists.acid ~= nil then    guild_force.resist_acid  = 0 end
    if gtnr.stats.resists.sonic ~= nil then    guild_force.resist_sonic = 0 end
    if gtnr.stats.resists.channelling ~= nil then    guild_force.resist_channelling = 0 end
    if gtnr.stats.resists.corruption ~= nil then    guild_force.resist_corruption = 0 end
    if gtnr.stats.resists.psionic ~= nil then    guild_force.resist_psionic = 0 end
    if gtnr.stats.resists.light ~= nil then    guild_force.resist_light = 0 end
    if gtnr.stats.resists.shadow ~= nil then    guild_force.resist_shadow= 0 end
    if gtnr.stats.resists.lifesteal ~= nil then    guild_force.resist_lifesteal = 0 end
    if gtnr.stats.resists.aether ~= nil then    guild_force.resist_aether = 0 end
    if gtnr.stats.resists.nether ~= nil then    guild_force.resist_nether = 0 end
    if gtnr.stats.resists.chaos ~= nil then    guild_force.resist_chaos = 0 end
    if gtnr.stats.resists.death ~= nil then    guild_force.resist_death = 0 end
    if gtnr.stats.resists.weaponmagic ~= nil then    guild_force.resist_weaponmagic = 0 end
    if gtnr.stats.resists.godpower ~= nil then    guild_force.resist_godpower = 0 end
    if gtnr.stats.resists.drain ~= nil then    guild_force.resist_drain = 0 end
    if gtnr.stats.resists.depletion ~= nil then    guild_force.resist_depletion = 0 end
    if gtnr.stats.resists.countermagic ~= nil then    guild_force.resist_countermagic = 0 end
    if gtnr.stats.resists.cancellation ~= nil then    guild_force.resist_cancellation =0 end
    if gtnr.stats.resists.confusion ~= nil then    guild_force.resist_confusion = 0 end
    if gtnr.stats.resists.fear ~= nil then    guild_force.resist_fear = 0 end
    if gtnr.stats.resists.slow ~= nil then    guild_force.resist_slow = 0 end
    if gtnr.stats.resists.paralyze ~= nil then    guild_force.resist_paralyze = 0 end
    if gtnr.stats.resists.snare ~= nil then    guild_force.resist_snare = 0 end
    if gtnr.stats.attacks.impact ~= nil then    guild_force.attack_impact= 0 end
    if gtnr.stats.attacks.cleave ~= nil then    guild_force.attack_cleave= 0 end
    if gtnr.stats.attacks.slash ~= nil then    guild_force.attack_slash = 0 end
    if gtnr.stats.attacks.pierce ~= nil then    guild_force.attack_pierce= 0 end
    if gtnr.stats.attacks.cold ~= nil then    guild_force.attack_cold  = 0 end
    if gtnr.stats.attacks.fire ~= nil then    guild_force.attack_fire  = 0 end
    if gtnr.stats.attacks.electricity ~= nil then    guild_force.attack_electricity = 0 end
    if gtnr.stats.attacks.poison ~= nil then    guild_force.attack_poison= 0 end
    if gtnr.stats.attacks.acid ~= nil then    guild_force.attack_acid  = 0 end
    if gtnr.stats.attacks.sonic ~= nil then    guild_force.attack_sonic = 0 end
    if gtnr.stats.attacks.channelling ~= nil then    guild_force.attack_channelling = 0 end
    if gtnr.stats.attacks.corruption ~= nil then    guild_force.attack_corruption = 0 end
    if gtnr.stats.attacks.psionic ~= nil then    guild_force.attack_psionic = 0 end
    if gtnr.stats.attacks.light ~= nil then    guild_force.attack_light = 0 end
    if gtnr.stats.attacks.shadow ~= nil then    guild_force.attack_shadow= 0 end
    if gtnr.stats.attacks.lifesteal ~= nil then    guild_force.attack_lifesteal = 0 end
    if gtnr.stats.attacks.aether ~= nil then    guild_force.attack_aether = 0 end
    if gtnr.stats.attacks.nether ~= nil then    guild_force.attack_nether = 0 end
    if gtnr.stats.attacks.chaos ~= nil then    guild_force.attack_chaos = 0 end
    if gtnr.stats.attacks.death ~= nil then    guild_force.attack_death = 0 end
    if gtnr.stats.attacks.weaponmagic ~= nil then    guild_force.attack_weaponmagic = 0 end
    if gtnr.stats.attacks.godpower ~= nil then    guild_force.attack_godpower = 0 end
    if gtnr.stats.attacks.drain ~= nil then    guild_force.attack_drain = 0 end
    if gtnr.stats.attacks.depletion ~= nil then    guild_force.attack_depletion = 0 end
    if gtnr.stats.attacks.countermagic ~= nil then    guild_force.attack_countermagic = 0 end
    if gtnr.stats.attacks.cancellation ~= nil then    guild_force.attack_cancellation = 0 end
    if gtnr.stats.attacks.confusion ~= nil then    guild_force.attack_confusion = 0 end
    if gtnr.stats.attacks.fear ~= nil then    guild_force.attack_fear = 0 end
    if gtnr.stats.attacks.slow ~= nil then    guild_force.attack_slow = 0 end
    if gtnr.stats.attacks.paralyze ~= nil then    guild_force.attack_paralyze = 0 end
    if gtnr.stats.attacks.snare ~= nil then    guild_force.attack_snare = 0 end
    if gtnr.stats.path_attuned ~= nil then    guild_force.path_attuned = 0 end
    -- That wasn't fun. There has to be a better way.
end

-- functions loops player and unapply not allowed guild restricted items
local function _Unapply(player)
  local ob
  for slot = 0, game.EQUIP_MAX - 1, 1 do
    ob = player:GetEquipment(slot)
    if ob ~= nil and ob.egomode == game.EGOITEM_MODE_GUILD then
      player:Apply(ob, game.UNAPPLY_IGNORE_CURSE)
    end
  end
end

---------------------------------------
-- EXTERNAL FUNCTIONS: These functions are available to scripts which require
-- this module. They are written to be user-friendly, checking argument types
-- and validating guilds for example.
-- Much of the 'low level' work common to multiple functions, is done by an
-- internal function (for example, they all call _isvalid()).
---------------------------------------
-------------------
-- module_guildsGetNameOrNumber() returns the name or number of guild in
-- _guilds{}.
-- guild is the name or number of the guild in question.
-------------------
function module_guildsGetNameOrNumber(guild)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")

    local nr = _isvalid(guild)
    local gtnr = _guilds[nr]

    if type(guild) == "number" then
        return gtnr.name
    else
        return nr
    end
end

-------------------
-- module_guildsGetStatus() returns the membership status of player within
-- guild. The status is simply whether he is, used to be, or never has been a
-- guild member. It is not his rank within the guild.
-- guild is the name or number of the guild in question.
-- player is the player in question.
-- The return is one of game.GUILD_NO, game.GUILD_OLD, or game.GUILD_IN.
-------------------
function module_guildsGetStatus(guild, player)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")
    assert(type(player) == "GameObject" and
           player.type == game.TYPE_PLAYER,
           "Arg #2 must be player GameObject!")
    -- local nr
    -- if type(guild) == "string" then
        -- nr = module_guildsGetNameOrNumber(guild)
    -- end
    local nr = _isvalid(guild)
    local status = _getstatus(nr, player)

    return status
end

-------------------
-- module_guildsIsRejoinable() returns true or false according to whether guild
-- is rejoinable.
-- guild is the name or number of the guild in question.
-------------------
function module_guildsIsRejoinable(guild)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")

    local nr = _isvalid(guild)

    return _quests[nr].rejoinable == true
end

-------------------
-- module_guildsIsExcluded() returns true or false according to whether player
-- is excluded from joining guild because of other guild memberships, past or
-- present.
-- guild is the name or number of the guild in question.
-- player is the player in question.
-------------------
function module_guildsIsExcluded(guild, player)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")
    assert(type(player) == "GameObject" and
           player.type == game.TYPE_PLAYER,
           "Arg #2 must be player GameObject!")

    local nr = _isvalid(guild)

    return _isexcluded(nr, player)
end

function module_guildsPlayerGuildless(player)
-- See if the player is currently in a guild or not.
    assert(type(player) == "GameObject" and player.type == game.TYPE_PLAYER, "Arg #1 must be player GameObject!")
    for nr in ipairs(_guilds) do
        if _getstatus(nr, player) == game.GUILD_IN then return false end
    end
    return true
end

-- returns the guild number player is in or 0 if player is currently in no guild
function module_guildsGetGuild(player)
    assert(type(player) == "GameObject" and player.type == game.TYPE_PLAYER, "Arg #1 must be player GameObject!")
    for nr in ipairs(_guilds) do
        if _getstatus(nr, player) == game.GUILD_IN then return nr end
    end
    return 0
end

-------------------
-- module_guildsLeave() makes player leave guild, returning boolean to
-- indicate success.
-- guild is the name or number of the guild in question.
-- player is the player in question.
-------------------
function module_guildsLeave(guild, player)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")
    assert(type(player) == "GameObject" and
           player.type == game.TYPE_PLAYER,
           "Arg #2 must be player GameObject!")

    local nr = _isvalid(guild)
    local status = _getstatus(nr, player)

    if status ~= game.GUILD_IN then
        return false
    end
    _RemoveGuildStats(nr, player)
    local gtnr = _guilds[nr]
    player:Write("You leave the ~" .. gtnr.name .. " Guild!")
    -- Player is told about any guild restrictions which no longer apply/
    local flags = gtnr.flags
    if flags ~= nil then
        if flags:Check(F_NO_MAGIC) then
            player:Write("You are no longer prevented from ~casting spells~!", game.COLOR_GREEN)
        end
        if flags:Check(F_NO_PRAYER) then
            player:Write("You are no longer prevented from ~invoking prayers~!", game.COLOR_GREEN)
        end
        if flags:Check(F_NO_2H) then
            player:Write("You are no longer prevented from ~using two-handed weapons~!", game.COLOR_GREEN)
        end
        if flags:Check(F_NO_POLEARM) then
            player:Write("You are no longer prevented from ~using polearm weapons~!", game.COLOR_GREEN)
        end
        if flags:Check(F_NO_ARCHERY) then
            player:Write("You are no longer prevented from ~using archery weapons~!", game.COLOR_GREEN)
        end
    end
    player:LeaveGuild() --gtnr.name)
    _Unapply(player)
    player:Fix()
    return true
end

-------------------
-- module_guildsJoin() attempts to make player a member of guild, returning
-- nil or a boolean to indicate whether it was successful.
-- guild is the name or number of the guild in question.
-- player is the player in question.
-- The return is nil if player is already a member (nothing happens, it was
-- pretty pointless calling this function), false if player was disallowed from
-- joining (could mean guild does not allow old members to rejoin, player is
-- excluded from joining this guild because of his current membership of a
-- conflicting guild, or player is individually banned for some reason), or
-- true if player was successful (and the joining takes place).
-------------------
function module_guildsJoin(guild, player)
    assert(type(guild) == "number" or
           type(guild) == "string",
           "Arg #1 must be number or string!")
    assert(type(player) == "GameObject" and
           player.type == game.TYPE_PLAYER,
           "Arg #2 must be player GameObject!")

    local nr = _isvalid(guild)
    local status = _getstatus(nr, player)
    local gtnr = _guilds[nr]

    if status == game.GUILD_IN then
        return nil
    elseif status == game.GUILD_OLD and
           not gtnr.rejoinable then
        return false
    elseif _isexcluded(nr, player) then
        return false
    ---------
    -- TODO: check if player is temp/perm banned from guild.
    ---------
    end
    local CurGuild
    for i in ipairs(_guilds) do
        if _getstatus(i, player) == game.GUILD_IN then CurGuild = i break end
    end
    if CurGuild ~= nil then
        module_guildsLeave(CurGuild, player)
    end
    player:Write("You join the ~" .. gtnr.name .. " Guild~!")
    player:JoinGuild(gtnr.name,
                     gtnr.primary.group, gtnr.primary.value,
                     gtnr.secondary.group, gtnr.secondary.value,
                     gtnr.tertiary.group, gtnr.tertiary.value)
    -- Player should be aware just how restrictive the guild is. Then unapply
    -- any offending equipment. Does not break curses though!
    local flags = gtnr.flags
    if flags ~= nil then
        if flags:Check(F_NO_MAGIC) then
            player:Write("Guild restrictions prevent ~casting spells~!", game.COLOR_RED)
        end
        if flags:Check(F_NO_PRAYER) then
            player:Write("Guild restrictions prevent ~invoking prayers~!", game.COLOR_RED)
        end
        if flags:Check(F_NO_2H) then
            player:Write("Guild restrictions prevent ~use of two-handed weapons~!", game.COLOR_RED)
            local weapon = player:GetEquipment(game.EQUIP_WEAPON1)
            if weapon and
                weapon.subtype >= 4 and
                weapon.subtype <= 7 then
                player:Apply(weapon, game.UNAPPLY_ALWAYS)
            end
        end
        if flags:Check(F_NO_POLEARM) then
            player:Write("Guild restrictions prevent ~use of polearm weapons~!", game.COLOR_RED)
            local weapon = player:GetEquipment(game.EQUIP_WEAPON1)
            if weapon and
                weapon.subtype >= 8 and
                weapon.subtype <= 11 then
                player:Apply(weapon, game.UNAPPLY_ALWAYS)
            end
        end
        if flags:Check(F_NO_ARCHERY) then
            player:Write("Guild restrictions prevent ~use of archery weapons~!", game.COLOR_RED)
            local bow = player:GetEquipment(game.EQUIP_BOW)
            if bow then
                player:Apply(bow, game.UNAPPLY_ALWAYS)
            end
        end
    end
    _AddGuildStats(nr, player)
    _Unapply(player)
    player:Fix()
    return true
end
