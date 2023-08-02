require("room")
require("imports." .. format .. ".room")

Feature = {}
Feature.__index = Feature

setmetatable(Feature, 
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function Feature.new(definition, odds)
    local self = setmetatable({}, Feature)
    self.__index = self

    for key, val in pairs(definition) do
        self[key] = val
    end

    self.grid = Room.LoadRoomData("prefab/features/" .. self.file_path)
    self.odds = odds

    if not self.grid then
        print("Failed to load feature: " .. self.file_path)
        return nil
    else
        print("Loaded feature: " .. self.file_path)
    end

    return self
end

function Feature:CheckPlacement(other, other_x, other_y, x, y)
    local width = self.grid.width
    local height = self.grid.height

    if x + width > other.width or y + height > other.height then
        return false
    end

    for i = 1, width do
        for j = 1, height do
            local tile = self.grid:GetTile(i, j)
            local target_tile = other.grid:GetTile(other_x + x + i, other_y + y + j)

            if not target_tile:MatchFeature(tile) then
                return false
            end
        end
    end

    return true
end

function Feature:ExecutePlacement(other, other_x, other_y, x, y)
    local width = self.grid.width
    local height = self.grid.height

    for i = 1, width do
        for j = 1, height do
            local tile = self.grid:GetTile(i, j)
            local target_tile = other.grid:GetTile(other_x + x + i, other_y + y + j)

            target_tile.prefab = tile.prefab
            target_tile.blocked = tile.blocked
        end
    end
end