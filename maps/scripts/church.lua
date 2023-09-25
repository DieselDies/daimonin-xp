local player = event.activator
local npc = event.me

require("interface_builder")
local ib = InterfaceBuilder()

local realLevel = player.level
local drain=player:PresentArchInOb("_drain")
if drain then
    realLevel = realLevel + drain.level
end

-- deathsickness cost calculation
local function dsCost(level)
    local cost = 100 + 4 * level * level

    if level >= 60 then
        cost = cost + 4000 * level - 240000
    end
    return cost
end

-- calculate costs to remove curse/damnation
local function calcCursed(object)
    local value=0
    if object.inventory then
        local obj=object.inventory
        repeat
            if obj.f_sys_object == false then
                -- if priest can uncurse something there is no need to check also for damned, we only calculate one cost for both flags
                if obj.f_cursed == true and obj.level <= npc.level and obj.f_cursed_perm == false then
                    value=value+obj.value/10 -- lets take 10%
                elseif obj.f_damned == true and obj.level <= npc.level and obj.f_damned_perm == false then
                    value=value+obj.value/10 -- lets take 10%
                end

                --loop everything what has a inv pointer is not system
                if obj.inventory~=nil then
                    value=value+calcCursed(obj)
                end
            end
            obj=obj.below
        until(obj==nil)
    end
    return value
end

-- we do the unapply costs separate here, this don't need recursive search
-- everywhere we can't remove curse/damnation we calc 1 silver each player level for unapply this.
local function calcApplied(object)
    local value=0
    local item = nil
    for i = 0, game.EQUIP_MAX - 1 do
        item = player:GetEquipment(i)
        if item ~= nil then
            if (item.f_cursed == true and (item.f_cursed_perm==true or item.level>npc.level)) or
               (item.f_damned == true and (item.f_damned_perm==true or item.level>npc.level)) then
                value = value + realLevel*100;
            end
        end
    end
    return value
end

local function topicDefault()
    ib:SetHeader("st_001", npc)
    ib:SetTitle("The Church of the Tabernacle")
    ib:SetMsg("Hello! I am " .. npc.name ..".\n\nWelcome to the church of the Tabernacle!\n\n")

    if player:PresentArchInOb("_poisoning")~=nil then
        ib:AddMsg("You are poisoned? Wait I cast a spell on you.\n\n")
        npc:CastSpell(player, game:GetSpellNr("cure poison"), 0, 0, "")
        ib:AddMsg("|** " .. npc.name .. " casts cure poison on you! **|\n\n")
    end

    ib:AddMsg("If you need information to my services, I can ^explain^ it.\n\n")
    ib:AddMsg("What can I do for you?\n\n")

    local needHelp = false

    if player:PresentArchInOb("_deathsick")~=nil then
        ib:AddLink("Remove Death Sickness", "cast sick")
        needHelp = true
    end

    if drain~=nil then
        ib:AddLink("Cast Restoration", "cast restore")
        needHelp = true
    end

    if player:PresentArchInOb("_depletion")~=nil then
        ib:AddLink("Cast Remove Depletion", "cast deplete")
        needHelp = true
    end

    if calcCursed(player)+calcApplied(player)>0 then
        ib:AddLink("Remove Curse and Damnation", "cast damn")
        needHelp = true
    end

    if needHelp == false then
        ib:AddMsg("You look very healthy to me!\n\n")
    end

    -- disease.c has find_disease function we could use here, if we want diseases logic more intelligent
    -- but atm its a waste of time here to code more, diseases are inactive and need a rework before.
    -- I am not sure if diseases spreading through server from player to player is a good concept.
    ib:AddLink("I think I have one of this old forgotten diseases.", "cast disease")
end

local function topicExplain()
    ib:SetHeader("st_002", npc)
    ib:SetTitle("About our Services")
    ib:AddMsg("I can cure various things by casting the named spells on you when you pay me the money.\n\n")
    ib:AddMsg("Deathsick is a stronger form of depletion.\nEverytime you die stats are depleted by death sickness.")
    ib:SetButton("Back", "hi")
    player:Interface(game.GUI_NPC_MODE_NPC, ib:Build())
end

local function topicCast(what)
    ib:SetHeader("st_005", npc)
    if what=="sick" then
        if player:PresentArchInOb("_deathsick")==nil then
            ib:SetMsg("You have no death sickness!")
            return
        else
            ib:SetMsg("I can cast ~Remove Deathsick~ for " .. player:ShowCost(dsCost(realLevel)))
        end
    elseif what == "deplete" then
        if player:PresentArchInOb("_depletion")==nil then
            ib:SetMsg("You are not depleted!")
            return
        else
            ib:SetMsg("I can cast ~Remove Depletion~ for ".. player:ShowCost(5 * realLevel))
        end
    elseif what == "restore" then
        if drain==nil then
            ib:SetMsg("You are not drained!")
            return
        else
            ib:SetMsg("I can cast ~Restoration~ for ".. player:ShowCost(100*drain.level) ..".") -- 1 silver each drained level
        end
    elseif what == "disease" then
        ib:SetMsg("I can not see if you are diseased, but if you want,\n\n")
        ib:AddMsg("I can cast ~Cure Disease~ for ".. player:ShowCost(100 * realLevel) .. " on you.")
    elseif what == "damn" then

        local costs=calcCursed(player)+calcApplied(player)
        if costs==0 then
            ib:SetMsg("You have no cursed or damned items, why you ask me?")
            return
        else
            ib:SetMsg("I can cast ~Remove Damnation~ for " .. player:ShowCost(costs)) --player:ShowCost(100 + 3 * realLevel))
        end
    else
        ib:SetMsg("You want me to cast ".. what .."? Sorry I don't know this spell.")
        return
    end
    ib:AddMsg(".\n\nYou have " .. player:ShowCost(player:GetMoney()) .. ".\n\nDo you want me to do it now?")
    ib:SetAccept(nil, "docast " .. what)
    ib:SetDecline(nil, "hi")
end

local function topicDoCast(what)
    local sum
    local spell
    ib:SetHeader("st_005", npc)
    if what == "sick" then
        sum = dsCost(realLevel)
        spell = "remove death sickness"
    elseif what == "deplete" then
        sum = 5 * realLevel
        spell = "remove depletion"
    elseif what == "restore" then
        sum = 100 * (realLevel-player.level) -- 1 silver each drained level
        spell = "restoration"
    elseif what == "disease" then
        sum = 100 * realLevel
        spell = "cure disease"
    elseif what == "damn" then
        sum = calcCursed(player)+calcApplied(player)
        spell = "remove damnation"
    end
    ib:SetTitle("Casting " .. spell)
    if player:PayAmount(sum) == 1 then
        npc:CastSpell(player, game:GetSpellNr(spell), 0, 0, "")
        ib:SetMsg("|** " .. npc.name .. " takes your money **|\n\ndone!")
    else
        ib:SetMsg("You don't have enough money!")
    end
    ib:SetButton("Back", "Hi")
end

require("topic_list")
tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)
tl:AddTopics("explain", topicExplain)
tl:AddTopics("cast (.*)", topicCast)
tl:AddTopics("docast (.*)", topicDoCast)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
