require("dungeon")
require("visual.room")
require("visual.grid")

function Dungeon:Draw(what)

    for i = 1, #what do
        if what[i] == "grid" then
            self.grid:Draw()
        elseif what[i] == "rooms" then
            for i, room in ipairs(self.rooms) do
                room:Draw()
                love.graphics.print(tostring(i), room.pos.x + 2, room.pos.y + 2)

                if room.start_node then
                    love.graphics.print("S", room.pos.x + 2, room.pos.y + 14)
                end

                if room.end_node then
                    love.graphics.print("F", room.pos.x + 2, room.pos.y + 14)
                end
            end
        elseif what[i] == "triangles" then
            love.graphics.setColor(table.unpack(RDG.Colors.TRIANGLES))
            for _, node in ipairs(self.triangles) do
                love.graphics.line(node.p1.x, node.p1.y, node.p2.x, node.p2.y, node.p3.x, node.p3.y)
            end
        elseif what[i] == "mst" then
            love.graphics.setColor(table.unpack(RDG.Colors.MST))

            for i = 0, self.mst.path:size() - 1 do
                local e = self.mst.path:get(i)
                love.graphics.line(self.nodes[e:from()].x, self.nodes[e:from()].y,
                     self.nodes[e:to()].x, self.nodes[e:to()].y)
            end
        elseif what[i] == "mstgraph" then
            love.graphics.setColor(table.unpack(RDG.Colors.CONNECTION))
            for _, edge in pairs(self.mst_graph:edges():enumerate()) do
                love.graphics.line(self.nodes[edge:from()].x, self.nodes[edge:from()].y, 
                    self.nodes[edge:to()].x, self.nodes[edge:to()].y)
            end
        elseif what[i] == "finalgraph" then
            love.graphics.setColor(table.unpack(RDG.Colors.CONNECTION))
            for _, edge in pairs(self.final_graph:edges():enumerate()) do
                love.graphics.line(self.nodes[edge:from()].x, self.nodes[edge:from()].y, 
                    self.nodes[edge:to()].x, self.nodes[edge:to()].y)
            end
        elseif what[i] == "corridors" then
            love.graphics.setColor(table.unpack(RDG.Colors.CORRIDOR))
            for roomid, room in ipairs(self.rooms) do
                for other, corridor in pairs(room.connections) do
                    local source_x1 = corridor[1].x
                    local source_y1 = corridor[1].y
                    local source_x2 = corridor[2].x
                    local source_y2 = corridor[2].y
                    local dest_x1 = self.rooms[other].connections[roomid][1].x
                    local dest_y1 = self.rooms[other].connections[roomid][1].y
                    local dest_x2 = self.rooms[other].connections[roomid][2].x
                    local dest_y2 = self.rooms[other].connections[roomid][2].y


                    love.graphics.line(source_x1, source_y1, dest_x1, dest_y1)
                    love.graphics.line(source_x2, source_y2, dest_x2, dest_y2)
                end
            end
        elseif what[i] == "path" then
            love.graphics.setColor(table.unpack(RDG.Colors.PATH))
            for _, node in pairs(self.path) do
                love.graphics.points(node.x - 0.5, node.y - 0.5)
            end
        end
    end
end