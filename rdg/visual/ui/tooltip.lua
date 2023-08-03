local imgui = require("cimgui")

local function tooltip(data, left)
    if not data or not data.tooltip then
        return
    end

    local text = data.tooltip

    if not left then
        imgui.SameLine()
    end
    
    imgui.TextDisabled("(?)")
    if imgui.IsItemHovered() then
        imgui.BeginTooltip()
        imgui.PushTextWrapPos(imgui.GetFontSize() * 35)
        imgui.TextUnformatted(text)
        imgui.PopTextWrapPos()
        imgui.EndTooltip()
    end
end

return tooltip