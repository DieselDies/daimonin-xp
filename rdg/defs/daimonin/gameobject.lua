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

local function process_monster_distribution(ref, name, data)
    if imgui.TreeNodeEx_Str(name) then
        if data.tooltip ~= nil then
            tooltip(data.tooltip)
        end

        -- TODO: Use a "project" design pattern which houses this data
        -- rather than binding it to the UI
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

return function(template)
    template.setups["monster distribution"] = setup_monster_distribution
    template.handlers["monster distribution"] = process_monster_distribution
end