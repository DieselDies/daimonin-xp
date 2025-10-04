require("dungeon")
require("visual.room")
require("visual.grid")

function Dungeon:Draw(what)

    for i = 1, #what do
        if what[i] == "grid" then
            self.grid:Draw()
        elseif what[i] == "rooms" then
            for roomid, room in ipairs(self.rooms) do
                room:Draw()
                love.graphics.print(tostring(roomid), room.pos.x + 2 + 400, room.pos.y + 2 + 400)

                if room.start_node then
                    love.graphics.print("S", room.pos.x + 2 + 400, room.pos.y + 14 + 400)
                end

                if room.end_node then
                    love.graphics.print("F", room.pos.x + 2 + 400, room.pos.y + 14 + 400)
                end
            end
        elseif what[i] == "graph" then
            love.graphics.setColor(table.unpack(RDG.Colors.GRAPH))
            if self.graph then
                for _, edge in pairs(self.graph:edges():enumerate()) do
                    love.graphics.line(self.rooms[edge:from()]:GetCenter().x + 400, self.rooms[edge:from()]:GetCenter().y + 400,
                        self.rooms[edge:to()]:GetCenter().x + 400, self.rooms[edge:to()]:GetCenter().y + 400)
                end
            end
        elseif what[i] == "corridors" then
            love.graphics.setColor(table.unpack(RDG.Colors.CORRIDOR))
            for _, room in pairs(self.rooms) do
                for _, corr in pairs(room.corridors) do
                love.graphics.line(corr.p1.x + 400, corr.p1.y + 400,
                                    corr.p2.x + 400, corr.p2.y + 400)
                end
            end
        elseif what[i] == "path" then
            love.graphics.setColor(table.unpack(RDG.Colors.PATH))
            for _, node in pairs(self.path) do
                love.graphics.points(node.x - 0.5 + 400, node.y - 0.5 + 400)
            end
        end
    end
end