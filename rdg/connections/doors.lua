return function(walls_removed)
    if not walls_removed then
        return
    end

    for _, side in ipairs({"self", "other"}) do
        local removed = walls_removed[side]

        if #removed > 0 and #removed < 3 then
            for _, tile in ipairs(removed) do
                tile.door = true
            end
        end
    end
end
