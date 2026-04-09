-- called by player commands: /rank and /ranks
-- where ranks leads to list mode and rank is set/unset

local player = event.me
local msg = event.message
local is_list_mode = (event.parameter1 == 1)

local rankTable =
{
    {
        name = "Sir",
        check = function(p)
            if not p.f_is_male then return false end
            local _, qstat = p:GetQuest("Knight Denagog")
            return qstat == game.QSTAT_DONE
        end
    },
    {
        name = "Dame",
        check = function(p)
            if not p.f_is_female then return false end
            local _, qstat = p:GetQuest("Knight Denagog")
            return qstat == game.QSTAT_DONE
        end
    },
    {
        name = "Noob",
        check = function(p) return p.level < 10 end
    },
    {
        name = "Veteran",
        check = function(p) return p.level >= 110 end
    },
    {
        name = "Legend",
        check = function(p)
            local fame = p:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
            if not fame or fame.level < 110 then return false end
            return true
        end
    }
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
