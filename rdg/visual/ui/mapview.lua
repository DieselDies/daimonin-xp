local imgui = require("cimgui")
local ffi = require("ffi")
require("gamedata")

MapView = {}
MapView.__index = MapView

setmetatable(MapView,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function MapView.new(renderer)
    local self = setmetatable({}, MapView)
    self.__index = self

    self.title = "Map View"
    self.framebuffer = nil
    self.dungeon = nil
    self.renderer = renderer
    self.zoom = ffi.new("int[1]")
    self.preview_width = ffi.new("int[1]")
    self.preview_height = ffi.new("int[1]")

    self.preview_width[0] = 500
    self.preview_height[0] = 375

    self.zoom[0] = 4

    return self
end

function MapView:Update(dungeon)
    if dungeon then
        self.dungeon = dungeon
    end

    if not self.dungeon then
        return
    end

    self.dungeon:RenderGameView(self.renderer)
    local side_len = math.max(self.renderer.max_x - self.renderer.min_x, self.renderer.max_y - self.renderer.min_y)
    self.dimensions = imgui.ImVec2_Float(96 * side_len, 48 * side_len)
    self.framebuffer = love.graphics.newCanvas(self.dimensions.x, self.dimensions.y)

    love.graphics.setCanvas(self.framebuffer)
    self.renderer:Draw(self.dimensions.x, self.dimensions.y)
    love.graphics.setCanvas()
end

function MapView:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Map View")

    if imgui.BeginTable("map layers", 2) then
        imgui.TableNextRow()

        if self.framebuffer then
            local pos = imgui.GetCursorScreenPos()

            imgui.TableSetColumnIndex(0)

            -- TODO: I think the newest version of cimgui-love doesn't require the imgui.love.TextureRef
            imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer), {self.preview_width[0], self.preview_height[0]}, {0, 0}, {1, 1}, {0, 0, 0, 1})

            if imgui.BeginItemTooltip() then
                pos.x = love.mouse.getX() - pos.x
                pos.y = love.mouse.getY() - pos.y

                local zoom_size = 32
                local zoom_start_x = math.min(math.max(pos.x - zoom_size * 0.5, 0), self.preview_width[0] - zoom_size)
                local zoom_start_y = math.min(math.max(pos.y - zoom_size * 0.5, 0), self.preview_height[0] - zoom_size)
                local uv0 = imgui.ImVec2_Float(zoom_start_x / self.preview_width[0], zoom_start_y / self.preview_height[0])
                local uv1 = imgui.ImVec2_Float((zoom_start_x + zoom_size) / self.preview_width[0], (zoom_start_y + zoom_size) / self.preview_height[0])

                imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer), imgui.ImVec2_Float(zoom_size * self.zoom[0], zoom_size * self.zoom[0]), uv0, uv1)
                imgui.Text("Tile: " .. tostring(pos.x) .. ", " .. tostring(pos.y))
                imgui.EndTooltip()
            end
        end

        imgui.TableSetColumnIndex(1)

        if imgui.InputInt("Preview width", self.preview_width, 100) then
            self.preview_height[0] = self.preview_width[0] * 0.75
        end
        imgui.InputInt("Zoom", self.zoom, 2)

        if imgui.TreeNodeEx_Str("Map Layers", nil) then
            imgui.Text("Dummy")
            -- if imgui.Checkbox("Tiles", self.drawmodes.grid) then
            --     self:Update()
            -- end

            imgui.TreePop()
        end

        imgui.EndTable()
    end

    imgui.End()
end
