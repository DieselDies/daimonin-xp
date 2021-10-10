-------------------------------------------------------------------------------
-- buff_mob.lua | Utility
--
-- For every 10 tiers, 1 random buff is applied at up to 10x strength. This
-- could result in, for example, a tier 15 map buffing a mob's health twice;
-- once at 10x strength and once at 4x strength (tier 1 is not buffed)
-------------------------------------------------------------------------------

local list = 
{
    "health",
    "damage"
}

function buff_mob(npc, tier)
    if tier == 1 then
        return
    end

    local num_buffs = math.ceil(tier / 10)

    for i = 1, num_buffs do
        local which = list[math.random(1, table.getn(list))]
        require("/random/scripts/buffs/" .. which)
        buff(npc, tier)
    end
end