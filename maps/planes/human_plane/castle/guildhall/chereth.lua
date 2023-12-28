player = event.activator
npc = event.me

require("interface_builder")
ib = InterfaceBuilder()
require("quest_builder")
qb = QuestBuilder()

-- Guild checks
-- guild_tag is name like "Mercenary"
-- guild_stats -- game.GUILD_NO -- game.GUILD_IN -- game.GUILD_OLD
local function get_guild_stat(guild_tag)
    local guild_force = player:GetGuild(guild_tag)
    if guild_force ~= nil then
        return guild_force.subtype
    end
    return game.GUILD_NO
end

local guild_stat = get_guild_stat("Mercenary")

quests =
{
    {name = "Chereth's Eye", type = game.QUEST_KILLITEM}
}

quest_targets =
{
    {questnr=1, chance=1, amount=1, arch="spider_widow", name="Giant Black Widow", id=1}
}

quest_kill_items =
{
    {id=1, amount=1, type = "quest_object", icon = "eye.101", name = "Spider eye"}
}

function quest_description(questnr)
    if questnr == 1 then
        ib:SetDesc("Go deeper in the old guild cellar and search for a big black spider. Bring Chereth an eye of this spider.", 50, 0, 0, 0) -- ib:SetCoins(50, 0, 0, 0)
    end
end

function quest_reward(questnr)
    if questnr==1 then
        ib:SetMsg("Chereth smiles and gives you 50 coppers.")
        ib:SetCoins(50, 0, 0, 0)
        player:AddMoney(50, 0, 0, 0)
    end
end

require("scripts/npc_quest.lua")
addQuests()
questnr = qb:Build(player)

function topicDefault()
    ib:SetTitle("Greetings!")
    ib:SetMsg("Welcome to the Mercenary guild.\n\n")
    ib:AddMsg("I am Chereth, and I used to teach archery here before I was blinded in a fight with some devilish creatures.\n\n")
    ib:AddMsg("Now ^Taleus^ teaches those skills.\n\n")

    local join = "join"
    if guild_stat ~= game.GUILD_IN then
        if guild_stat == game.GUILD_OLD then
            join = "rejoin"
        end
        ib:AddMsg("I see you are not in our guild. Perhaps you think of " .. join .. " our guild?" ..
            " Then you should talk to ^Cashin^ upstairs.\n\n")
    end
    ib:AddMsg("Across the room there is my my dear friend ^Jahrlen^.\n\n")

    if questnr==0 then
        return
    end

    if questnr==1 then
        local qstat = qb:GetStatus(questnr)
        if qstat == game.QSTAT_NO then
            ib:AddMsg("Perhaps you can do for me a favour?")
            ib:AddLink("Favour?", "favour")
        else
            ib:AddMsg("You have the spider eye?")
            ib:AddLink("Finish " ..qb:GetName(questnr).. " quest", "finish quest")
        end
    end
end

local function topicSpiderEye()
    if questnr==1 then
        ib:SetTitle(qb:GetName(questnr))
        ib:SetMsg("|^^Quest^|")
        local qstat = qb:GetStatus(questnr)
        if qstat == game.QSTAT_NO then
            ib:AddMsg("Go deeper in the old guild cellar and search for a big black spider. Bring me an eye of this spider.\n\nDon't ask me for what i need this! I am blind, perhaps this is reason, or perhaps it's because i am the supply chief!\n\nIf you bring me the eye, i give you some coppers." )
            ib:AddLink("Start quest "..quests[questnr].name, "accept quest")
        else
            ib:AddMsg("You have the spider eye?")
            ib:AddLink("Finish quest "..quests[questnr].name, "finish quest")
        end
        return
    end
    topicDefault()
end

local function topCashin()
    ib:SetTitle("Cashin")
    ib:SetMsg("Cashin is our Guild Master.\n\n")
    ib:AddMsg("Speak to him, if you want join or leave the mercenaries.")
    ib:SetButton("Back", "hi")
end

local function topTaleus()
    ib:SetTitle("Taleus")
    ib:SetMsg("Taleus is our Archery Commander now. He took over archery training for me after I lost my sight.\n\n")
    ib:AddMsg("He has become an expert in all of the skills, and will be an excellent teacher for you.\n\n")
    ib:AddMsg("He is usually practicing on our archery ranges outside, but if he has " ..
        "gone off for more supplies someone at the range will surely know where you can find him.")
    ib:SetButton("Back", "hi")
end

local function topJahrlen()
    ib:SetTitle("Jahrlen")
    ib:SetMsg("Ah yes, dear old Jahrlen. If you looked at him you wouldn't guess he is over 200 years old, would you?\n\n")
    ib:AddMsg("He has a highly developed sense of humour, which is why we were laughing when you " ..
        "came down the stairs.\n\n")
    ib:AddMsg("He is our resident mage, and will probably be able to teach you some useful magic if you talk to him.")
    ib:SetButton("Back", "hi")
end

require("topic_list")
local tl = TopicList()
tl:SetDefault(topicDefault)
tl:AddTopics("cashin", topCashin)
tl:AddTopics("taleus", topTaleus)
tl:AddTopics("jahrlen", topJahrlen)
tl:AddTopics({"favour", "spidereye"}, topicSpiderEye)
tl = questAddTopics(tl)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))