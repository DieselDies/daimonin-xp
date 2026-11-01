local ffi = require("ffi")
local imgui = require("cimgui")
require("serializer.basetypes")
local tooltip = require("visual.ui.tooltip")

local function setup_monster_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[4096]")
    end
end

-- from: https://www.lua.org/pil/19.3.html
function pairsByKeys (t, f)
    local a = {}
    for n in pairs(t) do table.insert(a, n) end
    table.sort(a, f)
    local i = 0      -- iterator variable

    local iter = function ()   -- iterator function
      i = i + 1
      if a[i] == nil then return nil
      else return a[i], t[a[i]]
      end
    end

    return iter
end

local function process_monster_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        local objects = {}

        for arch, object in pairs(Game.objects) do
            if tonumber(object.type) == tonumber(data.objtype) then
                objects[arch] = object
            end
        end

        if imgui.BeginCombo(name, ref._temp) then
            if objects ~= {} then
                for arch, obj in pairsByKeys(objects) do
                    local selected = false
                    
                    if ffi.string(ref._temp) == obj then
                        selected = true
                    end
        
                    if imgui.Selectable_Bool(arch, selected) then
                        ffi.copy(ref._temp, arch)
                    end
                end
            end

            imgui.EndCombo()
        end

        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            local key = {arch = ffi.string(ref._temp)}

            for k, v in pairs(Game.objects[ffi.string(ref._temp)]) do
                if data.attributes[k] ~= nil then
                    local attr = data.attributes[k]
                    attr.default = v

                    if Template.setups[data.attributes[k].type] ~= nil then
                        Template.setups[data.attributes[k].type](key, k, attr)
                    end
                end
            end

            ref[key] = ffi.new("float[1]")
            ref[key][0] = 0.0
            ref._temp[0] = 0
        end

        tooltip(data)
        local total = 0
        local num_elements = 0
        local remove = nil

        for k, v in pairs(ref) do
            if k ~= "_temp" then
                if imgui.Button("Remove##" .. tostring(k)) then
                    remove = k
                else
                    imgui.SameLine()
                    if imgui.TreeNodeEx_Str(k.arch) then
                        process_float(ref[k], "generation chance", data)
                        Template.handlers["object"](k, data.attributes, ref)
                    end

                    if ref[k][0] < 0 then
                        ref[k][0] = 0
                    else
                        num_elements = num_elements + 1
                    end
    
                    total = total + ref[k][0]
                end
            end
        end

        if remove ~= nil then
            ref[remove] = nil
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

local function load_monster_distribution(base, obj, def)
    for object, odds in pairs(obj) do
        local temp_table = {}

        for attr, val in pairs(object) do
            if attr == "arch" then
                setup_string(temp_table, attr)
                load_string(temp_table.arch, val, def.attributes)
                break
            else
                if def.attributes[attr] ~= nil then
                    if Template.setups[def.attributes[attr].type] ~= nil then
                        Template.setups[def.attributes[attr].type](temp_table, attr, def.attributes[attr])
                    end

                    Template.loaders[def.attributes[attr].type](temp_table[attr], val, def.attributes[attr])
                end
            end
        end

        base[temp_table] = ffi.new("float[1]")
        base[temp_table][0] = odds
    end
end

local function save_monster_distribution(str, obj, key, def)
    str = tab(str) .. "[\"" .. key .. "\"] = \n"
    str = tab(str) .. "{\n"
    tabcount = tabcount + 1
    

    for k, v in pairs(obj) do
        if type(k) == "table" then
            str = tab(str) .. "[{\n"

            tabcount = tabcount + 1
            str = tab(str) .. "[\"arch\"] = \"" .. ffi.string(k.arch) .. "\",\n"
            tabcount = tabcount - 1
            str = Template.savers["object"](str, k, def.attributes)

            str = tab(str) .. "}] = " .. tostring(v[0]) .. ",\n"
        end
    end

    tabcount = tabcount - 1
    str = tab(str) .. "},\n"

    return str
end

return function(template)
    template.setups["monster distribution"] = setup_monster_distribution
    template.handlers["monster distribution"] = process_monster_distribution
    template.loaders["monster distribution"] = load_monster_distribution
    template.savers["monster distribution"] = save_monster_distribution
end