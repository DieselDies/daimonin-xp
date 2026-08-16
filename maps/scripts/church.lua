local player = event.activator
local npc = event.me

require("interface_builder")
local ib = InterfaceBuilder()

local status =
{
    poison = nil,
    deathsick = nil,
    depletion = nil,
    drain = nil,
    diseased = false,
    cursed_applied = false
}

local realLevel = player.level

-- 1. Single-pass Inventory Scan
if player.inventory then
    local obj = player.inventory
    repeat
        -- A) System Objects: Forces, Diseases & Symptoms
        if obj.f_sys_object then

            -- 1. Check for forces (subtype fast-path)
            if obj.type == game.TYPE_FORCE then
                local st = obj.subtype
                if not status.poison and st == game.SUBTYPE_FORCE_POISON then
                    status.poison = obj
                elseif not status.deathsick and st == game.SUBTYPE_FORCE_DEATHSICK then
                    status.deathsick = obj
                elseif not status.depletion and st == game.SUBTYPE_FORCE_DEPLETE then
                    status.depletion = obj
                elseif not status.drain and st == game.SUBTYPE_FORCE_DRAIN then
                    status.drain = obj
                end
            -- 2. Check for diseases / symptoms
            elseif not status.diseased and (obj.type == game.TYPE_DISEASE or obj.type == game.TYPE_SYMPTOM) then
                status.diseased = true
            end

        -- B) Normal items: Curse applied check
        elseif not status.cursed_applied then
            if (obj.f_applied and (obj.f_cursed or obj.f_damned)) then
                status.cursed_applied = true
            end
        end
        obj = obj.below
    until obj == nil
end

-- Calculate corrected level if drainage is present
if status.drain then
    realLevel = realLevel + status.drain.level
end

-- Cost calculations
local baseFee = 500 -- 5 Silver
local function deathsickCost()
    return baseFee + (10 * realLevel * realLevel) -- 12g 15s for lvl 110
end

local function topicDefault()
    ib:SetHeader("st_001", npc)
    ib:SetTitle("The Church of the Tabernacle")
    ib:SetMsg("Hello! I am " .. npc.name ..".\n\nWelcome to the church of the Tabernacle!\n\n")

    -- Automatic curing of poison
    if status.poison then
        ib:AddMsg("You are poisoned? Wait I cast a spell on you.\n\n")
        npc:CastSpell(player, game:GetSpellNr("cure poison"), 0, 0, "")
        ib:AddMsg("|** " .. npc.name .. " casts cure poison on you! **|\n\n")
    end

    ib:AddMsg("If you need information to my services, I can ^explain^ it.\n\n")
    ib:AddMsg("What can I do for you?\n\n")

    local needHelp = false

    if status.deathsick then
        ib:AddLink("Remove Death Sickness (" .. player:ShowCost(deathsickCost()) .. ")", "cast sick")
        needHelp = true
    end

    if status.drain then
        ib:AddLink("Cast Restoration (" .. player:ShowCost(baseFee) .. ")", "cast restore")
        needHelp = true
    end

    if status.depletion then
        ib:AddLink("Cast Remove Depletion (" .. player:ShowCost(baseFee) .. ")", "cast deplete")
        needHelp = true
    end

    if status.diseased then
        ib:AddLink("Cure Disease (" .. player:ShowCost(baseFee) .. ")", "cast disease")
        needHelp = true
    end

    if status.cursed_applied then
        ib:AddLink("Remove Curse (" .. player:ShowCost(baseFee) .. ")", "cast damn")
        needHelp = true
    else
        ib:AddMsg("Do you need to cleanse your inventory of cursed items?\n\n")
        ib:AddLink("Remove Curse and Damnation (" .. player:ShowCost(baseFee) .. ")", "cast damn")
    end

    if needHelp == false then
        ib:AddMsg("You look very healthy to me!\n\n")
    end

end

local function topicExplain()
    ib:SetHeader("st_002", npc)
    ib:SetTitle("About our Services")
    ib:AddMsg("I can cure various ailments by casting spells on you for a modest fee.\n\n")
    ib:AddMsg("Deathsick is a severe form of depletion that permanently lowers your attributes upon death until cured")
    ib:SetButton("Back", "hi")
end

local function topicCast(what)
    ib:SetHeader("st_005", npc)
    ib:SetTitle("Confirm Service")
    if what == "sick" then
        if not status.deathsick then
            ib:SetMsg("You have no death sickness!")
            return
        end
        ib:SetMsg("I can cast ~Remove Deathsick~ for " .. player:ShowCost(deathsickCost()))

    elseif what == "deplete" then
        if not status.depletion then
            ib:SetMsg("You are not depleted!")
            return
        end
        ib:SetMsg("I can cast ~Remove Depletion~ for " .. player:ShowCost(baseFee))

    elseif what == "restore" then
        if not status.drain then
            ib:SetMsg("You are not drained!")
            return
        end
        ib:SetMsg("I can cast ~Restoration~ for " .. player:ShowCost(baseFee) ..".")

    elseif what == "disease" then
        if not status.diseased then
            ib:SetMsg("You don't seem to suffer from any disease!")
            return
        end
        ib:SetMsg("I can cast ~Cure Disease~ for " .. player:ShowCost(baseFee) .. " on you.")

    elseif what == "damn" then
        ib:SetMsg("I can cast ~Remove Damnation~ for " .. player:ShowCost(baseFee))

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
        sum = deathsickCost()
        spell = "remove death sickness"
    elseif what == "deplete" then
        sum = baseFee
        spell = "remove depletion"
    elseif what == "restore" then
        sum = baseFee
        spell = "restoration"
    elseif what == "disease" then
        sum = baseFee
        spell = "cure disease"
    elseif what == "damn" then
        sum = baseFee
        spell = "remove damnation"
    else
        topicDefault() -- on errors redirect to default topic
        return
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
