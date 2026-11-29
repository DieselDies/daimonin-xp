require("tools.table_ext")

local NoneShader = {}
NoneShader.__index = NoneShader

setmetatable(NoneShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function NoneShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, NoneShader)
end

function NoneShader:Process()
    return true
end

return NoneShader
