----------------------------------------------------------------------
-- cashin.lua -- TALK on NPC at castle_030a 11 10
--
-- Guildmaster Cashin is the Guildmaster of the Mercenary Guild.
-- He is a serious man, especially about the guild.
--
-- But his personality must be balanced with his gameplay function as
-- new players' first real link (Fanrir doesn't count) to the gameworld.
-------------------------------------------------------------------------------
-- QUESTS
--
-- 1. "The Mercenary Guild Quest":
-- Requirements: None.
-- Purpose     : Intended as the first 'real' quest
--               (ie, Fanrir can safely be skipped).
-- Scenario    : The Ant Scout Leader in the guild cellar has Cashin's helm.
-- Goal        : Kill the ant and return the helm to Cashin.
-- Reward      : Merc Guild membership and Cashin's helm.
-------------------------------------------------------------------------------
-- SERVICES
---------------------------------------------------------------------------------

if not module_guildsLOADED then
    require("module/guilds")
end

require("module/npc")
local mnpc = ScriptContext:GetModule("npc")
local player = ScriptContext:GetObject("player")
local npc = ScriptContext:GetObject("npc")
local ib = ScriptContext:GetUtility("ib")
local qb = ScriptContext:GetUtility("qb")
local gstat = module_guildsGetStatus("Mercenary", player)

mnpc.locality = {"Guild Hall"}

-------------------
-------------------
qb:AddQuest("The Mercenary Guild Quest", game.QUEST_KILLITEM)
local questnr = qb:Build(player)

function mnpc.extend.Greeting()
    if gstat == game.GUILD_NO then
        ib:SetMsg("Greetings! I am ^" .. npc:GetName() .. "^. Welcome to the " ..
                "^Mercenary Guild^ of ^Thraal^!\n")
        ib:AddMsg("\nOur troops are an important part of the imperial " ..
                "defence.\n")

        if qb:GetStatus(qb:GetQuestNr("The Mercenary Guild Quest")) == game.QSTAT_NO then
            ib:AddMsg("\nYou look like you have some potential. Do you " ..
                        "want to join our guild? You really would be welcome " ..
                        "in our ranks.")
            ib:AddLink("Yes, I would like to join the Mercenary Guild.",
                        "join")
            ib:AddLink("No thanks, maybe later.", "")
            ib:SetLHSButton("Services")
        elseif questnr > 0 then
            ib:AddMsg("\nI hope that ^quest^ I gave you isn't proving too " ..
                        "difficult for you.")
            ib:SetLHSButton("Quest")
        end
        elseif gstat == game.GUILD_OLD then
        if math.random() >= 0.50 then
            ib:SetMsg("Ah! Look who's back?\n")
        else
            ib:SetMsg("Well if it isn't ~ex~-Guildmember " .. player.name ..
                      ".\n")
        end

        ib:AddMsg("\nAre you ready to rejoin the guild yet? Thraal needs " ..
                  "all the defenders it can get nowadays.")
        ib:AddLink("Yes, I would like to rejoin the Mercenary Guild.",
                   "rejoin")
        ib:AddLink("Not now thanks, maybe later.", "")
        ib:SetLHSButton("Services")
    elseif gstat == game.GUILD_OLD then
        if math.random() >= 0.50 then
            ib:SetMsg("Ah! Look who's back?\n")
        else
            ib:SetMsg("Well if it isn't ~ex~-Guildmember " .. player.name ..
                      ".\n")
        end

        ib:AddMsg("\nAre you ready to rejoin the guild yet? ^Thraal^ needs " ..
                  "all the defenders it can get nowadays.")
        ib:AddLink("Yes, I would like to rejoin the Mercenary ^Guild^.",
                   "rejoin")
        ib:AddLink("Not now thanks, maybe later.", "")
        ib:SetLHSButton("Services")
    else
        ib:SetMsg("Hello Guildmember " .. player.name .. ".\n")
        ib:AddMsg("\n|** You salute each other **|\n")

        ---------
        -- Player has completed all quests.
        ---------
        if questnr == 0 then
            ib:SetMsg("I have nothing more for you to do.\n")
            ib:AddMsg("\nThe guild values experience. Go and get some.")
            ib:SetLHSButton("Services")
        ---------
        -- Next quest is disallowed (ie, player does not meet level/skill req).
        ---------
        elseif questnr < 0 then
            ib:SetMsg("I have nothing for you to do at the moment.\n")
            ib:AddMsg("\nThe guild values experience. Come back later.")
            ib:SetLHSButton("Services")
        ---------
        -- Player is eligible for a quest.
        ---------
        else
            ib:AddMsg("\nAs a member you are eligible to take guild ^quests^.")
            ib:SetLHSButton("Quest")
            ib:SetRHSButton("Services")
        end
    end
end

function mnpc.quest.Offer(qnr)
    ---------
    -- By converting qnr to qname we can then test for specific quest names
    -- which makes the hook robust if subsequently quests are added to (or
    -- removed from) within the current list (thus changing the nr sequence).
    ---------
    if qnr ~= 0 then
        local qname = qb:GetName(qnr)
        if qname == "The Mercenary Guild Quest" then
            if qnr < 0 then
                ib:SetMsg("I have nothing for you at the moment.\n")
                ib:AddMsg("\nThe guild values experience. Come back later.")
            else
		if qb:GetStatus(qnr) == game.QSTAT_NO then
                ib:SetMsg("Before you can join the guild I have a small " ..
                            "task for you.\n")
                ib:AddMsg("\nWe have had a problem with giant ants for " ..
                            "some time now. See this hole to the old guild " ..
                            "cellar beside me? One of those silly ants down " ..
                            "there has stolen my old helmet!\n")
                ib:AddMsg("\nEnter the hole and kill the ants! Don't " ..
                            "worry, they are weak.\n")
                ib:AddMsg("\nBring back the helmet and you can join the " ..
                            "guild.\n")
                ib:AddMsg("\nThere are four rooms in the cellar. I think the " ..
                            "Ant Scout Leader in the fourth room has my helmet.")
                ---------
                -- Lets give a hint to the newbs.
                ---------
                if player.level <= 2 then
                    ib:AddMsg("\n\n|Hint -- Close Combat|\n")
                    ib:AddMsg("\nHm, you don't look too experienced with " ..
                                "your weapon... Well, here is a tip from an " ..
                                "old wardog.\n")
                    ib:AddMsg("\nWhen you get down there, try fighting a " ..
                                "few ants in the first three rooms before " ..
                                "going for the Scout Leader. They won't " ..
                                "attack you until you attack them.\n")
                    ib:AddMsg("\nWhen you're ready, go for the Scout " ..
                                "Leader. He is a lot more aggressive and " ..
                                "will chase you on sight. Don't show him any " ..
                                "fear!\n")
                    ib:AddMsg("\nIf you run away like a coward he'll have " ..
                                "time to recover from his wounds, so it is " ..
                                "important that you keep on the offensive.\n")
                    ib:AddMsg("\nOh, and I wouldn't try going any deeper " ..
                                "into the nest just yet...")

                    if player:GetQuest("Find Fanrir's Lunch") then
                        ib:AddMsg("\n\nDon't forget what Fanrir told you " ..
                                    "about eating food to recover health.")
                    end
                end
                else
	            ib:SetMsg("How has your quest been progressing?")
		    ib:AddLink("I slew the ant and recovered your helm", "quest complete")
		    ib:AddLink("Slow, but I'm working in it", "quest incomplete")
		end
            end
            return true
        end
    end
end

function mnpc.quest.Accept(qnr)
    local qname = qb:GetName(qnr)

    if qname == "The Mercenary Guild Quest" then
        ib:SetDesc("Enter the hole in the floor near Cashin in the " ..
                "Guild Hall Mercenary Guild.\n")
        ib:AddDesc("\nSlay the Ant Scout Leader and retrieve Cashin's " ..
                "helm.")

        qb:RegisterQuest(1, npc, ib)
        local target = qb:AddQuestTarget(1, 1, 1, "ant_red", "Ant Scout Leader")
        target:AddQuestItem(1, "quest_object", "helm_leather.101", "Cashin's helm")
        require("/scripts/first_weapon")
        return true
    end
end

function mnpc.quest.Complete(qnr)
    local qname = qb:GetName(qnr)
    if qname == "The Mercenary Guild Quest" then
        ib:SetTitle(qname)
        ib:SetMsg("Very well done! As promised, I will make you a " ..
                    "member of the ~Mercenary Guild~.\n")
        ib:AddMsg("\n|** " .. npc.name .. " enters your name in the " ..
                    "member roll **|\n")
        ib:AddMsg("\nWelcome, Guildmember " .. player.name .. "!\n")
        ib:AddMsg("\n|** " .. npc.name .. " looks fondly at his helmet " ..
                    "for a moment **|\n")
        ib:AddMsg("\nTell you what. You should also take this. You've " ..
                    "earned it.")
        ib:AddIcon("Membership of the ~Mercenary Guild~!", "guild_merc",
                    "", 0)
        ib:AddIcon("Cashin's old helm", "helm_leather.101",
                    "It will protect you well, as it did me.")

        local helm = player:CreateObjectInside("helm_leather", game.IDENTIFIED)
        assert(helm, "Could not create helm!")
        helm.name = "Cashin's old helm"
        helm.f_is_named = 1
        if not player:GetEquipment(game.EQUIP_HELM) then
            player:Apply(helm, game.APPLY_ALWAYS)
        end
        module_guildsJoin("Mercenary", player)

        return true
    end
end

function mnpc.replace.Services()
    ib:SetMsg("I'm the guildmaster of our local branch of the ^Mercenary Guild^.")
    ib:AddMsg(" As part of the ^Thraal^ army corps, we are reclaiming this " ..
              "plane after the defeat of Moroch.")
    ib:AddMsg("\n\nWhat can I do for you?")

    if gstat == game.GUILD_NO and questnr ~= 0 then
        ib:SetMsg("So you want to join the guild?\n")
        ib:AddMsg("\n|** " .. npc.name .. " gives you the once over " ..
                  "again **|\n")
        ib:AddMsg("\nWell with the ogre problem here in the Province and " ..
                  "Moroch causing untold trouble all over, a person of " ..
                  "your apparent calibre would be more than welcome.\n")
        ib:AddMsg("\nBut first I need you to prove your mettle by " ..
                  "completing a simple ^quest^.")
        ib:SetLHSButton("Quest")
    end
    return true
end

function mnpc.background.Topic(subject)
    subject = subject or ""
    if subject == "thraal" then
        ib:SetTitle("The Army of Thraal")
        ib:SetMsg("The Thraal started off as a ragtag band of humans, simply trying " ..
                  "desperately to survive. In recent years, however, we've turned " ..
                  "our focus to taking back our homes and destroying Moroch.")
        
        if player.race ~= "giant" then
            ib:AddMsg("\n\nWe've managed to get help from other races, even a handful " ..
                      "of ogres. I'm not quite sure I fully trust them yet, though.")
        end
    elseif subject == "guild" or string.find(subject, "^mercenar") ~= nil then
        ib:SetTitle("The Mercenary Guild")
        ib:SetMsg("As part of the ^Thraal^ army corps, we are reclaiming this " ..
                  "plane after the defeat of Moroch.")
        ib:AddMsg("\n\nWe're only a small outpost of the Guild. Myself, ^Jahrlen^, " ..
                  "^Chereth^, and ^Taleus^ assigned here, but we get plenty of help " ..
                  "from the locals.")
    elseif subject == "chereth" then
        ib:SetTitle("Commander Chereth")
        ib:SetMsg("Former Archery Commander Chereth is now our Supply " ..
                 "Chief.\n")
        ib:AddMsg("\nAlthough she was seriously wounded in battle she " ..
                  "is still a great expert in archery.")
    elseif subject == "jahrlen" then
        ib:SetTitle("Chronomancer Jahrlen")
        ib:SetMsg("Jahrlen is our guild mage.\n")
        ib:AddMsg("\nOf course, normally we don't have a guild mage, " ..
                  "since we are mercenaries. But we are at war here " ..
                  "and he was assigned to us, so we treat him as one " ..
                  "of our own.\n")
        ib:AddMsg("\nIn fact he is a high level chronomancer and we " ..
                  "are honored to have him help us.\n")
        ib:AddMsg("\nHe is normally downstairs in the strategy room.")
    elseif subject == "taleus" then
        ib:SetTitle("Commander Taleus")
        ib:SetMsg("Commander Taleus has taken over for Commander ^Chereth^ as " ..
                  "our local archery instructor. He'll never tell you this, but " ..
                  "he's still a bit fresh. He'll get you started with the basics, though.")
        ib:AddMsg("\n\nHe's currently on an assignment in Stonehaven, helping a " ..
                  "citizen there. If you're looking for training, he should be " ..
                  "able to help you get started.")
    else
        ib:SetTitle(npc:GetName())
        ib:SetMsg("I joined the ^guild^ 15 years ago when I came of age. My village " ..
                  "was on the verge of destruction by a large battalion of demons, " ..
                  "so I fled with nowhere to go. When I encountered a man from the " ..
                  "guild, he helped me get my feet on the ground and get started in " ..
                  "the guild.")
    end
    
    return true
end
mnpc:AddTopics("background", "(thraal)")
mnpc:AddTopics("background", "(chereth)")
mnpc:AddTopics("background", "(jahrlen)")
mnpc:AddTopics("background", "(taleus)")
mnpc:AddTopics("background", "(guild)")
mnpc:AddTopics("background", "(mercenary?i?e?'?s?%s?.*)")
mnpc:AddTopics("background", "(" .. npc:GetName() .. ")")

--tl:AddTopics({ "(chereth)", "(jahrlen)", "(taleus)" }, topic_backgroundMembers)

-------------------
-------------------
local function topic_servicesJoin()
    ib:SetHeader("st_005", npc)
    local qnr = qb:GetStatus(qb:GetQuestNr("The Mercenary Guild Quest"))

    ---------
    -- Player is not a guildmember and never has been (means he can not have
    -- done the first quest).
    ---------
    if gstat == game.GUILD_NO and qnr ~= 0 then
        ib:SetMsg("So you want to join the guild?\n")
        ib:AddMsg("\n|** " .. npc.name .. " gives you the once over " ..
                  "again **|\n")
        ib:AddMsg("\nWell with the ogre problem here in the Province and " ..
                  "Moroch causing untold trouble all over, a person of " ..
                  "your apparent calibre would be more than welcome.\n")
        ib:AddMsg("\nBut first I need you to prove your mettle by " ..
                  "completing a simple ^quest^.")
        ib:SetLHSButton("Quest")
        ib:SetRHSButton("Services")
    else
        ---------
        -- Player has already completed the quest, but somehow isn't in the guild.
        ---------
        if qnr == 0 and gstat == game.GUILD_NO then
            ib:SetMsg("Well, I must say that I am still very grateful for your services.")
            ib:AddMsg("\nI'm not sure why you aren't in the guild, but you're welcome to join us!")
            module_guildsJoin("Mercenary", player)
        ---------
        -- Player used to be a guildmember but left.
        ---------
        elseif gstat == game.GUILD_OLD then
            ib:SetMsg("|** " .. npc.name .. " frowns, but then his face " ..
                      "relaxes **|\n")
            ib:AddMsg("\nWell times are tough and good mercenaries don't " ..
                      "grow on trees, so no benefit in recriminations.\n")
            ib:AddMsg("\nWelcome back, Guildmember " .. player.name .. "!")
            module_guildsJoin("Mercenary", player)
        ---------
        -- Player is currently a guildmember.
        ---------
        else
            ib:SetMsg("|** " .. npc.name .. " looks down the member roll " ..
                      "**|\n")
            ib:AddMsg("\nErr... I admire your enthusiasm but you already " ..
                      "joined the guild.")
        end

        if qnr > 0 then
            ib:SetLHSButton("Quest")
            ib:SetRHSButton("Services")
        else
            ib:SetLHSButton("Services")
        end
    end
end

-------------------
-------------------
local function topic_servicesLeave()
    local qnr = qb:GetStatus(qb:GetQuestNr("The Mercenary Guild Quest"))

    ib:SetHeader("st_005", npc)
    ib:SetMsg("|** " .. npc.name .. " looks down the member roll **|\n")

    if gstat ~= game.GUILD_IN then
        ib:AddMsg("\nAs you aren't a guildmember, I can't say I'm sorry " ..
                  "to lose you.")
    elseif module_guildsLeave("Mercenary", player) then
        ib:AddMsg("\nSorry to lose you, Guildmember " .. player.name .. ".")
    end

    if qnr > 0 then
        ib:SetLHSButton("Quest")
        ib:SetRHSButton("Services")
    else
        ib:SetLHSButton("Services")
    end
end

local tl = ScriptContext:GetUtility("tl")
tl:AddTopics({ "join", "rejoin", "join guild", "rejoin guild" },
             topic_servicesJoin)
tl:AddTopics({ "leave", "leave guild"}, topic_servicesLeave)

mnpc:ShowInterface()
