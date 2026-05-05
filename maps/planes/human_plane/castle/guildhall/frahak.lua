player = event.activator
npc = event.me

require("interface_builder")
ib = InterfaceBuilder()
require("quest_builder")
qb = QuestBuilder()

-- skill_name must be the correct lua definition for the skill, icon must be a valid icon
to_train =
{
  {skill_name = "Find Traps", icon = "tspikes.101"},
  {skill_name = "Remove Trap", icon = "tspikes.101"},
}

quests =
{
    {name = "Ogre Chief Frah'aks Letter", type = game.QUEST_ITEM},
    {name = "Frah'aks Mushrooms", type = game.QUEST_KILLITEM},
    {name = "Kill Kobold Shaman", type = game.QUEST_KILLITEM}
}

quest_items =
{
    {questnr=1, amount=1, type = "quest_object", icon = "letter.101", name = "Frah'aks Letter"}
}

quest_targets =
{
    {questnr=2, chance=2, amount=2, arch="fungus", name="Giant Fungus", id=1},
    {questnr=3, chance=1, amount=1, arch="kobold_shaman", name="Kobold Shaman", id=2}
}

quest_kill_items =
{
    {id=1, amount=2, type = "quest_object", icon = "plant_mushroom1.101", name = "Mushroom"},
    {id=2, amount=1, type = "quest_object", icon = "tooth.101", name = "Shaman tooth"}
}

function quest_description(questnr)
    if questnr == 1 then
        ib:SetDesc("Kill kobold chief. Bring Frah'ak his note.")
        ib:AddIcon("Find Traps Skill", "skill.101", "")
    elseif questnr == 2 then
        ib:SetDesc("Kill big mushrooms. Bring Frah'ak some mushrooms.")
        ib:AddIcon("Frah'aks Amulet", "amulet.101", "")
    elseif questnr == 3 then
        ib:SetDesc("Kill kobold shaman. Bring Frah'ak a shaman tooth.")
        ib:AddIcon("Remove Traps Skill", "skill.101", "")
    end
end

function quest_reward(questnr)
    if questnr == 1 then
        ib:SetMsg("Ashahk! Yo bring me note!\nKobold chief bad time now, ha?\nNow me will teach you find traps!\n")
        local skill_number = game:GetSkillNr('find traps')
        local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
        if skill == nil then
            ib:AddMsg("|Frah'ak teaches you an ancient skill.|")
            player:AcquireSkill(skill_number, game.LEARN)
        else
            ib:AddMsg("|Frah'ak teaches you some of his tricks.|")
            player:SetSkill(game.TYPE_SKILL, skill_number, 0, 1000) -- +exp
        end
        ib:AddMsg("\n\nHelp Frah'ak more and Frah'ak rewards you more.")
        ib:AddLink("What you want next?", "hello")
    elseif questnr == 2 then
        ib:SetMsg("Ashahk! Yo bring me mushrooms!\nNow me will give you mighty amulet!\n")
        ib:AddMsg("|Frah'ak gives you an amulet.|")
        local amulet = game:LoadObject("arch amulet_generic\nidentified 1\nname Frah'ak Amulet\nresist_death 20\nitem_level 5\nend")
        assert(amulet, "Could not create amulet!")
        amulet.message = "Best amulet in world! From mighty Frah'ak. Ogre chief!"
        amulet:MakeEgo(game.EGOITEM_MODE_PLAYER, player.name)
        amulet:InsertInside(player)
        ib:AddMsg("\n\nHelp Frah'ak more and Frah'ak rewards you more.")
        ib:AddLink("What you want next?", "hello")
    elseif questnr == 3 then
        ib:SetMsg("Ashahk! Yo bring me tooth from shaman!\nKobold shaman bad time now, ha?\nNow me will teach you remove traps!\n")
        local skill_number = game:GetSkillNr('remove trap')
        local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
        if skill == nil then
            ib:AddMsg("|Frah'ak teaches you an ancient skill.|")
            player:AcquireSkill(skill_number, game.LEARN)
        else
            ib:AddMsg("|Frah'ak teaches you some of his tricks.|")
            player:SetSkill(game.TYPE_SKILL, skill_number, 0, 1000) -- +exp
        end
    end
end

require("scripts/npc_quest.lua")
addQuests()
questnr = qb:Build(player)

local function topicDefault()
  ib:SetTitle("Ogre Chief Frah'ak")

  if questnr==0 then
    ib:AddMsg("Ashahk! Yo want me teaching yo more trap skills?\nWill teach for money.\n")
    ib:AddLink("Yeah, show me your skills.", "training")
    return
  end

  if questnr==1 then
    local qstat = qb:GetStatus(questnr)
    if qstat == game.QSTAT_NO then
      ib:SetMsg("Yo shut up.\nYo grack zhal hihzuk alshzu...\nMe mighty ogre chief.\nMe ^warrior^, will destroy yo. They come.\nGuard and ^kobolds^ will die then.")
      ib:AddLink("Kobolds?", "kobolds")
    else
      ib:SetMsg("^^quest^")
      ib:AddMsg("You have the letter from ^kobolds^?")
      ib:AddLink("Yes", "finish quest")
    end
  end

  if questnr==2 then
    local qstat = qb:GetStatus(questnr)
    if qstat == game.QSTAT_NO then
      ib:SetMsg("Down there is shitty shaman. You kill him!\n\nDo this for mighty ogre chief Frah'ak. But first bring me some ^mushrooms^. Frah'ak needs mushrooms. You help Frah'ak, me help you!")
      ib:AddLink("Mushrooms?", "mushrooms")
    else
      ib:SetMsg("^^quest^")
      ib:AddMsg("You have ^mushrooms^?")
      ib:AddLink("Yes", "finish quest")
    end
  end

  if questnr==3 then
    local qstat = qb:GetStatus(questnr)
    if qstat == game.QSTAT_NO then
      ib:AddMsg("Down there is shitty shaman. You kill him!\n\nDo this for mighty ogre chief Frah'ak. And Frah'ak teach you Remove Traps skill!")
      ib:AddLink("Shaman?", "shaman")
    else
      ib:SetMsg("^^quest^")
      ib:AddMsg("You have killed nasty ^shaman^?")
      ib:AddLink("Yes", "finish quest")
    end
  end
end

local function topicWarrior()
    ib:SetTitle("Warrior")
    ib:SetButton("Back", "Hi")
    if questnr==1 then
        ib:AddMsg("Me big chief. Me ogre destroy you.\nStomp on. Dragon kakka." )
    else
        ib:AddMsg("Me big chief. You proved Frah'ak you are strong warrior.")
    end
end

local function topicKobolds()
    ib:SetTitle("Kobolds")
    ib:SetButton("Back", "Hi")
    if questnr==1 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("Kobolds traitors!\nGive gold for note, kobolds don't bring note to ogres.\nMe tell you: Kill kobold chief!\nMe will teach you find traps skill!\nShow me note i will teach you.\nKobolds in hole next room. Secret entry in wall." )
        ib:AddMsg("\n\nGet Frah'aks Letter.")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start the Ogre Chief Frah'aks Letter Quest", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Ogre Chief Frah'aks Letter Quest", "finish quest")
        end
    else
        ib:AddMsg("Haha, you slaying kobolds was fun.")
    end
end

local function topicMushrooms()
    ib:SetTitle("Mushrooms")
    ib:SetButton("Back", "Hi")
    if questnr==2 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("Go down, search cauldron with stinky kobold soup, go hidden hole, kobolds are sneaky!\n\nYou kill big mushrooms! Bring mushrooms to Frah'ak. Frah'aks gives you mighty amulet. Best amulet in world!")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start Frah'aks Mushrooms Quest", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Frah'aks Mushrooms Quest", "finish quest")
        end

    elseif questnr == 0 or questnr > 2 then
        ib:AddMsg("Haha, you bringing mushrooms. Frah'ak laughing the hole day!")
    else
        ib:AddMsg("|Frah'ak looks angry.|")
    end
end

local function topicShaman()
    ib:SetTitle("Shaman")
    ib:SetButton("Back", "Hi")
    if questnr==3 then
        ib:SetMsg("^^quest^")
        local qstat = qb:GetStatus(questnr)
        ib:AddMsg("Go down. Find shaman. You kill him! Bring me his tooth.\n\nDo this for mighty ogre chief Frah'ak. And me teach you remove traps!")
        quest_description(questnr)

        if qstat == game.QSTAT_NO then
            ib:AddLink("Start Kill Shaman quest for Frah'ak", "accept quest")
        elseif qstat == game.QSTAT_SOLVED then
            ib:AddLink("Finish Frah'aks Shaman Quest", "finish quest")
        end
    elseif questnr==0 then
        ib:AddMsg("Haha, you slaying shaman. Frah'ak is pleased. Frah'ak loves shaman tooth!")
    else
        ib:AddMsg("|Frah'ak looks angry.|")
    end
end

require("/scripts/npc_trainer.lua")
require("topic_list")
tl = TopicList()
tl:SetDefault(topicDefault)
tl:AddTopics("warrior", topicWarrior)
tl:AddTopics("kobolds", topicKobolds)
tl:AddTopics("mushrooms", topicMushrooms)
tl:AddTopics("shaman", topicShaman)

tl = trainerAddTopics(tl)
tl = questAddTopics(tl)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))