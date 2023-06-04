local imgui = require("cimgui")
local ffi = require("ffi")
local tooltip = require("visual.ui.tooltip")

local function process_object(base, object)
    for _, k in pairs(object.order) do
        local v = object[k]

        if Template.setups[v.type] ~= nil then
            Template.setups[v.type](base, k, v)

            if Template.handlers[v.type] ~= nil then
                Template.handlers[v.type](base[k], k, v)
            end
        end

        if v.tooltip ~= nil then
            tooltip(v.tooltip)
        end
    end
end

local function setup_int(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("int[1]")
        base[name][0] = data.default
    end
end

local function process_int(ref, name, data)
    local min = ffi.new("int[1]")
    local max = ffi.new("int[1]")
    local inc = data.increment
    min[0] = data.min
    max[0] = data.max

    imgui.SliderScalar(name, imgui.ImGuiDataType_S16, ref, min, max, "%u")

    -- Snap to the closest proper increment
    ref[0] = math.floor(ref[0] / inc + 0.5) * inc
end

local function setup_int_range(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name].min = ffi.new("int[1]")
        base[name].max = ffi.new("int[1]")
        base[name].min[0] = data.default
        base[name].max[0] = data.default
    end
end

local function process_int_range(ref, name, data)
    imgui.DragIntRange2(name, ref.min, ref.max, 0.05, data.min, data.max, "Min: %d", "Max: %d")
end

local function setup_float(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("float[1]")
        base[name][0] = data.default
    end
end

-- temporarily made non-local for project-specific handlers to use
function process_float(ref, name, data)
    local min = ffi.new("float[1]")
    local max = ffi.new("float[1]")
    min[0] = data.min
    max[0] = data.max

    imgui.SliderScalar(name, imgui.ImGuiDataType_Float, ref, min, max, "%.3f")
end

local function setup_string(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("char[128]")
    end
end

local function process_string(ref, name)
    imgui.InputText(name, ref, 128)
end

-- TODO: Find a clean way to make this work across all projects
local function process_int_input(ref, name)
    imgui.InputText(name, ref, 128, imgui.ImGuiInputTextFlags_CharsDecimal)
end

local function setup_set(base, name, data)
    if base[name] == nil then
        base[name] = {}
    end
end

local function process_set(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        if ref.entries == nil then
            ref.entries = {}
        end

        if imgui.Button("Add") then
            table.insert(ref.entries, {})
        end

        for k, v in pairs(ref.entries) do
            local set_name = tostring(k)

            if v.name ~= nil and v.name[0] ~= nil then
                set_name = "<" .. tostring(k) .. "> " .. ffi.string(v.name) .. "###" .. set_name
            end

            if imgui.TreeNodeEx_Str(set_name) then
                process_object(ref.entries[k], data.template)
                imgui.TreePop()
            end
        end

        imgui.TreePop()
    end
end

local function setup_selection(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("char[128]")
        ffi.copy(base[name], data.default)
    end
end

local function process_selection(ref, name, data, parent)
    if imgui.BeginCombo(name, ref) then
        for _, v in pairs(data.options) do
            local selected = false
            
            if ffi.string(ref) == v then
                selected = true
            end

            if imgui.Selectable_Bool(v, selected) then
                ffi.copy(ref, v)
            end
        end

        imgui.EndCombo()
    end

    process_object(parent, data.extras[ffi.string(ref)])
end

local function setup_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name].temp = ffi.new("char[128]")
    end
end

local function process_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        if data.tooltip ~= nil then
            tooltip(data.tooltip)
        end

        imgui.InputText(name, ref.temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") then
            ref[ffi.string(ref.temp)] = ffi.new("float[1]")
            ref[ffi.string(ref.temp)][0] = 0.0
            ref.temp[0] = 0
        end

        local total = 0
        local num_elements = 0

        for k, v in pairs(ref) do
            if k ~= "temp" then
                process_float(ref[k], k, data)

                if ref[k][0] < 0 then
                    ref[k][0] = 0
                else
                    num_elements = num_elements + 1
                end

                total = total + ref[k][0]
            end
        end

        if total > 1 then
            local excess = (total - 1) / num_elements

            for k, v in pairs(ref) do
                if ref[k][0] > 0 then
                    ref[k][0] = ref[k][0] - excess
                end
            end
        end
        imgui.TreePop()
    end
end

return function(template)
    template.setups["int"] = setup_int
    template.setups["int range"] = setup_int_range
    template.setups["float"] = setup_float
    template.setups["string"] = setup_string
    --setups["int input"] = setup_string
    template.setups["set"] = setup_set
    template.setups["selection"] = setup_selection
    template.setups["distribution"] = setup_distribution
    template.handlers["object"] = process_object
    template.handlers["int"] = process_int
    template.handlers["int range"] = process_int_range
    template.handlers["float"] = process_float
    template.handlers["string"] = process_string
    --handlers["int input"] = process_int_input
    template.handlers["set"] = process_set
    template.handlers["selection"] = process_selection
    template.handlers["distribution"] = process_distribution
end