-- Template shader for creating custom shaders
-- Copy this file and rename it to use as a starting point for new shaders

require("tools.table_ext")

local TemplateShader = {}
TemplateShader.__index = TemplateShader

setmetatable(TemplateShader, {
    __call = function(class, ...)
        return class.new(...)
    end,
})

function TemplateShader.new(dungeon, config)
    return setmetatable({
        dungeon = dungeon,
        config = config,
    }, TemplateShader)
end

function TemplateShader:Process()
    -- Implement shader logic here
    return true
end

return TemplateShader
