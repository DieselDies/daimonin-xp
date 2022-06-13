local base_topic = "/help client"
local base_button = "Client"

local function topic_client()
    ib:SetHeader("st_001", "")
    ib:SetTitle("Client controls")

    ib:SetMsg("\n\nThe following topics are some of the ways you can modify your game client, allowing you to experience the game as you like.")
    ib:AddLink("Widgets", "/help widgets")
    ib:AddLink("Keybindings", "/help keybindings")
    ib:SetLHSButton("Back", "/help main")
end

local function topic_widgets()
    ib:SetHeader("st_001", "")

    ib:SetMsg("\n\nWidgets are the windows displayed throughout the game's viewing area, other than the map. ")
    ib:AddMsg("They can be moved around to wherever you want by hovering your mouse over them, holding ~right-click~, and dragging them.")
    -- I think this functionality is borked right now.
    --ib:AddMsg("\n\nIf you want to hide a widget, you can hold ~right-click~ and press ~backspace~ to hide it.")
    ib:AddMsg("\n\nIf you want to restore all widgets to their default positions, you can use the command: ~/reset widgets~")
    ib:AddMsg("\n\nYou can resize the chat widgets by hovering your mouse near the top of the windows. When two horizontal lines appear at the tip of your mouse, you can ~left-click~ and drag the top of the widgets up or down.")
    ib:SetLHSButton(base_button, base_topic)
end

tl:AddTopics("/help client", topic_client)
tl:AddTopics("/help widgets", topic_widgets)