local layouts = {
    ["line"] = require("defs.layouts.line"),
    ["spiral"] = require("defs.layouts.spiral"),
}

layouts.options = {}
for name in pairs(layouts) do
    if name ~= "options" then
        table.insert(layouts.options, name)
    end
end
table.sort(layouts.options)

return layouts
