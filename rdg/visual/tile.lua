function Tile:Draw(x, y)
    if self.prefab then
        love.graphics.setColor(table.unpack(RDG.Colors.PREFAB))
    elseif self.wall == true then
        love.graphics.setColor(table.unpack(RDG.Colors.WALL))
    elseif self.door == true then
        love.graphics.setColor(table.unpack(RDG.Colors.DOOR))
    elseif self.floor == true then
        local color = {}
        color[1], color[2], color[3] = table.unpack(RDG.Colors.FLOOR)
        color[3] = color[3] - 0.2 * (self.biome.id - 1)
        love.graphics.setColor(color)
    else
        return
    end

    love.graphics.points(x - 0.5, y - 0.5)
end
