local imgui = require("cimgui")
local ffi = require("ffi")

DebugView = {}
DebugView.__index = DebugView

setmetatable(DebugView,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

function DebugView.new()
    local self = setmetatable({}, DebugView)
    self.__index = self
    self.dimensions = imgui.ImVec2_Float(600, 600)
    self.framebuffer = love.graphics.newCanvas(self.dimensions.x, self.dimensions.y)
    self.drawmodes =
    {
        {
            mode = "grid",
            text = "Tiles",
            value = ffi.new("bool[1]", true),
        },
        {
            mode = "rooms",
            text = "Rooms",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "graph",
            text = "Graph",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "corridors",
            text = "Corridors",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "path",
            text = "Path",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "areas",
            text = "Areas",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "debug_point",
            text = "Debug point",
            value = ffi.new("bool[1]"),
        },
        {
            mode = "debug_line",
            text = "Debug line",
            value = ffi.new("bool[1]"),
        },
    }

    return self
end

function DebugView:GetDrawModes()
    local modes = {}

    for _, drawmode in ipairs(self.drawmodes) do
        if drawmode.value[0] then
            table.insert(modes, drawmode.mode)
        end
    end

    return modes
end

function DebugView:RedrawDungeon(dungeon)
    if dungeon then
        self.dungeon = dungeon
    end

    if not self.dungeon then
        return
    end

    love.graphics.setCanvas(self.framebuffer)
    love.graphics.clear()
    self.dungeon:Draw(self:GetDrawModes())
    love.graphics.setCanvas()
end

function DebugView:Draw()
    local texture = imgui.love.TextureRef(self.framebuffer)
    local pos = imgui.GetCursorScreenPos()

    -- TODO: I think the newest version of cimgui-love doesn't require the imgui.love.TextureRef
    imgui.ImageWithBg(texture, self.dimensions, {0, 0}, {1, 1}, {0, 0, 0, 1})
    if imgui.BeginItemTooltip() then
        pos.x = love.mouse.getX() - pos.x
        pos.y = love.mouse.getY() - pos.y

        local zoom_size = 32
        local zoom_start_x = math.min(math.max(pos.x - zoom_size * 0.5, 0), self.dimensions.x - zoom_size)
        local zoom_start_y = math.min(math.max(pos.y - zoom_size * 0.5, 0), self.dimensions.y - zoom_size)
        local uv0 = imgui.ImVec2_Float(zoom_start_x / self.dimensions.x, zoom_start_y / self.dimensions.y)
        local uv1 = imgui.ImVec2_Float(
            (zoom_start_x + zoom_size) / self.dimensions.x,
            (zoom_start_y + zoom_size) / self.dimensions.y
        )
        local zoom = 4

        imgui.ImageWithBg(texture, imgui.ImVec2_Float(zoom_size * zoom, zoom_size * zoom), uv0, uv1)
        imgui.Text("Tile: " .. tostring(pos.x) .. ", " .. tostring(pos.y))

        local dl = imgui.GetWindowDrawList()
        local center = {x = love.mouse.getX(), y = love.mouse.getY()}
        center.x = center.x + 93
        center.y = center.y + 78
        dl.AddRectFilled(dl, center, {center.x + zoom, center.y + zoom}, 2147483647, 0)

        imgui.EndTooltip()
    end

    if imgui.TreeNodeEx_Str("Debug Layers", nil) then
        if imgui.BeginTable("debug layers", 2) then
            imgui.TableSetupColumn("left")
            imgui.TableSetupColumn("right")
            imgui.TableNextRow()
            imgui.TableSetColumnIndex(0)

            for i, drawmode in ipairs(self.drawmodes) do
                if i == math.ceil(#self.drawmodes / 2) + 1 then
                    imgui.TableSetColumnIndex(1)
                end

                if imgui.Checkbox(drawmode.text, drawmode.value) then
                    self:RedrawDungeon()
                end
            end

            imgui.EndTable()
        end

        imgui.TreePop()
    end
end

return DebugView
