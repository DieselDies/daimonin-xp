require("room")

function Room:Draw()
    love.graphics.setColor(table.unpack(RDG.Colors.FLOOR))
    love.graphics.rectangle("line", self.pos.x - 0.5, self.pos.y - 0.5, self.width + 1, self.height + 1)
    love.graphics.setColor(table.unpack(RDG.Colors.CONNECTION))
end