function Tile:Draw(x, y)
    if self.prefab then
        love.graphics.setColor(table.unpack(RDG.Colors.PREFAB))
    elseif self.wall == true then
        love.graphics.setColor(table.unpack(RDG.Colors.WALL))
    elseif self.door == true then
        love.graphics.setColor(table.unpack(RDG.Colors.DOOR))
    elseif self.floor == true then
        love.graphics.setColor(table.unpack(RDG.Colors.FLOOR))
    else
        return
    end

    love.graphics.points(x - 0.5, y - 0.5)
end
