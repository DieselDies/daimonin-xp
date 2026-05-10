-- called by player commands: /rank and /ranks
-- where ranks leads to list mode and rank is set/unset

local player = event.me
local msg = event.message
local is_list_mode = (event.parameter1 == 1)

-- cache and subfunction to prevent double searching for same quest
local questCache = {}
local function checkQuest(p, qname)
    if questCache[qname] == nil then
        local _, qstat = p:GetQuest(qname)
        questCache[qname] = (qstat == game.QSTAT_DONE)
    end
    return questCache[qname]
end

local function getSkillLevel(p, skillId)
    local s = p:GetSkill(game.TYPE_SKILL, skillId)
    return s and s.level or 0
end

local function getGroupLevel(p, groupId)
    local g = p:GetSkill(game.TYPE_SKILLGROUP, groupId)
    return g and g.level or 0
end

local rankTable =
{
    -- quest ranks
    { name = "Guard", check = function(p) return checkQuest(p, "Decapitation Strikes") end },
    { name = "Knight", check = function(p) return checkQuest(p, "Knight Denagog") end },
    { name = "Sir", check = function(p) return p.f_is_male and checkQuest(p, "Knight Denagog") end },
    { name = "Dame", check = function(p) return p.f_is_female and checkQuest(p, "Knight Denagog") end },
    { name = "Troll Chef", check = function(p) return checkQuest(p, "The Secret Ingredient") end },

    -- main level and skill ranks
    { name = "Noob", check = function(p) return p.level < 10 end }, -- noob is only temporary avaiable, not sure if players like this
    { name = "Veteran", check = function(p) return p.level >= 110 end },

    { name = "Legend", check = function(p)
        return getSkillLevel(p, game.SKILL_ROYAL_FAME) >= 110
    end },

    { name = "High Priest", check = function(p)
        return getSkillLevel(p, game.SKILL_DIVINE_PRAYERS) >= 110
    end },

    { name = "Saint", check = function(p)
        return getSkillLevel(p, game.SKILL_DIVINE_PRAYERS) >= 110 and getSkillLevel(p, game.SKILL_ROYAL_FAME) >= 110
    end },

    { name = "Inquisitor", check = function(p)
        return getSkillLevel(p, game.SKILL_DIVINE_PRAYERS) >= 110 and getGroupLevel(p, game.SKILLGROUP_PHYSIQUE) >= 110
    end },

    { name = "Device Master", check = function(p)
        return getSkillLevel(p, game.SKILL_MAGIC_DEVICES) >= 110
    end },

    { name = "Archmage", check = function(p)
        return getSkillLevel(p, game.SKILL_WIZARDRY_SPELLS) >= 110 and getSkillLevel(p, game.SKILL_MAGIC_DEVICES) >= 110
    end },

    { name = "Champion", check = function(p)
        return getGroupLevel(p, game.SKILLGROUP_PHYSIQUE) >= 110
    end },

    { name = "Weaponmaster", check = function(p)
        return getSkillLevel(p, game.SKILL_MELEE_CLEAVE) >= 110 and getSkillLevel(p, game.SKILL_MELEE_IMPACT) >= 110 and
               getSkillLevel(p, game.SKILL_MELEE_PIERCE) >= 110 and getSkillLevel(p, game.SKILL_MELEE_SLASH) >= 110
    end },

    { name = "Grandmaster", check = function(p)
        return getSkillLevel(p, game.SKILL_MELEE_CLEAVE) >= 110 and getSkillLevel(p, game.SKILL_MELEE_IMPACT) >= 110 and
               getSkillLevel(p, game.SKILL_MELEE_PIERCE) >= 110 and getSkillLevel(p, game.SKILL_MELEE_SLASH) >= 110 and
               getSkillLevel(p, game.SKILL_PUNCHING) >= 110
    end },

    { name = "Brawler", check = function(p)
        return getSkillLevel(p, game.SKILL_PUNCHING) >= 110
    end },

    { name = "Assassin", check = function(p)
        return getSkillLevel(p, game.SKILL_THROWING) >= 110
    end },

    { name = "Ninja", check = function(p)
        return getSkillLevel(p, game.SKILL_PUNCHING) >= 110 and getSkillLevel(p, game.SKILL_THROWING) >= 110
    end },

    { name = "Archer", check = function(p)
        return getSkillLevel(p, game.SKILL_RANGE_BOW) >= 110
    end },

    { name = "Sniper", check = function(p)
        return getSkillLevel(p, game.SKILL_RANGE_XBOW) >= 110
    end },

    { name = "Slinger", check = function(p)
        return getSkillLevel(p, game.SKILL_RANGE_SLING) >= 110
    end },

    { name = "Ranger", check = function(p)
        return getSkillLevel(p, game.SKILL_RANGE_BOW) >= 110 or getSkillLevel(p, game.SKILL_RANGE_XBOW) >= 110 or
               getSkillLevel(p, game.SKILL_RANGE_SLING) >= 110
    end },

    { name = "Master Ranger", check = function(p)
        return getSkillLevel(p, game.SKILL_RANGE_BOW) >= 110 and getSkillLevel(p, game.SKILL_RANGE_SLING) >= 110 and
               getSkillLevel(p, game.SKILL_RANGE_XBOW) >= 110
    end },

    { name = "Rogue", check = function(p)
        return getSkillLevel(p, game.SKILL_FIND_TRAPS) >= 110 and getSkillLevel(p, game.SKILL_DISARM_TRAPS) >= 110
    end },

--    idea for later, for example if literacy skill would be levelable
--    { name = "Scholar", check = function(p)
--        return getSkillLevel(p, game.SKILL_LITERACY) >= 110
--    end },
}

if is_list_mode then
    local list = ""
    for _, entry in ipairs(rankTable) do
        if entry.check(player) then
            if list == "" then
                list = entry.name
            else
                list = list .. ", " .. entry.name
            end
        end
    end
    if list == "" then
        player:Write("Sorry, you have no ranks.")
    else
        player:Write("Ranks: " .. list)
    end
    return
end

if msg == "" then
    player:SetRank("")
    player:Write("Rank cleared.", game.COLOR_WHITE)
    return
end

local msg_lower = string.lower(msg)
local rank = ""

for _, entry in ipairs(rankTable) do
    if string.lower(entry.name) == msg_lower then
        if entry.check(player) then
            player:SetRank(entry.name)
            player:Write("Rank set to |" .. entry.name .. "|.", game.COLOR_WHITE)
            return
        else
            player:Write("Rank '" .. entry.name .. "' is not available for you.", game.COLOR_RED)
            return
        end
    end
end

player:Write("Unknown rank: " .. msg, game.COLOR_RED)
