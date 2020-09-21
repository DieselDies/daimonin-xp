require("topic_list")
require("interface_builder")
require("quest_builder")

player = event.activator
npc = event.me
local qb = QuestBuilder()
ib = InterfaceBuilder()
require("/scripts/smith.lua")
ib:SetHeader(npc, npc.name .. " the smith")

qb:AddQuest("How to Skin a Cat", game.QUEST_KILLITEM)

local questnr = qb:Build(player)
local qstat = qb:GetStatus(1)

-- TODO: add in a sidenote about the cats bothering the chickens
local function quest1_body()   
    ib:SetTitle(qb:GetName(1))
    ib:AddMsg("It is just a small thing.\n\n")
    ib:AddMsg("I have been awaiting a shipment of leather for some time, but it appears the trader has been delayed.\n\n")
    ib:AddMsg("I urgently need some feline skins for an item ordered by ^Chereth^.\n\n")
    ib:AddMsg("Obviously I can't get mountain leopard skins as ordered, but there are a few wild cats running around in the forest patch east of here. Could you please see if you can catch a few and return to me with at least three cat skins?\n\n")
    ib:SetDesc("Bring back 3 Wild Cat Skins to " .. npc:GetName() .. ".")
end

local function topicDefault(force)
    -- Autocomplete quest, if applicable
    if qstat == game.QSTAT_SOLVED and not force then
        topicQuestComplete()
        return
    end
    ib:SetTitle("The Smithy")
    ib:SetMsg("Hello! I am " .. npc.name .. ", the smith.\n\n")

    if qstat == game.QSTAT_NO then
        ib:AddMsg("I could use your help for a small task.\n\n")
        ib:AddLink("Tell me more about your quest", "explain quest")
    elseif qstat == game.QSTAT_ACTIVE then
        ib:AddMsg("You still don't have all the cat skins I asked for.\n\n")
    end
    topicSmithDefault()
end

-- The player asks about available quests
local function topicQuest()
    if qstat == game.QSTAT_ACTIVE then
        ib:SetTitle(qb:GetName(1))
        ib:AddMsg("You still don't have all the cat skins I asked for.")
    elseif qstat == game.QSTAT_NO then
        quest1_body()
        ib:SetAccept("Accept", "accept quest")
    else
        topicGreeting()
        return
    end
end

-- The player wants to accept a quest. Activate the next accessible one.
local function topicAccept()
    if qstat == game.QSTAT_NO then
        quest1_body()
        qb:RegisterQuest(questnr, npc, ib)
        local target = qb:AddQuestTarget(questnr, 2, 3, "cat_black", "Wild Cat")
        target:AddQuestItem(3, "quest_object", "skin.101", "Wild Cat Skin")
        player:Sound(0, 0, 2, 0)
        player:Write("You take the quest '"..qb:GetName(1).."'.", game.COLOR_NAVY)
    else
        topicDefault()
        return
    end
end

-- The player claims to have completed a quest. Double check and
-- possibly give out rewards
local function topicQuestComplete(reward)
    if qstat == game.QSTAT_ACTIVE then
        ib:SetTitle(qb:GetName(1))
        ib:AddMsg("You still don't have all the cat skins I asked for.")
    elseif qstat == game.QSTAT_SOLVED then
        -- We give the item a 5% weapon speed bonus.
        local item_enhance = 0.95
        ib:SetMsg("Many thanks! This will work well, and the chickens will be safe.\n\n")
        
        if reward == nil then
            ib:SetTitle("Select Reward")
            ib:AddMsg("Please select the weapon you want me to rebalance for you:")
            local t = 0
            for item in obj_inventory(player) do
                -- Check for weapons that have weapon speeds that are able to be enhanced up to a certain level (this case is a 5% enhancement).
                if not item.f_sys_object and item.type == game.TYPE_WEAPON and item.item_level <= 7 then
                    t = t + 1 -- Variable t is used for topics.
                    -- Create temporary base arch of item to compare so that its weapon speed can be compared to the item.
                    local temp_item = npc:CreateObjectInside(item:GetArchName(), game.IDENTIFIED, 1)
                    local item_base_ws = temp_item.weapon_speed
                    temp_item:Remove()
                    -- Check for weapons that have weapon speeds that are able to be enhanced up to a certain level (this case is a 5% enhancement).
                    if item_base_ws * item_enhance < item.weapon_speed then
                        -- Is the item applied?
                        if item.f_applied then
                            is_item_applied = " ~(applied)~"
                        else
                            is_item_applied = ""
                        end
                        if item.f_identified then
                            -- The math.floor() is used to combat rounding errors. We make weapons very slightly better than the check so they won't appear again if the quest is redone.
                            ib:AddSelect(item:GetName()..is_item_applied, "quest complete "..t, item:GetFace(), "WS: "..string.format('%0.2f', item.weapon_speed).." sec -> |"..string.format('%0.2f', math.floor(item_base_ws * item_enhance * 100) / 100).." sec|")
                        else
                            ib:AddSelect(item:GetName().." (unidentified)"..is_item_applied, item:GetFace(), "WS: ??? -> |???|")
                        end
                    end
                end
            end
            --ib:SetAccept(nil, "quest complete")
            --ib:SetDecline(nil, "greetings force")
        else
            -- Find the previously selected item
            local item
            local i=1
            local obj_base_ws = 0
            for obj in obj_inventory(player) do
                if not obj.f_sys_object and obj.type == game.TYPE_WEAPON and obj.item_level <= 7 then
                    -- Create temporary base arch of item to compare so that its weapon speed can be compared to the item.
                    local temp_obj = npc:CreateObjectInside(obj:GetArchName(), game.IDENTIFIED, 1)
                    obj_base_ws = temp_obj.weapon_speed
                    temp_obj:Remove()
                    
                    if obj_base_ws * item_enhance < obj.weapon_speed then
                        if ""..i == reward then 
                            item = obj
                            break
                        else
                            i = i + 1
                        end
                    end
                end
            end

            if item == nil then 
                topicDefault("force")
                return
            end

            ib:SetTitle(string.capitalize(item.name))
            ib:SetMsg("Hmm... Yes, I can do something about that.\n\n")
            ib:AddMsg("Just give me a minute...\n\n")

            ib:AddMsg("|** ".. npc.name .." takes the item **|\n")
            ib:AddMsg("|** After some time he returns with it **|\n\n")

            -- Need to unstack if stacked. FIXME: TEST!
            if item.quantity > 1 then
                local newitem = item:Clone()
                newitem.DecreaseNrOf(item.quantity - 1)
                item:DecreaseNrOf()
                newitem:InsertInside(player)
                item = newitem
            end
            
            -- We give it a 5% speed bonus. Seems to be ok.
            -- We base it on the weapon speed of the base arch, preventing exploits with alts.
            item.weapon_speed = math.floor(obj_base_ws * item_enhance * 100) / 100
            player:Fix()
                
            player:Write("|** Your "..item.name.." seems slightly better balanced now. **|")

            ib:SetButton("Back", "hello")
            qb:Finish(1)
            player:Sound(0, 0, 2, 0)
        end
    else
        topicDefault()
        return
    end
end

local function topicChereth()
    ib:SetTitle("Chereth")
    ib:SetMsg("\n\nChereth was the guild's master archer until she unfortunately lost her sight in battle.")
    ib:AddMsg("\n\nNowadays she usually hangs out downstairs in the guild.")
    ib:SetButton("Back", "hi")
end


local tl = TopicList()
tl:AddGreeting({"greetings (force)"}, topicDefault)
tl:SetDefault(topicDefault)
tl:AddTopics("chereth", topicChereth)
tl:AddTopics({"quest", "explain%s+quest"}, topicQuest)
tl:AddTopics({"accept", "accept%s+quest"}, topicAccept)
tl:AddTopics({"complete", "quest%s+complete%s*#?(%d*)"}, topicQuestComplete)
tl = SmithAddTopics(tl) 
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
