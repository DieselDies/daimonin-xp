-- Angel Warrior

local player = event.activator
local npc = event.me

require("/lua/interface_builder.lua")
require("/lua/topic_manager.lua")
require("/tutorial/to_ship.lua")

local ib = InterfaceBuilder()

local function topicDefault()
    ib:SetTitle(npc.name)
    ib:SetMsg([[
Another one? You're sleeping in your ship to Stonehaven and dreaming you can walk the skies? How... ~original~.

Look, as long as you're haunting my workplace, make yourself useful. I manage the weather. I arrange these small clouds before they grow into real storms down on the human plane.

|Wanna play god? Try this:|
* (E)xamine: Look at a cloud.
* (G)et: Pick it up.
* (D)rop: Put it down.
* (A)pply / Right-Click: Open that Iron Cattle (it's a container, use it!).

|Managing your pockets (Inventory):|
* Hold SHIFT: This is your best friend.
* SHIFT + Arrows: Navigate your stuff.
* SHIFT + (D)rop: Get rid of a cloud in your pocket.

|Pro-Tip:|
To put a cloud INTO the cattle: Open the cattle (Apply), hold SHIFT, select the cloud in your inventory, and press (D).
Or just drag the cloud onto the cattle or the small backpack icon. It's not magic, it's just physics... dream physics.

And don't even think about stealing my ^clouds^. When you ^wake up^, your pockets will be as empty as your head. Anything else, or are you ready to face the real world?]])
end

local function topicClouds()
    ib:SetTitle("Clouds")
    ib:SetMsg([[
The big ones are just scenery - don't even try to grab them. They are as fleeting as a thought. Your hands would just pass right through.

Only the --small, weightless clouds-- can be handled here. I've condensed them enough so you can pick them up, move them around, or store them in that iron cattle.
    
Why? Because I like my sky tidy. If you're bored, help me arrange them. If you're tired of dreaming, well... you know where the corners are.]])
end

local function topicWakeUp()
    ib:SetTitle("Wake up")
    ib:SetMsg("If you want to leave this dream, just walk to a corner and say 'wake up'. Or, if you're too lazy to type, I can give you a little nudge.")
    ib:AddLink("Yes, wake me up.", "wake me up")
end

local function topicWakeMeUp()
    ib:SetTitle("Wake me up")
    ib:SetMsg("You are sure you want to wake up? Once you left this dream, it's over and you face the dangers of the real world.")
    ib:AddLink("Yes, wake me up please.", "wake me up please")
end

local function topicWakeMeUpPlease()
    wake_up(player)
    ib:ShowSENTInce(0)
end

local topicList =
{
    { "clouds", topicClouds },
    { "wake up", topicWakeUp },
    { "wake me up", topicWakeMeUp },
    { "wake me up please", topicWakeMeUpPlease }
}
local tm = TopicManager(topicDefault, topicList)

tm:Dispatch(event)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC)
