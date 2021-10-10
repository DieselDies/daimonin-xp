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
                love.graphics.setColor(0, 1, 0, 1)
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
            love.graphics.setColor(table.unpack(RDG.Colors.CONNECTION))
            for _, corr in ipairs(self.corridors) do
                love.graphics.line(corr.edge.p1.x, corr.edge.p1.y, corr.edge.p2.x, corr.edge.p2.y)
            end
        end
    end
end