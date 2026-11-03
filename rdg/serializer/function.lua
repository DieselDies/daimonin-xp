local Class = require("serializer.class")
local Function = Class({})

function Function.new(data)
    return data.func
end

function Function:Setup(base, name, data)
    if not base[name] then
        base[name] = Function(data)
    end
end

function Function:Process(ref, name, data)
end

function Function:Load(base, obj, def)
end

function Function:Save(str, obj, key, def)
    return str
end

return Function
