local player = event.activator
local pinfo = player:GetPlayerInfo("APARTMENT_INFO")
if pinfo == nil or
    pinfo.race == nil or
    pinfo.race == "" then
    player:SetPosition(game:ReadyMap("/emergency"), 0, 0)
else
    player:SetPosition(game:ReadyMap(pinfo.race), pinfo.last_sp, pinfo.last_grace, game.OVERLAY_FIXED)
end
event.returnvalue = 1
