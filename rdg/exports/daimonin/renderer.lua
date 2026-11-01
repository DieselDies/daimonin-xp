require("exports.daimonin.dungeon")
require("exports.daimonin.tile")
require("gamedata")
require("54compat")

local TILE_WIDTH = 24
local TILE_HEIGHT = TILE_WIDTH / 2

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

    if not Game:LoadObjects() then
        print("Cannot create MapRenderer without object data.")
        return nil
    end

    if not Game:LoadImages() then
        print("Cannot create MapRenderer without images.")
        return nil
    end

    if not Game:LoadAutojoin() then
        print("Cannot create MapRenderer without autojoin data.")
        return nil
    end

    return self
end

function MapRenderer:UpdateMap(width, height)
    self.tiles = {}
    self.width = width
    self.height = height
    self.max_x = 0
    self.max_y = 0
    self.min_x = 99999999
    self.min_y = 99999999
end

function MapRenderer:AddObject(x, y, obj)
    if not obj then
        return
    end

    if not self.tiles[x] then
        self.tiles[x] = {}
    end

    if not self.tiles[x][y] then
        self.tiles[x][y] = {}
    end

    if x > self.max_x then
        self.max_x = x
    end

    if y > self.max_y then
        self.max_y = y
    end

    if x < self.min_x then
        self.min_x = x
    end

    if y < self.min_y then
        self.min_y = y
    end

    if Game.objects[obj] ~= nil then
        table.insert(self.tiles[x][y], obj)
    else
        print("Archetype " .. obj .. " not found!")
    end
end

local NORTH = 1
local EAST = 2
local SOUTH = 4
local WEST = 8

local function check_neighbors(renderer, x, y)
    local neighbors = 0

    if renderer.tiles[x] then
        if y < renderer.height and renderer.tiles[x][y + 1] then
            for _, obj in ipairs(renderer.tiles[x][y + 1]) do
                if Game.objects[obj] then
                    if Game.objects[obj].type == 77 or Game.objects[obj] == 20 or Game.objects[obj].type == 23 then
                        neighbors = neighbors + SOUTH
                        break
                    end
                end
            end
        end

        if y > 1 and renderer.tiles[x][y - 1] then
            for _, obj in ipairs(renderer.tiles[x][y - 1]) do
                if Game.objects[obj] then
                    if Game.objects[obj].type == 77 or Game.objects[obj] == 20 or Game.objects[obj].type == 23 then
                        neighbors = neighbors + NORTH
                        break
                    end
                end
            end
        end
    end

    if x < renderer.width and renderer.tiles[x + 1] and renderer.tiles[x + 1][y] then
        for _, obj in ipairs(renderer.tiles[x + 1][y]) do
            if Game.objects[obj] then
                if Game.objects[obj].type == 77 or Game.objects[obj] == 20 or Game.objects[obj].type == 23 then
                    neighbors = neighbors + EAST
                    break
                end
            end
        end
    end

    if x > 1 and renderer.tiles[x - 1] and renderer.tiles[x - 1][y] then
        for _, obj in ipairs(renderer.tiles[x - 1][y]) do
            if Game.objects[obj] then
                if Game.objects[obj].type == 77 or Game.objects[obj] == 20 or Game.objects[obj].type == 23 then
                    neighbors = neighbors + WEST
                    break
                end
            end
        end
    end

    return neighbors
end

function MapRenderer:Autojoin()
    for x, v in pairs(self.tiles) do
        for y, tiles in pairs(v) do
            for index, obj in pairs(tiles) do
                if Game.autojoin_objects[obj] then
                    self.tiles[x][y][index] = Game.autojoin[Game.autojoin_objects[obj]][check_neighbors(self, x, y) + 1]
                end
            end
        end
    end
end

function MapRenderer:GetBounds()
    if not self.tiles then
        return nil
    end

    local min_x, min_y = math.huge, math.huge
    local max_x, max_y = -math.huge, -math.huge

    for x, rows in pairs(self.tiles) do
        for y, tiles in pairs(rows) do
            for _, tile in pairs(tiles) do
                local object = Game.objects[tile]
                local layer = object and tonumber(object.layer)
                local image = object and object.face and Game.images[object.face]

                if image and layer and layer >= 1 and layer <= 7 and layer == math.floor(layer) then
                    local draw_x = math.floor(x * TILE_WIDTH - y * TILE_WIDTH)
                    local draw_y = math.floor(x * TILE_HEIGHT + y * TILE_HEIGHT) - image:getHeight()

                    min_x = math.min(min_x, draw_x)
                    min_y = math.min(min_y, draw_y)
                    max_x = math.max(max_x, draw_x + image:getWidth())
                    max_y = math.max(max_y, draw_y + image:getHeight())
                end
            end
        end
    end

    if min_x == math.huge then
        return nil
    end

    return min_x, min_y, max_x, max_y
end

function MapRenderer.PixelToMap(pixel_x, pixel_y, origin_x, origin_y, scale)
    local render_x = origin_x + pixel_x / scale
    local render_y = origin_y + pixel_y / scale
    local map_x = (render_x / TILE_WIDTH + render_y / TILE_HEIGHT) / 2
    local map_y = (render_y / TILE_HEIGHT - render_x / TILE_WIDTH) / 2

    return map_x, map_y
end

function MapRenderer:Draw(offset_x, offset_y)
    if not self.tiles then
        return
    end

    for layer = 1, 7 do
        for x, v in pairs(self.tiles) do
            for y, tiles in pairs(v) do
                for _, tile in pairs(tiles) do
                    if Game.objects[tile] ~= nil and
                        Game.images[Game.objects[tile].face] ~= nil then

                        if tonumber(Game.objects[tile].layer) == layer then
                            local yoff = Game.images[Game.objects[tile].face]:getHeight()

                            love.graphics.draw(Game.images[Game.objects[tile].face],
                                math.floor(x * TILE_WIDTH - y * TILE_WIDTH) - offset_x,
                                math.floor(x * TILE_HEIGHT + y * TILE_HEIGHT) - yoff - offset_y)
                        end
                    end
                end
            end
        end
    end
end

function Tile:RenderGameView(renderer, x, y)
    if not self.biome then
        return
    end

    if self.floor and self.biome.floors then
        renderer:AddObject(x, y, table.getweighted(self.biome.floors))
    end

    if self.prefab then
        for _, arch in ipairs(self.prefab) do
            local tmp_arch = string.match(arch.def, "arch (%S+)\n")
            renderer:AddObject(x, y, tmp_arch)

            if Game.objects[tmp_arch] and Game.objects[tmp_arch].type == 81 and 
                arch.inv and arch.inv[1] then

                tmp_arch = string.match(arch.inv[1].def, "arch (%S+)\n")
                renderer:AddObject(x, y, tmp_arch)
            end
        end

        return
    end

    if self.wall and self.biome.walls then
        renderer:AddObject(x, y, table.getweighted(self.biome.walls))
    end

    if self.door ~= nil then
        renderer:AddObject(x, y, "door1_locked")
    end

    if self.decor and self.biome.floordecor then
        renderer:AddObject(x, y, table.getweighted(self.biome.floordecor))
    end

    if self.mob and self.biome.monsters then
        local mob = table.getweighted(self.biome.monsters)

        if mob and mob.arch then
            renderer:AddObject(x, y, mob.arch)
        end
    end
end

function Dungeon:RenderGameView(renderer)
    if not renderer then
        return
    end

    renderer:UpdateMap(self.width, self.height)

    for x = 1, self.width do
        for y = 1, self.height do
            self.grid:GetTile(x, y):RenderGameView(renderer, x, y)
        end
    end

    renderer:Autojoin()
end
