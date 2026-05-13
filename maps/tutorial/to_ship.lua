-- triggered by wake_up.lua and angel.lua
-- script removes ALL "weightless cloud in your dream" objects and teleports to ship

local function removeClouds(object)
    if object.inventory then
        local obj = object.inventory
        repeat
            local below = obj.below
            if obj.f_sys_object == false then

                if obj.inventory ~= nil then
                    removeClouds(obj)
                else
                    if obj.name == "weightless cloud" and obj.title == "in your dream" then
                        obj:Remove()
                    end
                end
            end
            obj = below
        until(obj == nil)
    end
end

function wake_up(player)
    removeClouds(player)

    local map = player.map:ReadyInheritedMap("/planes/human_plane/castle/guildhall/ship_interior_0000")
    player:SetPosition(map, 15, 7, game.OVERLAY_FIXED)
end
