function Tile:Draw(x, y)
    if self.prefab then
        if self.connector == "connectable" then
            love.graphics.setColor(table.unpack(RDG.Colors.PREFAB_CONNECTABLE))
        elseif self.connector == "connectable_wall" then
            love.graphics.setColor(table.unpack(RDG.Colors.PREFAB_CONNECTABLE_WALL))
        elseif self.connector == "noconnect" then
            love.graphics.setColor(table.unpack(RDG.Colors.PREFAB_NOCONNECT))
        else
            love.graphics.setColor(table.unpack(RDG.Colors.PREFAB))
        end
    elseif self.wall == true then
        love.graphics.setColor(table.unpack(RDG.Colors.WALL))
    elseif self.door == true then
        love.graphics.setColor(table.unpack(RDG.Colors.DOOR))
    elseif self.floor == true then
        love.graphics.setColor(table.unpack(RDG.Colors.FLOOR))
    else
        return
    end

    love.graphics.points(x, y)
end
