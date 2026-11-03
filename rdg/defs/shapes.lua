local shapes = {
    ["rectangle"] = require("defs.shapes.rectangle"),
    ["circle"] = require("defs.shapes.circle"),
    ["ellipse"] = require("defs.shapes.ellipse"),
}

shapes.options = {}
for name in pairs(shapes) do
    if name ~= "options" then
        table.insert(shapes.options, name)
    end
end
table.sort(shapes.options)

return shapes
