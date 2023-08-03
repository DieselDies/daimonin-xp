local imgui = require("cimgui")

local function tooltip(data)
    if not data or not data.tooltip then
        return
    end

    local text = data.tooltip

    imgui.SameLine()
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