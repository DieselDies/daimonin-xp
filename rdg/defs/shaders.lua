local shaders = {
    ["none"] = require("defs.shaders.none"),
    ["feather_fill_edges"] = require("defs.shaders.feather_fill_edges"),
    ["perlin_edges"] = require("defs.shaders.perlin_edges"),
    ["room_wall_circle"] = require("defs.shaders.room_wall_circle"),
    ["fill_layout_areas"] = require("defs.shaders.fill_layout_areas"),
    ["remove_wall_clusters"] = require("defs.shaders.remove_wall_clusters"),
}

shaders.options = {}
for name in pairs(shaders) do
    if name ~= "options" then
        table.insert(shaders.options, name)
    end
end
table.sort(shaders.options)

return shaders
