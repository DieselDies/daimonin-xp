local imgui = require("cimgui")
local ffi = require("ffi")
require("visual.ui.debugview")
require("visual.ui.mapview")
require("tools.template")

ProjectView = {instances = {}}
ProjectView.__index = ProjectView

setmetatable(ProjectView,
{
    __call = function(w, ...)
        return w.new(...)
    end,
})

local function attempt_generation(self, seed)
    local max_attempts = MainMenu.Settings.GenerationAttempts.data[0]
    local attempts = 0
    local success = false

    if tonumber(seed) then
        seed = tonumber(seed)
        max_attempts = 1
    else
        seed = nil
    end

    for i = 1, max_attempts do
        attempts = attempts + 1
        self.dungeon = Dungeon.Create(seed, self.template:ToDungeon())

        if self.dungeon and (
            self.dungeon.completed or MainMenu.Settings.RenderFailures.data[0]
        ) then
            self:RedrawDungeon(self.dungeon)
        end

        if self.dungeon and self.dungeon.completed then
            success = true
            break
        end

        YieldIfVisual()
    end

    if success then
        print("Successfully generated dungeon in " .. tostring(attempts) .. " attempts.")
    else
        print(tostring(attempts) .. " attempts failed to generate a dungeon.")
    end

    return self.dungeon
end

function ProjectView.new(project, test_path, seed)
    assert(test_path or project, "ProjectView.new(): ProjectView must have either a test or project!")

    local self = setmetatable({}, ProjectView)
    self.__index = self
    self.open = ffi.new("bool[1]", true)
    self.debugview = DebugView()
    self.mapview = MapView(MapRenderer())
    self.seed = ffi.new("char[16]", tostring(seed or ""))
    self.test = false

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
        self.project = project
        self.template = project.template
        self.seed = ffi.new("char[16]", tostring(seed or ""))
    end

    self.title = self.template:GetName()

    if ProjectView.instances[self.title] == nil then
        ProjectView.instances[self.title] = 1
    else
        ProjectView.instances[self.title] = ProjectView.instances[self.title] + 1
        self.title = self.title .. " (" .. tostring(ProjectView.instances[self.title]) .. ")"
    end

    table.insert(Widgets, self)

    return self
end

function ProjectView:UpdateDungeon()
    math.randomseed() -- Prevent the previous seed value from influencing future seeds

    if self.test then
        if MainMenu.Settings.SingleThreaded.data[0] then
            self:RedrawDungeon(self.template.test(self.template, ffi.string(self.seed)))
        else
            table.insert(AsyncTasks, coroutine.create(
                function()
                    self:RedrawDungeon(self.template.test(self.template, ffi.string(self.seed)))
                end
            ))
        end
    else
        if MainMenu.Settings.SingleThreaded.data[0] then
            attempt_generation(self, tonumber(ffi.string(self.seed)))
        else
            table.insert(AsyncTasks, coroutine.create(
                function()
                    attempt_generation(self, tonumber(ffi.string(self.seed)))
                end
            ))
        end
    end
end

function ProjectView:RedrawDungeon(dungeon)
    self.debugview:RedrawDungeon(dungeon)
    self.mapview:Update(dungeon)
end

function ProjectView:Draw()
    imgui.SetNextWindowPos({0, 0}, imgui.ImGuiCond_FirstUseEver)
    imgui.SetNextWindowSize({0, 0}, imgui.ImGuiCond_FirstUseEver)

    imgui.Begin(self.title, self.open, imgui.ImGuiWindowFlags_MenuBar)

    if not self.open[0] then
        self:Close()
        return
    end

    if imgui.BeginMenuBar() then
        if imgui.BeginMenu("File") then
            if self.project then
                if imgui.MenuItem_Bool("Save") then
                    if not self.project.filename then
                        SaveDialog(self.project)
                    else
                        self.project:Save()
                    end
                end

                if imgui.MenuItem_Bool("Export") then
                    if not self.dungeon then
                        print("Cannot export a dungeon until a generation has been made!")
                    else
                        self.dungeon:Export("generated", 1)
                        print("Exported dungeon to: generated/")
                    end
                end
            end

            if imgui.MenuItem_Bool("Close") then
                self.open[0] = false;
            end

            imgui.EndMenu()
        end
        imgui.EndMenuBar()
    end

    if imgui.BeginTable("project view", 2) then
        imgui.TableSetupColumn("views", imgui.ImGuiTableColumnFlags_WidthFixed, self.debugview.dimensions.x)
        imgui.TableSetupColumn("settings", imgui.ImGuiTableColumnFlags_WidthStretch)
        imgui.TableNextRow()
        imgui.TableSetColumnIndex(0)

        if imgui.BeginTabBar("project views") then
            if imgui.BeginTabItem("Debug View") then
                self.debugview:Draw()
                imgui.EndTabItem()
            end

            if imgui.BeginTabItem("Map View") then
                self.mapview:Draw()
                imgui.EndTabItem()
            end

            imgui.EndTabBar()
        end

        imgui.TableSetColumnIndex(1)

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

function ProjectView:Close()
    -- TODO: Add unsaved changes prompt here

    for index, widget in ipairs(Widgets) do
        if widget == self then
            table.remove(Widgets, index)
            break
        end
    end

    imgui.End()
end