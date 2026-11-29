local connections = {
    ["direct"] = require("defs.connections.direct"),
    ["monoaxial"] = require("defs.connections.monoaxial"),
    ["none"] = require("defs.connections.none"),
}

connections.options = {}
for name in pairs(connections) do
    if name ~= "options" then
        table.insert(connections.options, name)
    end
end
table.sort(connections.options)

return connections
