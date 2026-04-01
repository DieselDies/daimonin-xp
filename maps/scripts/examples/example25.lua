-- example25.lua
-- this example links the QuestAPI not directly to 'hello', we link it only to 'quest' topic
-- we also show usage of on_finish to hook a function rewarding the player on quest finish

local player = event.activator
local npc = event.me
local message = event.message

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/lua/QuestAPI.lua")

local ib = InterfaceBuilder()

questList =
{
    {
        name = "test",
        type = game.QUEST_NORMAL,

        on_finish = function()
        ib:SetMsg("You made it, here is your reward.")
        ib:SetCoins(50, 0, 0, 0)
        player:AddMoney(50, 0, 0, 0)
        end
    }
}

local qa = QuestAPI(ib, questList)

-- normal default topic, but we add a hidden link "quest" to the side panel
-- players can click and also type the command "quest"
local function topicDefault()
    ib:SetMsg(npc.name .. " welcomes you. 'Hi, what's up " .. player.name .. "? You said '" .. message .. "' to me.^^quest^")
end

local tm = TopicManager(topicDefault)
qa:RegisterTopics(tm)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)

-- info adding an on_finish handler
-- QuestApi is build to add first the interface topic using the quest name
-- scripters need to overwrite this in their on_finish handler
-- if scripter end his handler with return false, the QuestAPI stops handling the quest finish
-- scripter need to end the quest on their own then. this is usefully for reward quest, where players can choose a reward.

-- we can also add on_start handler
-- but this is more special, for example if you want add a special item/key at quest start
-- but you will fast see, that this is bad practice, because you need to check on multiply places, if this key is in player inventory
-- so better don't connect keys directly to quest stages.

-- we can also add on_view handler, if we want more control
-- this could be interesting if scripters want a more complex quest description only at npc view dialog, where the normal quest view only shows a short description
