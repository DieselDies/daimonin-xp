player = event.activator
npc = event.me
require("interface_builder")
ib = InterfaceBuilder()
require("/scripts/smith.lua")
ib:SetHeader(npc, npc.name .. " the smith")

local function topicDefault(force)
    ib:SetTitle("The Smithy")
    ib:SetMsg("Hello! I am " .. npc.name .. ", the smith.\n\n")
    topicSmithDefault()
end

require("topic_list")
local tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)
tl = SmithAddTopics(tl) 
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
