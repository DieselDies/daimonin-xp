require("exports.daimonin.dungeon")
require("exports.daimonin.tile")
require("arch_parser")
require("54compat")

MapRenderer = {}
MapRenderer.__index = MapRenderer

setmetatable(MapRenderer,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function MapRenderer.new()
    local self = setmetatable({}, MapRenderer)
    self.__index = self

    self.width = 24
    self.height = 24
    self.zoom = 1
    self.offset_x = 0
    self.offset_y = 0

    return self
end

function MapRenderer:UpdateMap(width, height)
    self.tiles = {}
    self.width = width
    self.height = height
    self.canvas_width = math.ceil(math.sqrt(self.width * self.width + self.height * self.height) * 24)
    self.canvas_height = math.ceil(math.sqrt(self.width * self.width + self.height * self.height) * 24)
    self.framebuffer = nil

    for x = 1, width do
        self.tiles[x] = {}
        for y = 1, height do
            self.tiles[x][y] = {}
        end
    end
end

function MapRenderer:AddArch(x, y, arch)
    if not self.tiles[x] or not self.tiles[x][y] or not arch then
        return
    end

    if Archetypes[arch] ~= nil then
        table.insert(self.tiles[x][y], arch)
    else
        print("Archetype " .. arch .. " not found!")
    end
end

local NORTH = 1
local EAST = 2
local SOUTH = 4
local WEST = 8

local function check_neighbors(renderer, x, y)
    local neighbors = 0

    if y < renderer.height and renderer.tiles[x][y + 1] then
        for _, arch in ipairs(renderer.tiles[x][y + 1]) do
            if Archetypes[arch] and Archetypes[arch].type == 77 then
                neighbors = neighbors + SOUTH
                break
            end
        end
    end

    if x < renderer.width and renderer.tiles[x + 1][y] then
        for _, arch in ipairs(renderer.tiles[x + 1][y]) do
            if Archetypes[arch] and Archetypes[arch].type == 77 then
                neighbors = neighbors + EAST
                break
            end
        end
    end

    if y > 1 and renderer.tiles[x][y - 1] then
        for _, arch in ipairs(renderer.tiles[x][y - 1]) do
            if Archetypes[arch] and Archetypes[arch].type == 77 then
                neighbors = neighbors + NORTH
                break
            end
        end
    end

    if x > 1 and renderer.tiles[x - 1][y] then
        for _, arch in ipairs(renderer.tiles[x - 1][y]) do
            if Archetypes[arch] and Archetypes[arch].type == 77 then
                neighbors = neighbors + WEST
                break
            end
        end
    end

    return neighbors
end

function MapRenderer:Autojoin()
    for x = 1, #self.tiles do
        for y = 1, #self.tiles[x] do
            for index, arch in ipairs(self.tiles[x][y]) do
                if AutojoinArches[arch] then
                    self.tiles[x][y][index] = Autojoin[AutojoinArches[arch]][check_neighbors(self, x, y) + 1]
                end
            end
        end
    end
end

function MapRenderer:Draw()
    if not self.tiles then
        return
    end

    if self.framebuffer == nil then
        self.framebuffer = love.graphics.newCanvas(self.canvas_width, self.canvas_height)
        love.graphics.setCanvas(self.framebuffer)

        for layer = 1, 7 do
            for x = 1, self.width do
                for y = 1, self.height do
                    for i = 1, #self.tiles[x][y] do
                        if Archetypes[self.tiles[x][y][i]] ~= nil and 
                            Images[Archetypes[self.tiles[x][y][i]].face] ~= nil then

                            if tonumber(Archetypes[self.tiles[x][y][i]].layer) == layer then
                                local yoff = Images[Archetypes[self.tiles[x][y][i]].face]:getHeight()

                                love.graphics.draw(Images[Archetypes[self.tiles[x][y][i]].face], 
                                    math.floor(x * 24 - y * 24 + self.canvas_width / 2) + 500,
                                    math.floor(x * 12 + y * 12 + self.canvas_height / 2) - 2000 - yoff)
                            end
                        end
                    end
                end
            end
        end

        love.graphics.setCanvas()
    end

    local scale = math.min(love.graphics.getWidth() / self.canvas_width,
        love.graphics.getHeight() / self.canvas_height) * self.zoom
    love.graphics.draw(self.framebuffer, 0 + self.offset_x,
        10 + self.offset_y, 0, scale, scale)
end

function Tile:RenderGameView(renderer, x, y)
    if not self.biome then
        return
    end

    if self.floor and self.biome.floors then
        renderer:AddArch(x, y, table.getweighted(self.biome.floors))
    end

    if self.prefab then
        for _, arch in ipairs(self.prefab) do
            local tmp_arch = string.match(arch.def, "arch (%S+)\n")
            renderer:AddArch(x, y, tmp_arch)

            if Archetypes[tmp_arch] and Archetypes[tmp_arch].type == 81 and 
                arch.inv and arch.inv[1] then

                tmp_arch = string.match(arch.inv[1].def, "arch (%S+)\n")
                renderer:AddArch(x, y, tmp_arch)
            end
        end

        return
    end

    if self.wall and self.biome.walls then
        renderer:AddArch(x, y, table.getweighted(self.biome.walls))
    end

    if self.door ~= nil then
        renderer:AddArch(x, y, "door1_locked")
    end

    if self.decor and self.biome.floordecor then
        renderer:AddArch(x, y, table.getweighted(self.biome.floordecor))
    end

    if self.mob and self.biome.monsters then
        local mob = table.getweighted(self.biome.monsters)

        if mob and mob.arch then
            renderer:AddArch(x, y, mob.arch)
        end
    end
end

function Dungeon:RenderGameView(renderer)
    if not renderer then
        return
    end

    self.framebuffer = nil
    renderer:UpdateMap(self.width, self.height)

    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x, y):RenderGameView(renderer, x, y)
        end
    end

    renderer:Autojoin()
end
