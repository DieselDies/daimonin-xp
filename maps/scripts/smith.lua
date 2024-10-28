local REFORGE_MAX = 90

require("scripts/functions/calcvalue.lua")

local function reforgeable(item)
    local types =
    {
        [game.TYPE_ARROW] = true,
        [game.TYPE_BOW] = true,
        [game.TYPE_WEAPON] = true,
        [game.TYPE_ARMOUR] = true,
        [game.TYPE_SHIELD] = true,
        [game.TYPE_HELMET] = true,
        [game.TYPE_SHOULDER] = true,
        [game.TYPE_LEGS] = true,
        [game.TYPE_AMULET] = true,
        [game.TYPE_RING] = true,
        [game.TYPE_CLOAK] = true,
        [game.TYPE_BOOTS] = true,
        [game.TYPE_GLOVES] = true,
        [game.TYPE_BRACERS] = true,
        [game.TYPE_GIRDLE] = true,
    }

    if not types[item.type] then
        return false
    end

    return true
end

local function starts(str, check)
    return string.sub(str, 1, string.len(check)) == check
end

-- with quality parameter we calculate for this value, without parameter we calculate from item_quality
local function reforgeCost(item, quality)
    if (quality == nil) then
        quality = item.item_quality + 1 -- we reforge TO quality not FROM
    else
        quality = tonumber(quality)
    end

    -- why we need level from arc, we can take level from item object?
    -- I let it in for now, but at least I change the priorities here
    -- I take first item.level and when it's 0 I get arch defined level, to be save
    -- but we should rethink this, if we really need the arch defined level here TODO

    local level = item.item_level
    if level == 0 then
        local clone = game:CreateObject(item:GetArchName())
        local level = clone.item_level
    end
    if level == 0 then
        level = 1
    end

   if quality < 1 then
       quality = 1
   end

    local cost = math.pow(quality * level, 1.5)

    if item.type == game.TYPE_ARROW then
        if item.quantity > 0 then
            -- calcValue calcs the quantity intern when calling c core logic
            return calcValue(player, item, game.COST_BUY , cost) / 500
        end
    end
    return calcValue(player, item, game.COST_BUY , cost)
end

local function getItemsToRepair()
    local items = {}
    local item = nil

    for i = 0, game.EQUIP_MAX - 1 do
        item = player:GetEquipment(i)

        if item ~= nil and item.item_quality > 0 and item.item_condition < 100 then
            table.insert(items, item)
        end
    end

    return items
end

local function repairCost(item)
    local cost = 5 + item:GetRepairCost()
    return cost
end

local function markedContainer()
    local o = player:FindMarkedObject()
    if o ~= nil and o.type == game.TYPE_CONTAINER and o.inventory ~= nil and o.f_identified == true and o.f_inv_locked == false then
        return o
    end
    return nil
end

function topicSmithDefault()
    ib:AddMsg("I can repair or identify your equipment. I can also reforge it, retaining the magical properties " ..
              "while improving the material quality.\n\n")
    ib:AddMsg("What would you like to do?")
    ib:AddLink("Repair my equipment", "repair")
    ib:AddLink("Reforge my equipment", "reforge")
    ib:AddLink("Identify items", "identify")

    if markedContainer() ~= nil then
        ib:AddLink("Sell from container", "sell")
    end
end

function topicSell()
    ib:SetTitle("Sell from container")
    if markedContainer() == nil then
        ib:SetMsg("If you wanna sell stuff, go shop area or mark a container.\n\n")
    else
        ib:SetMsg("Hm, interesting. A container full of garbage.\n\n")
        ib:AddMsg("|" .. npc:GetName() .. " smiles.|\n\n")
        ib:AddMsg("You wanna sell this?")
        ib:AddLink("Sell all from container", "sell all")
    end
end

function topicSellAll()
    ib:SetTitle("Sell All")
    if markedContainer() == nil then
        ib:SetMsg("If you wanna sell stuff, go shop area or mark a container.\n\n")
    else
        ib:SetMsg("|You are sure?\n\n|~You want to sell all, what's inside this marked container?~")
        ib:AddLink("Commit sell all from container", "commit sell all")
    end
end

function topicCommitSellAll()
    ib:SetTitle("Commit Sell All")
    local m = markedContainer()
    if m == nil then
        ib:SetMsg("If you wanna sell stuff, go shop area or mark a container.\n\n")
    else
        ib:SetMsg("|" .. npc:GetName() .. " graps your container and take out, what he thinks he can need somehow.|\n\n")

        local profit = 0
        local o = m.inventory
        repeat
            local below = o.below -- remember next item (before we remove current item)
            if o.f_sys_object == false and o.f_identified == true then
                if o.inventory == nil then -- I exclude items with inventory for the moment
                    -- todo can we remove items with inv? for example bebenis buffs
                    profit = profit + player:GetItemCost(o, game.COST_SELL)
                    o:DecreaseNrOf(o.quantity) -- remove this object
                end
            end
            o = below
        until (o == nil)

        ib:AddMsg("I can give you " .. player:ShowCost(profit) .. " for this trash.\n\n")

        local item = player:GetEquipment(game.EQUIP_ITEM)
        -- check for magical (payto) bankcard
        if item ~= nil and item.type == game.TYPE_ITEM and item.subtype == 1 and item.f_is_magical == true then
            local bank = player:CheckInventory(game.FNO_MODE_INV_ONLY, "player_info", "BANK_GENERAL")
            if bank ~= nil then
                ib:AddMsg("Your fee is transfered to your bank account.")
                -- GameObject_Deposit can only handle money string
                -- but if we have bank object, why not write directly
                bank.value = bank.value + profit
                return
            end -- player with bankcard but not bankaccount pass through here and get coins instead
        end

        ib:AddMsg("Here is your money.\n\n")
        player:AddMoney(game:EnumerateCoins(profit))
    end
end

function topicSmithRepair()
    local flag = false
    ib:SetTitle("Repair my Equipment")
    ib:SetMsg("Let me check your equipment...\nPerhaps an item needs a fix.\nI will tell you how much each will cost.")
    local o = player:FindMarkedObject()
    if o ~= nil and o.item_quality > 0 and o.item_condition < 100 then
        local linkstring = "~*M*~ " .. o:GetName()

        if string.len(linkstring) >= 48 then
            linkstring = string.sub(linkstring, 1, 41) .. "..."
        end

        linkstring = linkstring .. " (".. o.item_condition .. "\%): " ..
                     player:ShowCost(repairCost(o), game.COSTSTRING_SHORT)
        ib:AddLink(linkstring, "itemfix ".. -1)
        flag = true
    end

    local items = getItemsToRepair()

    for i = 1, table.getn(items) do
        local linkstring = items[i]:GetName()

        if string.len(linkstring) >= 48 then
            linkstring = string.sub(linkstring, 1, 41) .. "..."
        end

        linkstring = linkstring .. " (".. items[i].item_condition .. "\%): " ..
                     player:ShowCost(repairCost(items[i]), game.COSTSTRING_SHORT)
        ib:AddLink(linkstring, "itemfix ".. i)
        flag = true
    end

    if flag == false then
        ib:AddMsg("\n\n~Your equipment doesn't need any repair~")
    else
        ib:AddLink("Repair all my equipment", "itemfix all")
    end
    ib:SetButton("Back", "hi")
end

function topicSmithItemFix(what)
    local num = tonumber(what)
    local items = {}
    local o

    if what=="-1" then
        o = player:FindMarkedObject()
    elseif what == "all" then
        items = getItemsToRepair()
    elseif num ~= nil then
        o = getItemsToRepair()[num]
    end

    if table.getn(items) > 0 then
        ib:SetTitle("Repairing")

        local cost = 0
        for i = 1, table.getn(items) do
            cost = cost + repairCost(items[i])
        end

        ib:SetMsg("\n\nRepairing all of your equipment will cost you " .. player:ShowCost(cost, game.COSTSTRING_SHORT) .. ".\n\n")
        ib:AddMsg("You have " ..
                      player:ShowCost(player:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n")
        ib:AddMsg("Should I repair your equipment now?")

        ib:SetAccept("Repair", "fix all")
        ib:SetDecline(nil, "repair")
    elseif o == nil then
        topicSmithRepair()
    else
        ib:SetTitle("Repairing")
        if o.item_quality > 0 and o.item_condition < 100 then
            ib:SetMsg("Will cost you " ..
                      player:ShowCost(repairCost(o), game.COSTSTRING_SHORT) ..
                      ".\n\n")
            ib:AddMsg("You have " ..
                      player:ShowCost(player:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n")
            ib:AddMsg("Should I repair it now?")

            local icontitle = o:GetName()

            if string.len(icontitle) >= 48 then
                icontitle = string.sub(icontitle, 1, 41) .. "..."
            end

            ib:AddIcon(icontitle, o:GetFace(), 'Condition: ~'.. o.item_condition .. '\%~')
            ib:SetAccept("Repair", "fix " .. what)
            ib:SetDecline(nil, "repair")
        else
            ib:SetMsg("The item doesn't need any repair.")
            ib:SetButton("Back", "repair")
        end
    end
end

function topicSmithFix(what)
    local num = tonumber(what)
    local items = {}
    local o

    if what == "-1" then
        o = player:FindMarkedObject()
    elseif what == "all" then
        items = getItemsToRepair()
    else
        if num == nil then
            topicSmithRepair()
            return
        end

        o = getItemsToRepair()[num]
    end

    ib:SetTitle("Pay and Repair")

    if what == "all" and table.getn(items) > 0 then
        local cost = 0
        for i = 1, table.getn(items) do
            cost = cost + repairCost(items[i])
        end

        if player:PayAmount(cost) == 1 then
            for i = 1, table.getn(items) do
                items[i]:Repair()
                ib:SetMsg("\n\n~** ".. npc.name .." takes your money and your items **~\n")
                ib:AddMsg("~** after some time he returns **~\n\n")

                ib:AddMsg("Here is your repaired equipment! It took quite the beating; perhaps you should take better care of it!")
                ib:AddMsg("\n\nIs there anything else I can help you with?")
            end
        else
            ib:SetMsg("\n\nYou don't have enough money! Maybe I could ^repair^ only a few of your items for a little less?")
        end
        ib:SetButton("Back", "hello")
    elseif what == "all" then
        ib:SetMsg("\n\nYou don't have any items in need of repair.")
        ib:SetButton("Back", "hello")
    elseif o == nil then
        ib:SetMsg("Hm, where is the item??")
        ib:SetButton("Back", "repair")
    else
        if o.item_quality > 0 and o.item_condition < 100 then
            local qua = o.item_quality
            if player:PayAmount(repairCost(o)) == 1 then
                o:Repair()
                ib:SetMsg("~** ".. npc.name .." takes your money and the item **~\n")
                ib:AddMsg("~** after some time he returns **~\n\n")
                if o.item_quality < qua then
                    ib:AddMsg("Here is your repaired equipment!\nSadly it has lost a bit in quality!\nAnything else I can do for you?\n")
                else
                    ib:AddMsg("Here is your repaired equipment!\nThank you. Anything else I can do for you?\n")
                end
            else
                ib:SetMsg("You don't have enough money!")
            end
        else
            ib:SetMsg("The item doesn't need any repair.")
        end

        local icontitle = o:GetName()

        if string.len(icontitle) >= 48 then
            icontitle = string.sub(icontitle, 1, 41) .. "..."
        end

        ib:AddIcon(icontitle, o:GetFace(), 'Condition: ~'.. o.item_condition .. '\%~')

        ib:SetButton("Back", "repair")
    end
end

function topicSmithIdentify()
    ib:SetTitle("Item Identification")
    ib:SetMsg("Lets see what i can do for you.\nI can ~identify~ a single item or all.\nI can ~detect magic~ or ~detect curse~.\nRember you must mark the single item first.\n\n")
    ib:AddMsg(".You have " .. player:ShowCost(player:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n")
    ib:AddMsg("What would you like to do?\n")
    local o = player:FindMarkedObject()
    if o ~= nil then
        if o.f_identified ~= true then
            local linkstring = "~*M*~ Identify " .. o:GetName()

            if string.len(linkstring) >= 48 then
                linkstring = string.sub(linkstring, 1, 41) .. "..."
            end

            ib:AddLink(linkstring .. ": 150c", "detect single")
        else
            ib:AddMsg("\n~*M*~ Your marked item is already identified.")
        end
    end
    ib:AddLink("Identify all for 5s", "detect all")
    ib:AddLink("Detect magic for 50c", "detect magic")
    ib:AddLink("Detect curse for 50c", "detect curse")
    ib:SetButton("Back", "hi")
end

function topicSmithDetect(what)
    ib:SetTitle("It will cost you")
    if what=="magic" then
        ib:SetMsg("I can cast ~Detect Magic~ for 50c")
    elseif what == "all" then
        ib:SetMsg("I can ~Identify all~ for 5s")
    elseif what == "curse" then
        ib:SetMsg("I can cast ~Detect Curse~ for 50c")
    else
        ib:SetMsg("I can ~Identify One Item~ for 150c")
    end
    ib:AddMsg(" coins.\n\nYou have " .. player:ShowCost(player:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\nYou want me to do it now?")
    ib:SetAccept(nil, "cast " .. what)
    ib:SetDecline(nil, "identify")
end

function topicSmithCast(what)
    local sum, spell, o
    if what == "magic" then
        sum = 50
        spell = "detect magic"
    elseif what == "curse" then
        sum = 50
        spell = "detect curse"
    elseif what == "all" then
        sum = 500
    else
        sum = 150
        o = player:FindMarkedObject();
        if o == nil then
            topicSmithIdentify()
            return
        end
    end
    ib:SetTitle("Identification...")
    if player:PayAmount(sum) == 0 then
        ib:SetMsg("You don't have enough money!")
    else
        ib:SetMsg("|**" .. npc.name .. " takes your money **|\n\n")
        if sum == 50 then
            npc:CastSpell(player, game:GetSpellNr(spell), 1, 0, "")
            ib:AddMsg("Done!")
        else
            local list = npc:IdentifyItem(player, o)
            if list == nil then
                ib:AddMsg("I could not identify anything!")
            else
                for _, v in ipairs(list) do
                    player:Write(v:GetName().." has been identified!")
                end
                ib:AddMsg("Done!")
            end
        end
    end
    ib:SetButton("Back", "identify")
end

function topicSmithReforge (quality)
    local item = player:FindMarkedObject()

    ib:SetTitle("Reforge equipment")

    if quality ~= nil then
        quality = tonumber(quality)
        if item then
            if item.f_identified == true then
                if reforgeable(item) then
                    if quality <= item.item_quality or quality > REFORGE_MAX then
                        ib:SetMsg("I can't reforge your " .. item:GetName(player) .. " to quality " .. quality .. "!")
                    else
                        total_costs=0
                        for qualityX=item.item_quality+1,quality,1
                        do
                            total_costs = total_costs + reforgeCost(item, qualityX)
                        end

                        if player:PayAmount(total_costs) == 1 then
                            ib:SetMsg("\n\n|** " .. npc:GetName() .. " takes ~" .. item:GetName(player) .. "~ and begins to work on it. **|")
                            item.item_quality = quality

                            -- we don't need 2 player:Fix here (MaterialAdjustReal has intern player:fix)
                            if item:MaterialAdjustReal(0) < 0 then -- if necessary item is adjusted to higher material
                                if item.f_applied then
                                    player:Fix()
                                end
                            end

                            ib:AddMsg("\n\nHere you are! It's now at ~" .. item.item_quality .. "%~ quality.")
                            ib:AddMsg("\n\n|** " .. npc:GetName() .. " gives you ~" .. item:GetName(player) .. "~ back. **|")
                        else
                            ib:SetMsg("You don't have enough money!")
                        end
                    end
                else
                    ib:AddMsg("\n\nI can't reforge that item, this is not a job work a blacksmith.")
                end
            else
                ib:AddMsg("\n\nI can't reforge unidentified items.")
            end
        else
            ib:SetMsg("Which item did you want me to reforge? You haven't given me an item!")
        end
    else
        ib:SetMsg("I can reforge your equipment, retaining the magical properties while improving material quality.")

        if item then
            if item.f_identified == true then
                if reforgeable(item) then
                    if item.item_quality < REFORGE_MAX then
                        ib:AddMsg("\n\nI can reforge ~" .. item:GetName(player) .. "~ to raise its quality to a specific quality up to " .. REFORGE_MAX ..".")
                        ib:AddMsg(" You have " .. player:ShowCost(player:GetMoney(), game.COSTSTRING_SHORT) .. ".")
                        total_costs=0
                        for qualityX=item.item_quality+1,REFORGE_MAX,1
                        do
                            total_costs = total_costs + reforgeCost(item, qualityX)
                            ib:AddLink("Reforge to quality " .. qualityX .. " for ".. player:ShowCost(total_costs, game.COSTSTRING_SHORT), "reforge " .. qualityX)
                        end
                    else
                        local m_real=item:MaterialAdjustReal(1) -- 1 means we only want check if there is need for material adjust
                        if m_real>0 then
                            ib:AddMsg("\n\n|** " .. npc:GetName() .. " examines ~" .. item:GetName(player) .. "~ . **|")
                            ib:AddMsg("\n\nThis looks interesting!\n\n")
                            ib:AddMsg("The material is strange in relation to the quality of ~" .. item.item_quality .. "~!\n\n")
                            ib:AddMsg("Must be an item from another time and world.\n\n")
                            ib:AddMsg("If you want I can change this to an item of this world. \n\n")
                            ib:AddMsg("But this would cost you 1 gold. \n\n")
                            ib:AddLink("Yes, fix the material of my item please. ", "materialfix")
                        else
                            ib:AddMsg("\n\nI can't reforge that item any more!\n\nThis is best quality I can reforge.")
                        end
                    end
                else
                    ib:AddMsg("\n\nI can't reforge that item, this is not a job work a blacksmith.")
                end
            else
                ib:AddMsg("\n\nI can't reforge unidentified items.")
            end
        else
            ib:AddMsg("\n\nWhich item would you like me to reforge? ~M~ark the item in your inventory.")
        end
    end
end

function topicSmithMaterialFix()
    local item = player:FindMarkedObject()
    ib:SetTitle("Fix Material")

    if item then
        if item.f_identified == true then
            if reforgeable(item) then
                local m_real=item:MaterialAdjustReal(1)
                if m_real>=0 then
                    if player:PayAmount(10000) == 1 then
                        ib:AddMsg("Let me see.")
                        ib:AddMsg("\n\n|** " .. npc:GetName() .. " takes ~" .. item:GetName(player) .. "~ and begins to work on it. **|")
                        item:MaterialAdjustReal(0)
                        ib:AddMsg("\n\nHere you are!")
                        ib:AddMsg("\n\n|** " .. npc:GetName() .. " gives you ~" .. item:GetName(player) .. "~ back. **|")
                    else
                        ib:SetMsg("You don't have enough money!")
                    end
                else
                    ib:AddMsg("\n\nHm, there is nothing I can do here.\n\nMaterial of this item looks fine.")
                end
            else
                ib:AddMsg("I can't fix that item, this is not a job work a blacksmith.")
            end
        else
            ib:AddMsg("\n\nI can't fix unidentified items.")
        end
    else
        ib:AddMsg("\n\nWhich item would you like me to fix the material? ~M~ark the item in your inventory.")
    end
end

function SmithAddTopics(tl)
    tl:AddTopics("detect (.*)", topicSmithDetect)
    tl:AddTopics("cast (.*)", topicSmithCast)
    tl:AddTopics("repair", topicSmithRepair)
    tl:AddTopics("itemfix (.*)", topicSmithItemFix)
    tl:AddTopics("fix (.*)", topicSmithFix)
    tl:AddTopics("identify", topicSmithIdentify)
    tl:AddTopics("reforge", topicSmithReforge)
    tl:AddTopics("reforge (.*)", topicSmithReforge)
    tl:AddTopics("materialfix", topicSmithMaterialFix)
    tl:AddTopics("sell", topicSell)
    tl:AddTopics("sell all", topicSellAll)
    tl:AddTopics("commit sell all", topicCommitSellAll)
    return tl
end
