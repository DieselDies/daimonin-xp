local ffi = require("ffi")
local imgui = require("cimgui")
require("serializer.basetypes")
local tooltip = require("visual.ui.tooltip")

local function setup_archetype(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name].arch = ffi.new("char[128]")
        ffi.copy(base[name].arch, data.default)
    end
end

local function process_archetype(ref, name, data)
    local objects = {}

    for arch, object in pairs(Archetypes) do
        if tonumber(object.type) == tonumber(data.objtype) then
            objects[arch] = object
        end
    end

    if imgui.BeginCombo(name, ref.arch) then
        for arch, v in pairs(objects) do
            local selected = false

            if ref.arch ~= nil and ffi.string(ref.arch) == arch then
                selected = true
            end

            if imgui.Selectable_Bool(arch, selected) then
                ffi.copy(ref.arch, arch)
            end
        end

        imgui.EndCombo()
    end
end

local function load_archetype(base, obj, def)
    for k, v in pairs(obj) do
        if k == "arch" then
            setup_string(base, k)
            load_string(base.arch, v, def)
            break
        end
    end
end

local function setup_gameobject(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name].selected = ffi.new("char[128]")
        base[name].definition = ffi.new("char[4096]")
        ffi.copy(base[name].selected, "<none>")
    end
end

-- TODO: Pass a table already filtered by type here. 
-- Use a dropdown to select the arch, which will then populate
-- subsequent fields with default data for that arch.

-- Perhaps use a long string for storing the entire object
-- in ref, and then parse it into a table when it's time to
-- display the UI controls. This would possibly remove the 
-- need for a separate window for editing the object.
local function process_gameobject(ref, name, data)
    local objects = {}

    for arch, object in pairs(Archetypes) do
        if tonumber(object.type) == tonumber(data.objtype) then
            objects[arch] = object
        end
    end

    if imgui.BeginCombo(name, ref.arch) then
        for arch, v in pairs(objects) do
            local selected = false
            
            if ffi.string(ref.arch) == v then
                selected = true
            end

            if imgui.Selectable_Bool(arch, selected) then
                ffi.copy(ref.arch, arch)
            end
        end

        imgui.EndCombo()
    end
end

local function setup_monster_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[4096]")
    end
end

local function process_monster_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        if data.tooltip ~= nil then
            tooltip(data.tooltip)
        end

        local monsters = Widgets["mob creator"].template.monsters.entries
        if imgui.BeginCombo(name, ref._temp) then
            if monsters ~= nil and monsters ~= {} then
                for index, definition in pairs(monsters) do
                    local selected = false
                    
                    if ffi.string(ref._temp) == v then
                        selected = true
                    end
        
                    local entry = "<" .. tostring(index) .. "> " .. ffi.string(definition.name) .. "###" .. index
                    if imgui.Selectable_Bool(entry, selected) then
                        ffi.copy(ref._temp, entry)
                    end
                end
            end

            imgui.EndCombo()
        end

        imgui.SameLine()

        if imgui.Button("Add") and ref._temp[0] ~= 0 then
            ref[ffi.string(ref._temp)] = ffi.new("float[1]")
            ref[ffi.string(ref._temp)][0] = 0.0
            ref._temp[0] = 0
        end

        local total = 0
        local num_elements = 0

        for k, v in pairs(ref) do
            if k ~= "_temp" then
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

local function setup_gameobject_distribution(base, name, data)
    if base[name] == nil then
        base[name] = {}
        base[name]._temp = ffi.new("char[4096]")
    end
end

local function process_gameobject_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        local objects = {}

        for arch, object in pairs(Archetypes) do
            if tonumber(object.type) == tonumber(data.objtype) then
                objects[arch] = object
            end
        end

        if imgui.BeginCombo(name, ref._temp) then
            for arch, v in pairs(objects) do
                local selected = false
                
                if ffi.string(ref._temp) == v then
                    selected = true
                end
    
                if imgui.Selectable_Bool(arch, selected) then
                    ffi.copy(ref._temp, arch)
                end
            end
        end

        imgui.SameLine()

        if imgui.Button("Add") then
            ref[ffi.string(ref._temp)] = ffi.new("float[1]")
            ref[ffi.string(ref._temp)][0] = 0.0
            ref._temp[0] = 0
        end

        local total = 0
        local num_elements = 0

        for k, v in pairs(ref) do
            if k ~= "_temp" then
                --Template.handlers["gameobject"](ref[k], k, data)
                Template.handlers["float"](ref[k], k, data)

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

    --imgui.SameLine()

end

return function(template)
    template.setups["archetype"] = setup_archetype
    template.handlers["archetype"] = process_archetype
    template.loaders["archetype"] = load_archetype
    template.setups["monster distribution"] = setup_monster_distribution
    template.handlers["monster distribution"] = process_monster_distribution
end