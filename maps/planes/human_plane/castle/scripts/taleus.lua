player = event.activator
npc = event.me

require("interface_builder")
ib = InterfaceBuilder()
require("quest_builder")
qb = QuestBuilder()

to_train =
{
    {skill_name = "bow archery", icon = "bow_short.101"},
    {skill_name = "crossbow archery", icon = "crossbow_small.101"},
    {skill_name = "sling archery", icon = "sling_small.101"}
}

quests =
{
    {name = "Rats in Stonehaven?", type = game.QUEST_KILLITEM}
}

quest_targets =
{
    {questnr=1, chance=1, amount=1, arch="goblin", name="Hagvash", id=1}
}

quest_kill_items =
{
    {id=1, amount=1, type = "quest_object", icon = "power_crystal.101", name = "Raiding Party Clue"}
}

function quest_description(questnr)
    if questnr == 1 then
        ib:SetDesc("Investigate the noise from first building on the eastern road.")
        ib:AddIcon("Learn Archery skill of Sling ", "sling_small.101", "Fastest, but hits lowest of the three")
        ib:AddIcon("Learn Archery skill of Bow ", "bow_short.101", "Balanced between fast and strong")
        ib:AddIcon("Learn Archery skill of Crossbow ", "crossbow_small.101", "Strongest, but slowest of the three")
    end
end

function quest_reward(questnr)
    if questnr == 1 then
			  ib:SetMsg("Very well done! It was worse than I thought. I wonder where those kobolds came from? I thought we'd driven most of them out.\n\n")
		  	ib:AddMsg("I will take the crystal you found to Jahrlen, he might be able to understand it.\n\n")
			  ib:AddMsg("Now what you want to learn?")
        ib:AddSelect("Learn Archery skill of Sling ", "reward sling", "sling_small.101", "Fastest, but hits lowest of the three")
        ib:AddSelect("Learn Archery skill of Bow ", "reward bow", "bow_short.101", "Balanced between fast and strong")
        ib:AddSelect("Learn Archery skill of Crossbow ", "reward crossbow", "crossbow_small.101", "Strongest, but slowest of the three")
        return 1 -- we don't want npc_quest.lua to finish our quest in this case
    end
end

function topicReward(name)
    if questnr == 1 then
        local skill_number = -1
        if name == "bow" then
            ib:SetTitle("Bow archery")
            skill_number = game:GetSkillNr("bow archery")
        elseif name == "crossbow" then
            ib:SetTitle("Crossbow archery")
            skill_number = game:GetSkillNr("crossbow archery")
        elseif name == "sling" then
            ib:SetTitle("Sling archery")
            skill_number = game:GetSkillNr("sling archery")
        else
            ib:SetTitle("Reward")
			      ib:SetMsg("|".. npc.name .." looks confused.|\n\nReward " .. name .."?")
            return
        end

        ib:SetMsg("Ah, you chose " .. name .." archery. An excellent choice!\n\n")

        local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
        if skill == nil then
            ib:AddMsg("|".. npc.name .." teaches you an ancient skill.|\n\n")
            player:AcquireSkill(skill_number, game.LEARN)
            if name == "bow" then
                player:CreateObjectInsideEx("bow_short", game.IDENTIFIED,1)
                player:CreateObjectInsideEx("arrow", game.IDENTIFIED,20)
                ib:AddMsg("Here you have a bow and some arrows.")
            elseif name == "crossbow" then
                player:CreateObjectInsideEx("crossbow_small", game.IDENTIFIED,1)
                player:CreateObjectInsideEx("bolt", game.IDENTIFIED,20)
                ib:AddMsg("Here you have a crossbow and some bolts.")
            elseif name == "sling" then
                player:CreateObjectInsideEx("sling_small", game.IDENTIFIED,1)
                player:CreateObjectInsideEx("sstone", game.IDENTIFIED,20)
                ib:AddMsg("Here you have a sling and some stones.")
            end
        else
            ib:AddMsg("|".. npc.name .." teaches you some of his tricks.|\n\n")
            player:SetSkill(game.TYPE_SKILL, skill_number, 0, 1000) -- +exp
            ib:AddMsg("Here you have some coins to buy some ammo.")
            ib:SetCoins(0, 5, 0, 0)
            player:AddMoney(0, 5, 0, 0)
        end
        qb:Finish(1)
    else
        ib:SetTitle("Reward")
			  ib:SetMsg("I only give rewards to players doing quests for me.")
    end
end


if not module_guildsLOADED then
    require("module/guilds")
end
local gstat = module_guildsGetStatus("Mercenary", player)

local skill_bow = game:GetSkillNr("bow archery")
local skill_cbow = game:GetSkillNr("crossbow archery")
local skill_sling = game:GetSkillNr("sling archery")

require("scripts/npc_quest.lua")
addQuests()
questnr = qb:Build(player)

local QStatus = qb:GetStatus(1)

function topicDefault()
    ib:SetTitle("Greetings")
    if questnr==0 then
        ib:AddMsg("Hello again. Thanks for your help with the kobolds.")
        return
    end

    -- taleus only give quest to mercenaries or guildless chars
    if gstat == game.GUILD_IN or module_guildsPlayerGuildless(player) then
        if questnr == 1 then
            local qstat = qb:GetStatus(questnr)
            if qstat == game.QSTAT_NO then
                ib:SetMsg("Hello, mercenary. I am Archery Commander Taleus.\n\n")
                ib:AddMsg("I have taken over from my mentor, ^Chereth^, since she lost her eyes.\n\n")
                ib:AddMsg("Well, I know a lot about ^archery^ and I ^train^ members of the mercenary guild.\n\n")
                ib:AddMsg("Perhaps you can help me on a ^problem^?")
                ib:AddLink("Problem", "problem")
            elseif qstat == game.QSTAT_ACTIVE or qstat == game.QSTAT_SOLVED then
                ib:SetMsg("^^quest^")
                ib:AddMsg("Could you solve the ^problem^?")
                ib:AddLink("Yes", "finish quest")
            end
        end
    else
        ib:SetMsg("I'm sorry, but I cannot teach you due to your guild.")
        ib:AddMsg(" You can either join the Mercenary guild or leave your current guild.")
    end
end

function topicProblem()
    ib:SetTitle("Rats in Stonehaven?")
    ib:SetButton("Back", "Hi")
    if questnr==1 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("We have reports about strange noises from around one of the buildings on the east side of the town.\n\n")
        ib:AddMsg("The castle guards think it is rats and won't look into it. I must remain here in case my shipment arrives, and most other warriors are otherwise occupied. It would be great if you could investigate and take care of any problems.\n\n")
        ib:AddMsg("It seems most of the noises come from the first building on the eastern road. The woman who lives there will tell you more. Just follow this road south to the intersection by the main gates. Then go east and follow the road to the first house on the right hand side.")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start Rats in Stonehaven Quest", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Rats in Stonehaven Quest", "finish quest")
        end
    else
        ib:AddMsg("Very well done! Thanks again for your help.")
    end
end

function topicChereth()
    ib:SetTitle("Chereth")
    ib:SetMsg("Yes, Chereth lost her eyes in a major battle. When you find her, she can tell you more.")
    ib:SetButton("Back", "hi")
end

function topicArchery()
    ib:SetTitle("Archery")
    ib:SetMsg("There are the three different archery skills.\n")
    ib:AddMsg("\nBow Archery is the most common, firing arrows.\n")
    ib:AddMsg("\nSling Archery allows fast firing stones with less damage.\n")
    ib:AddMsg("\nCrossbow Archery uses x-bows and bolts. Slow but powerful.\n")
    ib:SetButton("Back", "hi")
end

require("/scripts/npc_trainer.lua")
require("topic_list")
tl = TopicList()
tl:SetDefault(topicDefault)
tl:AddTopics("problem", topicProblem)
tl:AddTopics("archery", topicArchery)
tl:AddTopics("chereth", topicChereth)
tl:AddTopics("reward (.*)", topicReward)
tl = trainerAddTopics(tl)
tl = questAddTopics(tl)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))