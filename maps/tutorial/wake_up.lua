-- triggered by magic ear
-- player must say 'wake up' to skip the tutorial

local player = event.activator
local msg = event.message

require("/tutorial/to_ship.lua")

if event.message ~= "wake up" then
    return
end

wake_up(player)
