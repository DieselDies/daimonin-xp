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

    self.title = "Debug View"
    self.framebuffer = nil
    self.dungeon = nil
    self.drawmodes =
    {
        grid = ffi.new("bool[1]"),
        rooms = ffi.new("bool[1]"),
        graph = ffi.new("bool[1]"),
        corridors = ffi.new("bool[1]"),
        path = ffi.new("bool[1]"),
    }

    self.drawmodes.grid[0] = true

    return self
end

function DebugView:GetDrawModes()
    local modes = {}
    local order = {"grid", "rooms", "graph", "corridors", "path"}

    for _, mode in pairs(order) do
        if self.drawmodes[mode] and self.drawmodes[mode][0] then
            table.insert(modes, mode)
        end
    end

    return modes
end

function DebugView:Update(dungeon)
    if dungeon then
        self.dungeon = dungeon
    end

    if not self.dungeon then
        return
    end

    self.dimensions = imgui.ImVec2_Float(self.dungeon.width, self.dungeon.height)
    self.framebuffer = love.graphics.newCanvas(self.dimensions.x, self.dimensions.y)

    love.graphics.setCanvas(self.framebuffer)
    self.dungeon:Draw(self:GetDrawModes())
    love.graphics.setCanvas()
end

function DebugView:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.Begin("Debug View")

    if imgui.BeginTable("debug layers", 2) then
        imgui.TableNextRow()

        if self.framebuffer then
            local pos = imgui.GetCursorScreenPos()

            imgui.TableSetColumnIndex(0)

            -- TODO: I think the newest version of cimgui-love doesn't require the imgui.love.TextureRef
            imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer), self.dimensions, {0, 0}, {1, 1}, {0, 0, 0, 1})

            if imgui.BeginItemTooltip() then

                pos.x = love.mouse.getX() - pos.x
                pos.y = love.mouse.getY() - pos.y

                local zoom_size = 32
                local zoom_start_x = math.min(math.max(pos.x - zoom_size * 0.5, 0), self.dimensions.x - zoom_size)
                local zoom_start_y = math.min(math.max(pos.y - zoom_size * 0.5, 0), self.dimensions.y - zoom_size)
                local uv0 = imgui.ImVec2_Float(zoom_start_x / self.dimensions.x, zoom_start_y / self.dimensions.y)
                local uv1 = imgui.ImVec2_Float((zoom_start_x + zoom_size) / self.dimensions.x, (zoom_start_y + zoom_size) / self.dimensions.y)
                local zoom = 4

                imgui.ImageWithBg(imgui.love.TextureRef(self.framebuffer), imgui.ImVec2_Float(zoom_size * zoom, zoom_size * zoom), uv0, uv1)
                imgui.Text("Tile: " .. tostring(pos.x) .. ", " .. tostring(pos.y))
                imgui.EndTooltip()
            end
        end

        imgui.TableSetColumnIndex(1)

        if imgui.TreeNodeEx_Str("Debug Layers", nil) then
            if imgui.Checkbox("Tiles", self.drawmodes.grid) then
                self:Update()
            end
            if imgui.Checkbox("Rooms", self.drawmodes.rooms) then
                self:Update()
            end
            if imgui.Checkbox("Graph", self.drawmodes.graph) then
                self:Update()
            end
            if imgui.Checkbox("Corridors", self.drawmodes.corridors) then
                self:Update()
            end
            if imgui.Checkbox("Path", self.drawmodes.path) then
                self:Update()
            end

            imgui.TreePop()
        end

        imgui.EndTable()
    end

    imgui.End()
end
