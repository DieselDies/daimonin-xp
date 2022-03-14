-------------------------------------------------------------------------------
-- jahrlen.lua | Event
-- TALK on NPC at /planes/human_plane/castle/castle_040a 3 7
--
-- Jahrlen is a Chronomancer currently working with the Mercenary Guild in
-- Guild Hall.
--
-- QUESTS
--
-- 1. "Rat King of the Water Well"
-- Scenario: Jahrlen informs the player that the local water well is infested
--           with rats, making the water unsafe to drink. In exchange for 
--           killing the rat king, he will teach the player Probe.
-- Type    : KILLITEM
-- Level   : -
-- Required: -
-- Steps   : 1
-- Repeats : 0
-- Goal    : Kill the rat king and bring its tail to Jahrlen
-- Reward  : Wizardry Spells skill and Probe spell
-- Hidden  : No
--
-- 1. "Rusty Rod Retrieval"
-- Scenario: Jahrlen's old rod was stolen by a hobgoblin, and he would like the
--           player to retrieve it.
-- Type    : ITEM
-- Level   : -
-- Required: -
-- Steps   : 1
-- Repeats : 0
-- Goal    : Bring the rusty rod to Jahrlen
-- Reward  : Magic Bullet spell
-- Hidden  : No
-------------------------------------------------------------------------------
require("module/npc")
local mnpc = ScriptContext:GetModule("npc")
local player = ScriptContext:GetObject("player")
local npc = ScriptContext:GetObject("npc")
local ib = ScriptContext:GetUtility("ib")
local qb = ScriptContext:GetUtility("qb")

mnpc.locality = {"Guild Hall"}

local qname1 = "Rat King of the Water Well"
local qname2 = "Rusty Rod Retrieval"

qb:AddQuest(qname1, game.QUEST_KILLITEM)
qb:AddQuest(qname2, game.QUEST_ITEM)
qb:Build(player)

local qstat1 = qb:GetStatus(qb:GetQuestNr(qname1))
local qstat2 = qb:GetStatus(qb:GetQuestNr(qname2))

-- 
-- Helper functions
--

-- Helper fucntion for spell teaching
local function teachSpell(spell)
    local skill = game:GetSkillNr("wizardry spells")
    if player:FindSkill(skill) == nil then
        ib:AddMsg("\n\nFirst I will teach you the needed skill: ~wizardry spells~")
        player:AcquireSkill(skill, game.LEARN)
    end
    local spellno = game:GetSpellNr(spell)
    if player:DoKnowSpell(spellno) then
        ib:AddMsg("\n\nYou already know the spell '^"..spell.."^'!" )
    else
        player:AcquireSpell(spellno, game.LEARN)
        ib:AddMsg("\n\n|** Jahrlen teaches you learn the spell '^"..spell.."^'! **|")
    end
end

--
-- Main dialogue topics
--

function mnpc.extend.Greeting()
    ib:SetMsg("\n\nHello! I am Jahrlen, war ^Chronomancer^ of Thraal.\n\n")
    ib:AddMsg("I have been sent here to assist the Mercenaries.")

    if qstat1 == game.QSTAT_NO then
        ib:AddMsg("\n\nI can teach you the wizardry skill and the ^Probe^ and ^Magic Bullet^ spells. ")
        ib:AddMsg("But you will have to do something for me. Are you interested?")
        ib:AddLink("Please tell me about the quest", "quest")
    elseif qstat1 == game.QSTAT_ACTIVE or qstat1 == game.QSTAT_SOLVED then
        ib:AddMsg("\n\nHow have you progressed on your quest?")
        ib:AddLink("The Rat King is no longer", "quest complete")
        ib:AddLink("I haven't done it yet", "quest incomplete")
    end
end

function mnpc.quest.Offer(qnr)
    if qnr ~= 0 then
        local qname = qb:GetName(qnr)
        ib:SetTitle(qname)

        if qname == "Rat King of the Water Well" then
            if qstat1 == game.QSTAT_NO then
                ib:SetMsg("Yes, we could use some help.\n")
            end

            ib:AddMsg("\nIn the last few days we have noticed some problems with our main water source.\n")
            ib:AddMsg("\nIt seems that rats have invaded the caverns under our water well and are making the water unsafe to " ..
                    "drink.\n")
            ib:AddMsg("\nEnter the well and kill the Rat King!\n")
            ib:AddMsg("\nBring me his tail as a trophy and then I will teach you the ^Probe^ spell.\n")
            ib:AddMsg("\nThe well is located between the Guild and the shop, just east of here.")

            if qstat1 ~= game.QSTAT_NO then
                ib:AddMsg("\n\nHow have you progressed on your quest?")
                ib:AddLink("The Rat King is no longer", "quest complete")
                ib:AddLink("I haven't done it yet", "quest incomplete")
            end

                return true
        elseif qname == "Rusty Rod Retrieval" then
            ib:SetMsg("I was refurbishing a rusty old rod I found in a pile of rubbish. When it is repaired, and its magic is " ..
            "restored, it will actually be quite valuable.\n")
            ib:AddMsg("\nHowever, a nasty little hobgoblin by the name of ^Mahch^ crept in here late one night and stole it.\n")
            ib:AddMsg("\nTeach him a lesson he won't forget, and I will reward you by teaching you the ^Magic Bullet^ spell.\n")
            ib:AddMsg("\nThe guards have seen Mahch sneaking around the boxes outside the guild, but they have never been able " ..
                        "to catch him.")

            if qstat2 ~= game.QSTAT_NO then
                ib:AddMsg("\n\nHow have you progressed on your quest?")
                ib:AddLink("I've brought you the rod", "quest complete")
                ib:AddLink("I haven't done it yet", "quest incomplete")
            end

            return true
        end
    end
end

function mnpc.quest.Accept(qnr)
    local qname = qb:GetName(qnr)

    if qname == qname1 then
        ib:SetDesc("The rats in Guild Hall are making the water unsafe to drink. Jahrlen wants you to solve the problem.")
        ib:AddDesc("\n\nKill the Rat King and bring his tail to Jahrlen.")

        qb:RegisterQuest(1, npc, ib)
        local target = qb:AddQuestTarget(1, 0, 1, "rat_d", "Rat King")
        target:AddQuestItem(1, "quest_object", "tail_rat.101", "Rat King's tail")
        return true
    elseif qname == qname2 then
        qb:RegisterQuest(2, npc, ib)
        ib:SetDesc("Mahch the Hobgoblin has stolen Jahrlen's rusty rod. Retrieve the rod from Mahch and return it to Jahrlen.")
        qb:AddQuestItem(2, 1, "quest_object", "rod_light.101", "Rusty Rod")
        return true
    end
end

function mnpc.quest.Complete(qnr)
    local qname = qb:GetName(qnr)
    if qname == qname1 then
        ib:SetTitle("Quest Complete")
        ib:SetMsg("Very well done. Hopefully we won't have any more rat trouble for some time.\n\n")

        teachSpell("probe")

        ib:AddMsg("\n\n\n\n`Hint -- Using spells`")
        ib:AddMsg("\n\n|To use a spell, click the ~Spells~ button in the top-right of the game.\n")
        ib:AddMsg("Find the spell you want - ~Probe~ is in the ~Spirit~ tab. Click the spell and press ~F1~ through ~F8~ " ..
                    "to add it to your hotkeys.")
        ib:AddMsg("\n\nClose the menu and press the ~F-key~ you assigned it to. Then, press ~Ctrl~ " ..
                    "and use your ~Movement keys~ or ~Mouse~ to fire in a direction.")

        qb:Finish(1)
    elseif qname == qname2 then
        ib:SetMsg("Great! It seems Mahch had made himself a pretty good nest down there. I'm glad you made it back okay.\n\n")

        teachSpell("magic bullet")

        ib:AddMsg("\n\n\n\n`Hint -- Using spells (reminder)`")
        ib:AddMsg("\n\n|To use a spell, click the ~Spells~ button in the top-right of the game.\n")
        ib:AddMsg("Find the spell you want - ~Probe~ is in the ~Spirit~ tab. Click the spell and press ~F1~ through ~F8~ " ..
                    "to add it to your hotkeys.")
        ib:AddMsg("\n\nClose the menu and press the ~F-key~ you assigned it to. Then, press ~Ctrl~ " ..
                    "and use your ~Movement keys~ or ~Mouse~ to fire in a direction.")
        qb:Finish(2)
    end
end

--
-- Rumour/info topics
--

local function topChrono()
    ib:SetHeader("st_002", me)
    ib:SetTitle("Chronomancer")
    ib:SetMsg("\n\nYes, I am a master of the Chronomancers of Thraal.\n\n")
    ib:AddMsg("We are one of the more powerful wizard guilds. ")
    ib:AddMsg("Perhaps when you are higher in level and stronger...\n\n")
    ib:AddMsg("Hmm... If you ever meet ^Rangaron^ in your travels, tell him that Jahrlen has sent you.\n\n")
    ib:AddMsg("Don't ask me more now.")
    ib:SetButton("Back", "hi")
end

local function topRangaron()
    ib:SetHeader("st_004", me)
    ib:SetTitle("Rangaron")
    ib:SetMsg("\n\nI said 'Don't ask me more now'! You have problems with your ears??\n\n")
    ib:AddMsg("If you meet Rangaron, and I'm sure you will, then tell him what I told you.")
    ib:AddMsg("\nHis assistant Lon'Li'Uni'Sm may know where he is.")
    ib:SetButton("Back", "hi")
end

local function topProbe()
    ib:SetHeader("st_002", me)
    ib:SetTitle("Probe")
    ib:SetMsg("\n\nI can teach you the ~Probe~ spell.\n\n")
    ib:AddMsg("It is one of the most useful information spells you can learn!\n\n")
    ib:AddMsg("Cast on unknown creatures it will grant you knowledge of their powers and weaknesses.\n\n")
    ib:AddMsg("The spell itself is very safe. Creatures will not notice that they were probed. ")
    ib:AddMsg("They will not get angry or attack.")
    ib:SetButton("Back", "hi")
end

local function topMagicBullet()
    ib:SetHeader("st_002", me)
    ib:SetTitle("Magic Bullet")
    ib:SetMsg("\n\nI can teach you the ~Magic Bullet~ spell.\n\n")
    ib:AddMsg("This can be used to attack enemies from a distance.\n\n")
    ib:AddMsg("The more powerful you become in the art of Wizardry Spells, the more damage ")
    ib:AddMsg("your Magic Bullet will do.\n\n")
    ib:AddMsg("But be careful with its use: a Magic Bullet will travel until it hits something, ")
    ib:AddMsg("be it a wall or a monster that could be beyond your range of vision. Be assured that ")
    ib:AddMsg("a monster you disturb like this will hunt you down!")
    ib:SetButton("Back", "hi")
end

local function topMahch()
    ib:SetHeader("st_002", me)
    ib:SetTitle("Mahch")
    ib:SetMsg("\n\nYes, he is a nasty little hobgoblin.\n\n")
    ib:AddMsg("He creeps around at night stealing things.\n\n")
    ib:AddMsg("We have tried to see where his bolt hole is, and we think it might be somewhere ")
    ib:AddMsg("close to some boxes outside of the Mercenery guild.")
    ib:SetButton("Back", "hi")
end

tl = TopicList()

tl:AddTopics("chronomancer", topChrono)
tl:AddTopics("rangaron", topRangaron)
tl:AddTopics("probe", topProbe)
tl:AddTopics("magic bullet", topMagicBullet)
tl:AddTopics("mahch", topMahch)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
