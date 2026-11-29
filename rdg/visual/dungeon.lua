require("dungeon")
require("visual.room")
require("visual.grid")

function Dungeon:Draw(what)
    love.graphics.setColor(1,1,1,1)
    love.graphics.line(0, 0, self.width, 0)
    love.graphics.line(0,0,0,self.height)
    love.graphics.line(0, self.height, self.width, self.height)
    love.graphics.line(self.width,0,self.width,self.height)

    for i = 1, #what do
        if what[i] == "grid" then
            self.grid:Draw()
        elseif what[i] == "rooms" then
            for roomid, room in ipairs(self.rooms) do
                room:Draw()
                love.graphics.print(tostring(roomid), room.pos.x + 2, room.pos.y + 2)

                if room.start_node then
                    love.graphics.print("S", room.pos.x + 2, room.pos.y + 14)
                end

                if room.end_node then
                    love.graphics.print("F", room.pos.x + 2, room.pos.y + 14)
                end
            end
        elseif what[i] == "graph" then
            love.graphics.setColor(table.unpack(RDG.Colors.GRAPH))
            if self.graph then
                for _, edge in pairs(self.graph:edges():enumerate()) do
                    love.graphics.line(self.rooms[edge:from()]:GetCenter().x, self.rooms[edge:from()]:GetCenter().y,
                        self.rooms[edge:to()]:GetCenter().x, self.rooms[edge:to()]:GetCenter().y)
                end
            end
        elseif what[i] == "corridors" then
            love.graphics.setColor(table.unpack(RDG.Colors.CORRIDOR))
            for _, room in pairs(self.rooms) do
                for _, corr in pairs(room.corridors) do
                    love.graphics.line(corr.p1.x, corr.p1.y, corr.p2.x, corr.p2.y)
                end
            end
        elseif what[i] == "path" then
            love.graphics.setColor(table.unpack(RDG.Colors.PATH))
            for _, node in pairs(self.path) do
                love.graphics.points(node.x - 0.5, node.y - 0.5)
            end
        elseif what[i] == "areas" then
            for name, area in pairs(self.areas) do
                if area.pos then
                    love.graphics.setColor({math.random(), math.random(), math.random()})
                    love.graphics.rectangle("line", area.pos.x - 0.5, area.pos.y - 0.5, area.width, area.height)
                    love.graphics.print(name, area.pos.x, area.pos.y)
                end
            end
        elseif what[i] == "debug_point" then
            love.graphics.setColor(table.unpack(RDG.Colors.DEBUG))
            for _, pt in pairs(DebugPoints) do
                love.graphics.points(pt.x - 0.5, pt.y - 0.5)
            end
        elseif what[i] == "debug_line" then
            love.graphics.setColor(table.unpack(RDG.Colors.DEBUG))

            for l, line in pairs(DebugLines) do
                if l % 4 == 1 then
                    love.graphics.setColor({math.random(), math.random(), math.random()})
                end

                love.graphics.line(line[1].x - 0.5, line[1].y - 0.5, line[2].x - 0.5, line[2].y - 0.5)
            end
        end
    end
end