local ac = event.activator
local me = event.me

local pinfo = ac:GetPlayerInfo("APARTMENT_INFO")

-- This statement moved up to ensure it takes effect
event.returnvalue = 1

if pinfo == nil then
    me:SayTo(ac,"You don't own an apartment!")
    ac:Write("A strong force teleports you away.", 0)
    ac:SetPosition(9, 18)
else
    pinfo.race = "/planes/human_plane/castle/castle_0101"
    pinfo.last_sp = 15
    pinfo.last_grace = 4
    
    -- Preload map (from disk) then wait. Note that we can't save map object across yield.
    ac:ReadyUniqueMap(pinfo.title)
    coroutine.yield(0.1)
    ac:SetPosition(ac:ReadyUniqueMap(pinfo.title), pinfo.item_level, pinfo.item_quality, game.OVERLAY_FIXED)
end

