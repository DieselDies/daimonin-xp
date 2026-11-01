local imgui = require("cimgui")
local ffi = require("ffi")
require("tools.template")

DebugView = {instances = {}}
DebugView.__index = DebugView

setmetatable(DebugView,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

local function attempt_generation(template, seed)
    local max_attempts = MainMenu.Settings.GenerationAttempts.data[0]
    local attempts = 0
    local dungeon = nil
    local success = false

    if tonumber(seed) then
        seed = tonumber(seed)
        max_attempts = 1
    else
        seed = nil
    end

    for i = 1, max_attempts do
        attempts = attempts + 1
        dungeon = Dungeon.Create(seed, template:ToDungeon())

        if dungeon and dungeon.completed then
            success = true
            break
        else
            if not MainMenu.Settings.RenderFailures.data[0] then
                dungeon = nil
            end
        end

        YieldIfVisual()
    end

    if success then
        print("Successfully generated dungeon in " .. tostring(attempts) .. " attempts.")
    else
        print(tostring(attempts) .. " attempts failed to generate a dungeon.")
    end

    return dungeon
end

function DebugView.new(dungeon_path, seed, test_path, template_path)
    local self = setmetatable({}, DebugView)
    self.__index = self
    self.open = ffi.new("bool[1]", true)
    self.dimensions = imgui.ImVec2_Float(800, 800)
    self.framebuffer = love.graphics.newCanvas(self.dimensions.x, self.dimensions.y)
    self.seed = ffi.new("char[16]", tostring(seed or ""))
    self.test = false
    self.drawmodes =
    {
        grid = ffi.new("bool[1]", true),
        rooms = ffi.new("bool[1]"),
        graph = ffi.new("bool[1]"),
        corridors = ffi.new("bool[1]"),
        path = ffi.new("bool[1]"),
        debug_point = ffi.new("bool[1]"),
        debug_line = ffi.new("bool[1]"),
    }

    if test_path ~= nil then
        local file = loadfile(test_path)()

        if not file then
            print("Unable to load test file: " .. tostring(test_path))
            return nil
        end

        self.test = true
        self.template = Template(file.template)
        self.template:Load(file.definition)
        self:UpdateDungeon()
    else
        local file = loadfile(dungeon_path)()

        if not file then
            print("Unable to load dungeon file: " .. tostring(dungeon_path))
            return nil
        end

        if template_path == nil then
            template_path = "defs.dungeon"
        end

        self.template = Template(template_path)
        self.template:Load(file)
        self.dungeon = nil
        self.seed = ffi.new("char[16]", tostring(seed or ""))
    end

    self.title = self.template:GetName()

    if DebugView.instances[self.title] == nil then
        DebugView.instances[self.title] = 1
    else
        DebugView.instances[self.title] = DebugView.instances[self.title] + 1
        self.title = self.title .. " (" .. tostring(DebugView.instances[self.title]) .. ")"
    end

    table.insert(Widgets, self)
    self.window_id = #Widgets

    return self
end

function DebugView:UpdateDungeon()
    math.randomseed() -- Prevent the previous seed value from influencing future seeds

    if self.test then
        if MainMenu.Settings.SingleThreaded.data[0] then
            self.dungeon = self.template.test(self.template, ffi.string(self.seed))
            self:RedrawDungeon()
        else
            table.insert(AsyncTasks, coroutine.create(
                function()
                    self.dungeon = self.template.test(self.template, ffi.string(self.seed))
                    self:RedrawDungeon()
                end
            ))
        end
    else
        if MainMenu.Settings.SingleThreaded.data[0] then
            self:RedrawDungeon(attempt_generation(self.template, tonumber(ffi.string(self.seed))))
        else
            table.insert(AsyncTasks, coroutine.create(
                function()
                    self:RedrawDungeon(attempt_generation(self.template, tonumber(ffi.string(self.seed))))
                end
            ))
        end
    end
end

function DebugView:GetDrawModes()
    local modes = {}
    local order = {"grid", "rooms", "graph", "corridors", "path", "debug_point", "debug_line"} -- keep debug last

    for _, mode in pairs(order) do
        if self.drawmodes[mode] and self.drawmodes[mode][0] then
            table.insert(modes, mode)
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
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({0, 0}, imgui.ImGuiCond_FirstUseEver)

    imgui.Begin(self.title, self.open)

    if not self.open[0] then
        table.remove(Widgets, self.window_id)
        self = nil
        imgui.End()
        return
    end

    if imgui.BeginTable("debug", 2) then
        imgui.TableSetupColumn("render", imgui.ImGuiTableColumnFlags_WidthFixed, self.dimensions.x)
        imgui.TableSetupColumn("settings", imgui.ImGuiTableColumnFlags_WidthStretch)
        imgui.TableNextRow()

        local texture = imgui.love.TextureRef(self.framebuffer)
        local pos = imgui.GetCursorScreenPos()
        imgui.TableSetColumnIndex(0)

        -- TODO: I think the newest version of cimgui-love doesn't require the imgui.love.TextureRef
        imgui.ImageWithBg(texture, self.dimensions, {0, 0}, {1, 1}, {0, 0, 0, 1})
        if imgui.BeginItemTooltip() then

            pos.x = love.mouse.getX() - pos.x
            pos.y = love.mouse.getY() - pos.y

            local zoom_size = 32
            local zoom_start_x = math.min(math.max(pos.x - zoom_size * 0.5, 0), self.dimensions.x - zoom_size)
            local zoom_start_y = math.min(math.max(pos.y - zoom_size * 0.5, 0), self.dimensions.y - zoom_size)
            local uv0 = imgui.ImVec2_Float(zoom_start_x / self.dimensions.x, zoom_start_y / self.dimensions.y)
            local uv1 = imgui.ImVec2_Float((zoom_start_x + zoom_size) / self.dimensions.x, (zoom_start_y + zoom_size) / self.dimensions.y)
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

        imgui.TableSetColumnIndex(1)

        if imgui.TreeNodeEx_Str("Debug Layers", nil) then
            if imgui.Checkbox("Tiles", self.drawmodes.grid) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Rooms", self.drawmodes.rooms) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Graph", self.drawmodes.graph) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Corridors", self.drawmodes.corridors) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Path", self.drawmodes.path) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Debug point", self.drawmodes.debug_point) then
                self:RedrawDungeon()
            end
            if imgui.Checkbox("Debug line", self.drawmodes.debug_line) then
                self:RedrawDungeon()
            end

            imgui.TreePop()
        end

        if imgui.Button("Generate") then
            DebugLines = {}
            DebugPoints = {}
            self:UpdateDungeon()
        end

        imgui.SameLine()
        imgui.InputText("Seed value", self.seed, 16)
        self.template:Draw()

        imgui.EndTable()
    end

    imgui.End()
end
