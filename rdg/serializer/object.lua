local Class = require("serializer.class")
local Object = Class({})

function Object.new()
    return {}
end

function Object:Setup(base, name)
    if base[name] == nil then
        base[name] = Object()
    end
end

function Object:Process(base, object)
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

function Object:Load(base, obj, def)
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

function Object:Save(str, obj, def)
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

return Object
