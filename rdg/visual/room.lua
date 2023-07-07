require("room")

function Room:Draw()
    love.graphics.setColor(table.unpack(RDG.Colors.ROOM))
    love.graphics.rectangle("line", self.pos.x - 0.5, self.pos.y - 0.5, self.width, self.height)
end