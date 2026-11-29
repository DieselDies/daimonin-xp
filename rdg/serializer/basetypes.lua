return function(template)
    local classes = {
        ["object"] = require("serializer.object"),
        ["int"] = require("serializer.int"),
        ["int range"] = require("serializer.int_range"),
        ["float"] = require("serializer.float"),
        ["string"] = require("serializer.string"),
        ["bool"] = require("serializer.bool"),
        ["set"] = require("serializer.set"),
        ["generation steps"] = require("serializer.generation_steps"),
        ["selection"] = require("serializer.selection"),
        ["distribution"] = require("serializer.distribution"),
        ["feature distribution"] = require("serializer.feature_distribution"),
        ["monster distribution"] = require("serializer.daimonin.gameobject"),
        ["gaussian"] = require("serializer.gaussian"),
        ["group"] = require("serializer.group"),
        ["function"] = require("serializer.function"),
    }

    for type, class in pairs(classes) do
        class:Register(template, type)
    end
end
