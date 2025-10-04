require("grid")
require("visual.tile")

function Grid:Draw()
    for x = 1, self.width do
        for y = 1, self.height do
            self.tiles[x][y]:Draw(x + 400, y + 400)
        end
    end
end