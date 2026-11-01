local imgui = require("cimgui")

local function tooltip(data, left, child)
    if not data or not data.tooltip then
        return
    end

    local text

    if type(data.tooltip) == "table" then
        if not child then
            text = data.tooltip.tooltip
        else
            text = data.tooltip[child]
        end
    elseif type(data.tooltip) == "string" then
        text = data.tooltip
    else
        return
    end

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
