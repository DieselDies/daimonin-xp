local imgui = require("cimgui")
local ffi = require("ffi")
local tooltip = require("visual.ui.tooltip")
tabcount = 0

function tab(str)
    for i = 1, tabcount do
        str = str .. "    "
    end

    return str
end

local function process_object(base, object)
    if object.order then
        for _, k in pairs(object.order) do
            local v = object[k]

            if v then
                if Template.setups[v.type] ~= nil then
                    Template.setups[v.type](base, k, v)

                    if Template.handlers[v.type] ~= nil then
                        Template.handlers[v.type](base[k], k, v)
                    end
                end
            else
                print("Missing object '" .. k .. "' from template definition. Ensure all strings in the \"order\" array " ..
                        "correspond with a matching key in the template.")
            end
        end
    end
end

local function load_object(base, obj, def)
    for k, v in pairs(obj) do
        if def[k] then
            if Template.loaders[def[k].type] ~= nil then
                if Template.setups[def[k].type] ~= nil then
                    Template.setups[def[k].type](base, k, def[k])
                end

                Template.loaders[def[k].type](base[k], v, def[k])
            else
                print("Missing loader for '" .. tostring(def[k].type) .. "' in " .. k)
            end
        else
            print("Extraneous key '" .. k .. "' in object")
        end
    end
end

local function save_object(str, obj, def)
    for k, v in pairs(obj) do
        if type(k) ~= "string" or
            (type(k) == "string" and string.sub(k, 1, 1) ~= "_") then
            if def[k] then
                if Template.savers[def[k].type] ~= nil then
                    tabcount = tabcount + 1
                    str = Template.savers[def[k].type](str, v, k, def[k])
                    tabcount = tabcount - 1
                else
                    print("Missing saver for '" .. def[k].type .. "' in " .. k)
                end
            end
        end
    end

    return str
end

local function setup_int(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("int[1]")

        if data ~= nil and data.default then
            base[name][0] = data.default
        else
            base[name][0] = 0
        end
    end
end

local function process_int(ref, name, data)
    local min = ffi.new("int[1]", data.min)
    local max = ffi.new("int[1]", data.max)
    local inc = data.increment or 1

    imgui.SliderScalar(name, imgui.ImGuiDataType_S32, ref, min, max, "%d")
    tooltip(data)

    -- Snap to the closest proper increment
    ref[0] = math.floor(ref[0] / inc + 0.5) * inc
end

local function load_int(base, obj, def)
    base[0] = obj
end

local function save_int(str, obj, key)
    str = tab(str)

    str = str .. "[\"" .. tostring(key) .. "\"] = " .. tostring(obj[0]) .. ",\n"

    return str
end

local function setup_int_range(base, name, data)
    if base[name] == nil then
        base[name] = {}
    end

    if not base[name].min then
        base[name].min = ffi.new("int[1]", data.default)
    end

    if not base[name].max then
        base[name].max = ffi.new("int[1]", data.default)
    end
end

local function process_int_range(ref, name, data)
    imgui.DragIntRange2(name, ref.min, ref.max, 0.05, data.min, data.max, "Min: %d", "Max: %d")
    tooltip(data)
end

local function load_int_range(base, obj, def)
    if base["min"] ~= nil then
        base["min"][0] = obj[1]
    end

    if base["max"] ~= nil then
        base["max"][0] = obj[2]
    end
end

local function save_int_range(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = {" .. tostring(obj.min[0]) ..
        ", " .. tostring(obj.max[0]) .. "},\n"

    return str
end

local function setup_float(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("float[1]")
        if data ~= nil and data.default then
            base[name][0] = data.default
        else
            base[name][0] = 0.0
        end
    end
end

-- temporarily (?) made non-local for project-specific handlers to use
function process_float(ref, name, data)
    local min = ffi.new("float[1]")
    local max = ffi.new("float[1]")
    min[0] = data.min
    max[0] = data.max

    imgui.SliderScalar(name, imgui.ImGuiDataType_Float, ref, min, max, "%.3f")
    tooltip(data)
end

local function load_float(base, obj, def)
    base[0] = obj
end

local function save_float(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = " .. tostring(obj[0]) .. ",\n"

    return str
end

function setup_string(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("char[128]")
        if data ~= nil and data.default ~= nil then
            ffi.copy(base[name], data.default)
        end
    end
end

local function process_string(ref, name, data)
    imgui.InputText(name, ref, 128)
    tooltip(data)
end

function load_string(base, obj, def)
    ffi.copy(base, obj)
end

local function save_string(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = \"" .. ffi.string(obj) .. "\",\n"

    return str
end

local function setup_bool(base, name, data)
    if base[name] == nil then
        base[name] = ffi.new("bool[1]")
        base[name][0] = data.default or false
    end
end

local function process_bool(ref, name, data)
    imgui.Checkbox(name, ref)
    tooltip(data)
end

local function load_bool(base, obj, def)
    base[0] = obj
end

local function save_bool(str, obj, key)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] = " .. tostring(obj[0]) .. ",\n"

    return str
end

local function setup_set(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[128]")
    end
end

local function process_set(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp and ref._temp[0] ~= 0 then
            table.insert(ref, {})
            ref[#ref][data.key] = ffi.new("char[128]")
            ffi.copy(ref[#ref][data.key], ref._temp, 128)
        end

        tooltip(data)
        local remove = nil

        for i = 1, #ref do
            local set_name = tostring(i)

            if ref[i] ~= nil then
                if ref[i][data.key] ~= nil and ref[i][data.key][0] ~= nil then
                    set_name = "<" .. set_name .. "> " .. ffi.string(ref[i][data.key]) .. "##" .. set_name
                end

                if imgui.Button("Remove##" .. tostring(i)) then
                    remove = i
                end
                imgui.SameLine()

                if imgui.TreeNodeEx_Str(set_name) then
                    process_object(ref[i], data.template)
                    imgui.TreePop()
                end
            end
        end

        if remove ~= nil then
            table.remove(ref, remove)
        end

        imgui.TreePop()
    end
end

local function load_set(base, obj, def)
    for i = 1, #obj do
        base[i] = {}
        load_object(base[i], obj[i], def.template)
    end
end

local function save_set(str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    for i = 1, #obj do
        tabcount = tabcount + 1
        str = tab(str) .. "[" .. tostring(i) .. "] =\n"
        str = tab(str) .. "{\n"
        str = save_object(str, obj[i], def.template)
        str = tab(str) .. "},\n"
        tabcount = tabcount - 1
    end

    str = tab(str) .. "},\n"

    return str
end

local function setup_selection(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name][name] = ffi.new("char[128]")
        ffi.copy(base[name][name], data.default)
    end

    if data.extras then
        for k, v in pairs(data.extras) do
            if Template.setups[v.type] ~= nil then
                Template.setups[v.type](base[name], k, data.extras[k])
            end
        end
    end
end

local function process_selection(ref, name, data)
    if imgui.BeginCombo(name, ref[name]) then
        for _, v in pairs(data.options) do
            local selected = false

            if ffi.string(ref[name]) == v then
                selected = true
            end

            if imgui.Selectable_Bool(v, selected) then
                ffi.copy(ref[name], v)
            end
        end

        imgui.EndCombo()
    end

    tooltip(data)

    if data.extras then
        if data.extras.order and #data.extras.order > 0 then
            imgui.Indent()
            process_object(ref, data.extras)
            imgui.Unindent()
        end
        if data.extras[ffi.string(ref[name])] then
            imgui.Indent()
            process_object(ref, data.extras[ffi.string(ref[name])])
            imgui.Unindent()
        end
    end
end

local function load_selection(base, obj, def)
    local name = def.name

    -- Do a first pass to ensure base[name] is set properly.
    for k, v in pairs(obj) do
        if k == name then
            setup_string(base, k)
            load_string(base[name], v, def)
            break
        end
    end

    for k, v in pairs(obj) do
        if k ~= def.name and def.extras then
            if def.extras.order then
                for _, v2 in ipairs(def.extras.order) do
                    if def.extras[v2] ~= nil and k == v2 then
                        if Template.setups[def.extras[v2].type] ~= nil then
                            Template.setups[def.extras[v2].type](base, k, def.extras[v2])
                        end

                        Template.loaders[def.extras[v2].type](base[k], v, def.extras[v2])
                    end
                end
            end

            if def.extras[ffi.string(base[name])] then
                for k2, v2 in pairs(def.extras[ffi.string(base[name])]) do
                    if v2.type ~= nil and k2 == k then
                        if Template.setups[v2.type] ~= nil then
                            Template.setups[v2.type](base, k, def.extras[v2])
                        end

                        Template.loaders[v2.type](base[k], v, def.extras[v2])
                    end
                end
            end
        end
    end
end

local function save_selection(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1
    str = tab(str) .. "[\"" .. def.name .. "\"] = \"" .. ffi.string(obj[key]) .. "\",\n"

    if def.extras then
        if def.extras[ffi.string(obj[key])] then
            for k, v in pairs(def.extras[ffi.string(obj[key])]) do
                if obj[k] ~= nil then
                    str = Template.savers[v.type](str, obj[k], k, def[k])
                end
            end
        end
        if def.extras.order then
            for _, v in ipairs(def.extras.order) do
                if obj[v] ~= nil then
                    str = Template.savers[def.extras[v].type](str, obj[v], v, def.extras[v])
                end
            end
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"

    return str
end

local function setup_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[128]")
    end
end

local function process_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            ref[ffi.string(ref._temp)] = ffi.new("float[1]")
            ref[ffi.string(ref._temp)][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)
        local total = 0
        local num_elements = 0

        for k, v in pairs(ref) do
            if k ~= "_temp" then
                process_float(ref[k], k, {min = data.min, max = data.max})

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

local function load_distribution(base, obj, def)
    for k, v in pairs(obj) do
        base[k] = ffi.new("float[1]", v)
    end
end

local function save_distribution(str, obj, key)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1

    for k, v in pairs(obj) do
        if type(k) == "string" and string.sub(k, 1, 1) ~= "_" then
            str = tab(str) .. "[\"" .. k .. "\"] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"

    return str
end

local function setup_feature_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[128]")
    end
end

local function process_feature_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        imgui.InputText(name, ref._temp, 128)
        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            local key = {}
            key.file_path = ffi.new("char[128]")
            ffi.copy(key.file_path, ref._temp, 128)

            for k, v in pairs(data.parameters) do
                if data.parameters[k].type ~= nil and 
                    Template.setups[data.parameters[k].type] ~= nil then

                    Template.setups[data.parameters[k].type](key, k, v)
                end
            end

            ref[key] = ffi.new("float[1]")
            ref[key][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)
        local remove = nil
        local num_features = 0

        for k, v in pairs(ref) do
            if k ~= "_temp" then
                num_features = num_features + 1
                data.min = 0
                data.max = 1
                process_float(ref[k], ffi.string(k.file_path) .. " <" ..
                    tostring(num_features) .. ">", data)
                imgui.SameLine()
                if imgui.Button("Remove##" .. tostring(k)) then
                    remove = k
                else
                    if imgui.TreeNodeEx_Str("<" .. tostring(num_features) .. ">") then                        
                        Template.handlers["object"](k, data.parameters, ref)
                    end
                end
            end
        end

        if remove ~= nil then
            ref[remove] = nil
        end

        imgui.TreePop()
    end
end

local function load_feature_distribution(base, obj, def)
    for feature, odds in pairs(obj) do
        local temp_table = {}

        for k, v in pairs(feature) do
            if def.parameters[k] ~= nil then
                if Template.setups[def.parameters[k].type] ~= nil then
                    Template.setups[def.parameters[k].type](temp_table, k, def.parameters[k])
                end

                Template.loaders[def.parameters[k].type](temp_table[k], v, def.parameters[k])
            end
        end

        base[temp_table] = ffi.new("float[1]")
        base[temp_table][0] = odds
    end
end

local function save_feature_distribution(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1

    for k, v in pairs(obj) do
        if type(k) == "table" then
            str = tab(str) .. "[{\n"
            tabcount = tabcount + 1
            str = Template.savers["object"](str, k, def.parameters)
            tabcount = tabcount - 1
            str = tab(str) .. "}] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"

    return str
end

local function setup_gaussian(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name].skew = ffi.new("float[1]", (data.default and data.default.skew) and data.default.skew or 0.5)
        base[name].weight = ffi.new("float[1]", (data.default and data.default.weight) and data.default.weight or 1)
        base[name].min = ffi.new("float[1]", (data.default and data.default.min) and data.default.min or 0)
        base[name].max = ffi.new("float[1]", (data.default and data.default.max) and data.default.max or 1)
    end
end

local function process_gaussian(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        tooltip(data)
        imgui.SliderFloat("skew", ref.skew, 0, 1, "%.3f")
        tooltip(data, nil, "skew")
        imgui.SliderFloat("weight", ref.weight, 0, 1, "%.3f")
        tooltip(data, nil, "weight")
        imgui.SliderFloat("min", ref.min, 0, 1, "%.3f")
        tooltip(data, nil, "min")
        imgui.SliderFloat("max", ref.max, 0, 1, "%.3f")
        tooltip(data, nil, "max")

        imgui.TreePop()
    else
        tooltip(data)
    end
end

local function load_gaussian(base, obj, def)
    base.skew[0] = obj.skew
    base.weight[0] = obj.weight
    base.min[0] = obj.min
    base.max[0] = obj.max
end

local function save_gaussian(str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    tabcount = tabcount + 1
    str = tab(str) .. "[\"skew\"] = " .. tostring(obj.skew[0]) .. ",\n"
    str = tab(str) .. "[\"weight\"] = " .. tostring(obj.weight[0]) .. ",\n"
    str = tab(str) .. "[\"min\"] = " .. tostring(obj.min[0]) .. ",\n"
    str = tab(str) .. "[\"max\"] = " .. tostring(obj.max[0]) .. ",\n"
    tabcount = tabcount - 1

    str = tab(str) .. "},\n"

    return str
end

local function setup_group(base, name, data)
    if base[name] == nil then
        base[name] = {}

        for _, member in ipairs(data.members) do
            base[name][member.name] = {}

            if data.extras and data.extras.order then
                for _, v in ipairs(data.extras.order) do
                    if Template.setups[data.extras[v].type] then
                        Template.setups[data.extras[v].type](base[name][member.name], v, data.extras[v])
                    end
                end
            end
        end
    end
end

local function process_group(ref, name, data)
    for i = 1, #data.members do
        if imgui.TreeNodeEx_Str(data.members[i].name) then
            tooltip(data.members[i])

            process_object(ref[data.members[i].name], data.extras)

            imgui.TreePop()
        else
            tooltip(data.members[i])
        end
    end
end

local function load_group(base, obj, def)
    for k, v in pairs(base) do
        load_object(v, obj[k], def.extras)
    end
end

local function save_group(str, obj, key, def)
    str = tab(str)
    str = str .. "[\"" .. key .. "\"] =\n"
    str = tab(str) .. "{\n"

    for _, member in ipairs(def.members) do
        tabcount = tabcount + 1
        str = tab(str) .. "[\"" .. member.name .. "\"] =\n"
        str = tab(str) .. "{\n"
        str = save_object(str, obj[member.name], def.extras)
        str = tab(str) .. "},\n"
        tabcount = tabcount - 1
    end

    str = tab(str) .. "},\n"

    return str
end

-- only used for unit tests
local function setup_function(base, name, data)
    if not base[name] then
        base[name] = data.func -- data.func
    end
end

local function load_function(base, obj, def)
end

return function(template)
    template.setups["int"] = setup_int
    template.setups["int range"] = setup_int_range
    template.setups["float"] = setup_float
    template.setups["string"] = setup_string
    template.setups["bool"] = setup_bool
    template.setups["set"] = setup_set
    template.setups["selection"] = setup_selection
    template.setups["distribution"] = setup_distribution
    template.setups["feature distribution"] = setup_feature_distribution
    template.setups["gaussian"] = setup_gaussian
    template.setups["group"] = setup_group
    template.setups["function"] = setup_function
    template.handlers["object"] = process_object
    template.handlers["int"] = process_int
    template.handlers["int range"] = process_int_range
    template.handlers["float"] = process_float
    template.handlers["string"] = process_string
    template.handlers["bool"] = process_bool
    template.handlers["set"] = process_set
    template.handlers["selection"] = process_selection
    template.handlers["distribution"] = process_distribution
    template.handlers["feature distribution"] = process_feature_distribution
    template.handlers["gaussian"] = process_gaussian
    template.handlers["group"] = process_group
    template.loaders["object"] = load_object
    template.loaders["int range"] = load_int_range
    template.loaders["string"] = load_string
    template.loaders["bool"] = load_bool
    template.loaders["int"] = load_int
    template.loaders["float"] = load_float
    template.loaders["set"] = load_set
    template.loaders["distribution"] = load_distribution
    template.loaders["selection"] = load_selection
    template.loaders["feature distribution"] = load_feature_distribution
    template.loaders["gaussian"] = load_gaussian
    template.loaders["group"] = load_group
    template.loaders["function"] = load_function
    template.savers["object"] = save_object
    template.savers["int"] = save_int
    template.savers["int range"] = save_int_range
    template.savers["float"] = save_float
    template.savers["string"] = save_string
    template.savers["bool"] = save_bool
    template.savers["set"] = save_set
    template.savers["selection"] = save_selection
    template.savers["distribution"] = save_distribution
    template.savers["feature distribution"] = save_feature_distribution
    template.savers["gaussian"] = save_gaussian
    template.savers["group"] = save_group
end