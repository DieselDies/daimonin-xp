require("conf")
require("gamedata")

local function coords(x, y)
    local output = ""
    if x and x ~= 0 then
        output = output .. "x " .. x .. "\n"
    end
    if y and y ~= 0 then
        output = output .. "y " .. y .. "\n"
    end

    return output
end

local function export_arch(arch, x, y, extras)
    if arch == nil or arch == "" then
        return ""
    end

    local output = "arch " .. arch .. "\n"

    if extras ~= nil then
        for i = 1, #extras do
            output = output .. extras[i] .. "\n"
        end
    end

    output = output .. coords(x, y)
    output = output .. "end\n"

    return output
end

local function export_ob_table(ob, is_mob)
    local dump = ""

    if ob == nil or ob.arch == nil or ob.arch == "" then
        return ""
    end

    -- ensure the arch is the first attribute
    dump = dump .. "arch " .. ob.arch .. "\n"

    for k, v in pairs(ob) do
        if type(v) == "string" and k ~= "arch" then
            if k == "msg" then
                dump = dump .. "msg\n" .. v .. "\nendmsg\n"
            else
                dump = dump .. k .. " " .. v .. "\n"
            end
        elseif type(v) == "number" then
            dump = dump .. k .. " " .. tonumber(v) .. "\n"
        elseif type(v) == "table" then
            if type(v[1]) == "number" then
                dump = dump .. k .. " " .. tostring(math.random(v[1], v[2])) .. "\n"
            elseif type(v[1]) == "string" then
                dump = dump .. k .. " " .. table.getrandom(v) .. "\n"
            end
        end
    end

    if is_mob then
        dump = dump .. "type 83\n"
    end

    return dump
end

local function export_prefab(prefab, x, y, seed)
    local dump = string.gsub(prefab.def, "{{SEED}}", tostring(seed)) .. coords(x, y)

    for _, ob in pairs(prefab.children) do
        dump = dump .. export_prefab(ob, nil, nil, seed)
        dump = dump .. "end\n"
    end

    return dump
end

function Tile:Export(x, y, seed, neighbors)
    local dump = ""

    if self.biome == nil or x < 0 or y < 0 or x >= 24 or y >= 24 then
        return dump
    end

    if not Game:LoadAutojoin() then
        return dump
    end

    if self.prefab then
        local has_floor = false

        for _, arch in ipairs(self.prefab) do
            dump = dump .. export_prefab(arch, x, y, seed) .. "end\n"
            
            if arch.type == 71 then
                has_floor = true
            end
        end
        
        if not has_floor then
            local floor = table.getweighted(self.biome.floors)
            dump = dump .. export_arch(floor, x, y)
        end

        return dump
    end

    if self.floor then
        local floor = table.getweighted(self.biome.floors)
        dump = dump .. export_arch(floor, x, y)
    else
        dump = dump .. export_arch("blocked", x, y)
    end

    if self.wall then
        local wall = table.getweighted(self.biome.walls)

        if Game.autojoin_objects[wall] and neighbors then
            wall = Game.autojoin[Game.autojoin_objects[wall]][neighbors + 1]
        end
        dump = dump .. export_arch(wall, x, y)
    end

    if self.door ~= nil then
        dump = dump .. export_arch("door1_locked", x, y, {"direction " .. tostring(self.door)})
    end

    if self.decor then
        local decor = table.getweighted(self.biome.floordecor)

        if decor ~= nil then
            dump = dump .. export_arch(decor, x, y)
        end
    end

    if self.mob then
        local mob = table.getweighted(self.biome.monsters)

        if mob then
            dump = dump .. "arch spawn_point\n"
            dump = dump .. coords(x, y)
            dump = dump .. export_ob_table(mob, true)
            dump = dump .. "arch event_obj\nrace " .. RDG.Scripts.DEATH .. "\nsubtype 3\nend\n"
            dump = dump .. "end\n"
            dump = dump .. "arch event_obj\nrace " .. RDG.Scripts.SPAWN .. "\nsubtype 15\nend\n"
            dump = dump .. "end\n"
        end
    end

    if self.boss then
        dump = dump .. "arch spawn_point\n"
        dump = dump .. "magic 1\n"
        dump = dump .. coords(x, y)
        dump = dump .. export_ob_table(table.getweighted(self.biome.bosses), true)
        dump = dump .. "arch event_obj\nrace " .. RDG.Scripts.BOSS_DEATH .. "\nsubtype 3\nend\n"
        dump = dump .. "end\n"
        dump = dump .. "arch event_obj\nrace " .. RDG.Scripts.SPAWN .. "\nsubtype 1\nend\n"
        dump = dump .. "end\n"
    end

    return dump
end