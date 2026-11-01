local imgui = require("cimgui")
local ffi = require("ffi")
require("gamedata")

local ZOOM_TOOLTIP_SIZE = 128

MapView = {}
MapView.__index = MapView

local RENDER_SIZE = 600

setmetatable(MapView,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function MapView.new(renderer)
    assert(renderer, "MapView.new(): MapRenderer is required")

    local self = setmetatable({}, MapView)
    self.__index = self

    self.dungeon = nil
    self.renderer = renderer
    self.zoom = ffi.new("int[1]", 1)
    self.framebuffer = nil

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
    local min_x, min_y, max_x, max_y = self.renderer:GetBounds()
    local width = min_x and max_x - min_x
    local height = min_y and max_y - min_y

    if not width or not height or width <= 0 or height <= 0 then
        self.framebuffer = nil
        return
    end

    local texture_limit = math.min(love.graphics.getSystemLimits().texturesize or 32767, 32767)
    local scale = math.min(1, texture_limit / width, texture_limit / height)
    local framebuffer_width = math.max(1, math.ceil(width * scale))
    local framebuffer_height = math.max(1, math.ceil(height * scale))
    self.render_scale = scale
    self.render_origin_x = min_x
    self.render_origin_y = min_y

    if not self.framebuffer or self.framebuffer:getWidth() ~= framebuffer_width
        or self.framebuffer:getHeight() ~= framebuffer_height then
        self.framebuffer = love.graphics.newCanvas(framebuffer_width, framebuffer_height)
    end

    love.graphics.setCanvas(self.framebuffer)
    love.graphics.push("all")
    love.graphics.clear()
    love.graphics.scale(scale)
    love.graphics.setColor(1, 1, 1, 1)
    self.renderer:Draw(min_x, min_y)
    love.graphics.pop()
    love.graphics.setCanvas()
end

function MapView:Draw()
    if self.framebuffer then
        local aspect_ratio = self.framebuffer:getWidth() / self.framebuffer:getHeight()
        local image_width = math.min(RENDER_SIZE, RENDER_SIZE * aspect_ratio)
        local image_height = image_width / aspect_ratio
        local pos = imgui.GetCursorScreenPos()

        -- TODO: I think the newest version of cimgui-love doesn't require the imgui.love.TextureRef
        imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer),
            {image_width, image_height}, {0, 0}, {1, 1}, {0, 0, 0, 1})

        if imgui.BeginItemTooltip() then
            local mouse_x = love.mouse.getX() - pos.x
            local mouse_y = love.mouse.getY() - pos.y
            pos.x = mouse_x / image_width
            pos.y = mouse_y / image_height
            local map_x, map_y = MapRenderer.PixelToMap(
                pos.x * self.framebuffer:getWidth(),
                pos.y * self.framebuffer:getHeight(),
                self.render_origin_x,
                self.render_origin_y,
                self.render_scale
            )

            local zoom_size = math.min(
                ZOOM_TOOLTIP_SIZE * 2 / self.zoom[0] / self.framebuffer:getWidth(),
                ZOOM_TOOLTIP_SIZE * 2 / self.zoom[0] / self.framebuffer:getHeight(),
                1
            )
            local uv0_x = math.max(0, math.min(pos.x - zoom_size * 0.5, 1 - zoom_size))
            local uv0_y = math.max(0, math.min(pos.y - zoom_size * 0.5, 1 - zoom_size))
            local uv0 = imgui.ImVec2_Float(uv0_x, uv0_y)
            local uv1 = imgui.ImVec2_Float(uv0_x + zoom_size, uv0_y + zoom_size)

            imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer),
                imgui.ImVec2_Float(ZOOM_TOOLTIP_SIZE, ZOOM_TOOLTIP_SIZE), uv0, uv1)
            imgui.Text(string.format("Map: %.2f, %.2f", map_x, map_y))
            imgui.EndTooltip()
        end
    end

    if imgui.InputInt("Zoom", self.zoom) then
        self.zoom[0] = math.max(self.zoom[0], 1)
    end
end

return MapView
