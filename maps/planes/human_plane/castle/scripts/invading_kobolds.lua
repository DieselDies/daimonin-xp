player = event.activator
npc = event.me

require("interface_builder")
ib = InterfaceBuilder()

require("quest_builder")
qb = QuestBuilder()

quests =
{
    {name = "Explore the hole", type = game.QUEST_KILL},
    {name = "Slay some kobolds", type = game.QUEST_KILLITEM}
}

quest_targets =
{
    -- ugly, but currently this is easiest way to allow all kobolds down there trigger same questkill count.
    {questnr=1, chance=1, amount=1, arch="kobold", name="Kobold"},
    {questnr=2, chance=2, amount=10, arch="kobold", name="Kobold", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_big", name="Big Kobold", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_guard", name="Kobold Guard", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_shaman", name="Kobold Shaman", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_guard", name="kobold post", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_guard", name="elite kobold guard", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_shaman", name="elite kobold shaman", id=1},
    {questnr=2, chance=2, amount=10, arch="kobold_big", name="kobold elite", id=1}
}

quest_kill_items =
{
  {id=1, amount=10, type = "quest_object", icon = "tail_rat.101", name = "Kobold Tail"}
}

function quest_description(questnr)
    if questnr == 1 then
        ib:SetDesc("Explore the hole in the floorboards under the bed.")
    elseif questnr == 2 then
        ib:SetDesc("Slay some kobolds. Bring me their tails.", 0, 10, 0, 0)
    end
end

function quest_reward(questnr)
    if questnr == 1 then
        ib:SetMsg("What kobolds under my bed? Unbelievable. Please slay them for me.")
    elseif questnr == 2 then
        ib:SetMsg("All these tails? Here are the coins I promised you. I think I can sleep a lot better this night.")
        ib:SetCoins(0, 10, 0, 0)
        player:AddMoney(0, 10, 0, 0)
    end
end

require("scripts/npc_quest.lua")
addQuests()
questnr = qb:Build(player)

local function topicDefault()
    ib:SetTitle("Concerned Woman")
    if questnr==0 then
        ib:AddMsg("Hello again. Thanks for your help with the kobolds.")
        return
    end

    if questnr == 1 then
        local qstat = qb:GetStatus(questnr)
        if qstat == game.QSTAT_NO then
            ib:AddMsg("Oh, hello. Uhm... I, I... can I ask something of you?")
            ib:AddLink("Sure", "hole")
        elseif qstat == game.QSTAT_ACTIVE or qstat == game.QSTAT_SOLVED then
            ib:SetMsg("^^quest^")
            ib:AddMsg("Have you explored the ^hole^?")
            ib:AddLink("Yes", "finish quest")
        end
    elseif questnr == 2 then
        local qstat = qb:GetStatus(questnr)
        if qstat == game.QSTAT_NO then
            ib:AddMsg("^Kobolds^ under my bed? Can you help me?")
            ib:AddLink("Sure", "kobolds")
        elseif qstat == game.QSTAT_ACTIVE or qstat == game.QSTAT_SOLVED then
            ib:SetMsg("^^quest^")
            ib:AddMsg("Have you slayed the ^kobolds^?")
            ib:AddLink("Yes", "finish quest")
        end
    end
end

function topicHole()
    ib:SetTitle("Explore a hole")
    ib:SetButton("Back", "Hi")
    if questnr == 1 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("Well, I have been hearing noises every night for the last few weeks." ..
        " Last night, my husband ended up sleeping at the bar and I was slept alone with the noises." ..
        " I couldn't take it. I decided to try to find what was making the noise." ..
        " When I started moving the furniture around, I found a hole in the floorboards under a bed. Please, see where it leads!")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start Explore the hole Quest", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Explore the hole Quest", "finish quest")
        end
    elseif questnr == 2 then
        ib:AddMsg("Kobolds under my bed? Unbelievable.")
    else
        ib:AddMsg("Thanks for helping me.")
    end
end

function topicKobolds()
    ib:SetTitle("Slay kobolds")
    ib:SetButton("Back", "Hi")
    if questnr == 1 then
        ib:AddMsg("What you are talking about?")
    elseif questnr == 2 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("That can't be that the game developers build a hole under my bed with kobolds in!" ..
        " Please help me. Slay at least some kobolds, so I can sleep saver for a while. I give you some silver coins.")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start Slay kobolds Quest", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Slay kobolds Quest", "finish quest")
        end
    else
        ib:AddMsg("Thanks for slaying at least some of this beasts.")
    end
end

require("topic_list")
local tl = TopicList()
tl:SetDefault(topicDefault)
tl:AddTopics("hole", topicHole)
tl:AddTopics("kobolds", topicKobolds)
tl = questAddTopics(tl)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))