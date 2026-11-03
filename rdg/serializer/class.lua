require("serializer.indent")

return function(class)
    class.__index = class

    setmetatable(class, {
        __call = function(w, ...)
            return w.new(...)
        end,
    })

    function class:Register(template, type)
        if self.Setup then
            template.setups[type] = function(...)
                return self:Setup(...)
            end
        end
        if self.Process then
            template.handlers[type] = function(...)
                return self:Process(...)
            end
        end
        if self.Load then
            template.loaders[type] = function(...)
                return self:Load(...)
            end
        end
        if self.Save then
            template.savers[type] = function(...)
                return self:Save(...)
            end
        end
    end

    return class
end
