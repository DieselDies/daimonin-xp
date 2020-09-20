local function getItemsToRepair()
    local items = {}
    local item = nil

    for i = 0, game.EQUIP_MAX - 1 do
        item = pl:GetEquipment(i)

        if item ~= nil and item.item_quality > 0 and item.item_condition < item.item_quality then
            table.insert(items, item)
        end
    end

    return items
end

local function repairCost(item)
    local cost = 5 + item:GetRepairCost()
    return cost
end

function topicSmithDefault()
    ib:AddMsg("i can repair or identify your equipment.\n\n")
    ib:AddMsg("What would you like to do?")
    ib:AddLink("Repair my Equipment", "repair")
    ib:AddLink("Identify Items", "identify")
end

function topicSmithRepair()
    local flag = false
    ib:SetTitle("Repair my Equipment")
    ib:SetMsg("Let me check your equipment...\nPerhaps an item needs a fix.\nI will tell you how much each will cost.")
    local tmp = pl:FindMarkedObject()
    if tmp ~= nil and tmp.item_quality > 0 and tmp.item_condition < tmp.item_quality then
        local linkstring = "~*M*~ " .. tmp:GetName()

        if string.len(linkstring) >= 48 then
            linkstring = string.sub(linkstring, 1, 41) .. "..."
        end

        linkstring = linkstring .. " (".. tmp.item_condition .. "/" ..
                     tmp.item_quality .. "): " ..
                     pl:ShowCost(repairCost(tmp), game.COSTSTRING_SHORT)
        ib:AddLink(linkstring, "itemfix ".. -1)
        flag = true
    end

    local items = getItemsToRepair()

    for i = 1, table.getn(items) do
        local linkstring = items[i]:GetName()

        if string.len(linkstring) >= 48 then
            linkstring = string.sub(linkstring, 1, 41) .. "..."
        end

        linkstring = linkstring .. " (".. items[i].item_condition .. "/" ..
                     items[i].item_quality .. "): " ..
                     pl:ShowCost(repairCost(items[i]), game.COSTSTRING_SHORT)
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
    local tmp

    if what=="-1" then 
        tmp = pl:FindMarkedObject()
    elseif what == "all" then
        items = getItemsToRepair()
    elseif num ~= nil then
        tmp = pl:GetEquipment(num)
    end

    if table.getn(items) > 0 then
        ib:SetTitle("Repairing")

        local cost = 0
        for i = 1, table.getn(items) do
            cost = cost + repairCost(items[i])
        end

        ib:SetMsg("\n\nRepairing all of your equipment will cost you " .. pl:ShowCost(cost, game.COSTSTRING_SHORT) .. ".\n\n")
        ib:AddMsg("You have " ..
                      pl:ShowCost(pl:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n")
        ib:AddMsg("Should I repair your equipment now?")

        ib:SetAccept("Repair", "fix all")
        ib:SetDecline(nil, "repair")
    elseif tmp == nil then
        topicSmithRepair()
    else
        ib:SetTitle("Repairing")
        if tmp.item_quality > 0 and tmp.item_condition < tmp.item_quality then
            ib:SetMsg("Will cost you " ..
                      pl:ShowCost(repairCost(tmp), game.COSTSTRING_SHORT) ..
                      ".\n\n")
            ib:AddMsg("You have " ..
                      pl:ShowCost(pl:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n")
            ib:AddMsg("Should I repair it now?")

            local icontitle = tmp:GetName()

            if string.len(icontitle) >= 48 then
                icontitle = string.sub(icontitle, 1, 41) .. "..."
            end

            ib:AddIcon(icontitle, tmp:GetFace(), 'Condition: ~'.. tmp.item_condition .. '~    Quality: ~' ..tmp.item_quality .. '~')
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
    local tmp

    if what == "-1" then 
        tmp = pl:FindMarkedObject()
    elseif what == "all" then
        items = getItemsToRepair()
    else
        if num == nil then
            topicSmithRepair()
            return
        end

        tmp = pl:GetEquipment(num)
    end

    ib:SetTitle("Pay and Repair")

    if what == "all" and table.getn(items) > 0 then
        local cost = 0
        for i = 1, table.getn(items) do
            cost = cost + repairCost(items[i])
        end

        if pl:PayAmount(cost) == 1 then
            for i = 1, table.getn(items) do
                items[i]:Repair()
                ib:SetMsg("\n\n~** ".. me.name .." takes your money and your items **~\n")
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
    elseif tmp == nil then
        ib:SetMsg("Hm, where is the item??")
        ib:SetButton("Back", "repair") 
    else
        if tmp.item_quality > 0 and tmp.item_condition < tmp.item_quality then
            local qua = tmp.item_quality
            if pl:PayAmount(repairCost(tmp)) == 1 then
                tmp:Repair()
                ib:SetMsg("~** ".. me.name .." takes your money and the item **~\n")
                ib:AddMsg("~** after some time he returns **~\n\n")
                if tmp.item_quality < qua then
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

        local icontitle = tmp:GetName()

        if string.len(icontitle) >= 48 then
            icontitle = string.sub(icontitle, 1, 41) .. "..."
        end

        ib:AddIcon(icontitle, tmp:GetFace(), 'Condition: ~'.. tmp.item_condition .. '~    Quality: ~' .. tmp.item_quality .. '~')

        ib:SetButton("Back", "repair") 
    end
end

function topicSmithIdentify()
    ib:SetTitle("Item Identification")
    ib:SetMsg("Lets see what i can do for you.\nI can ~identify~ a single item or all.\nI can ~detect magic~ or ~detect curse~.\nRember you must mark the single item first.\n\n")
    ib:AddMsg(".You have " .. pl:ShowCost(pl:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\n") 
    ib:AddMsg("What would you like to do?\n")
    local tmp = pl:FindMarkedObject()
    if tmp ~= nil then
        if tmp.f_identified ~= true then
            local linkstring = "~*M*~ Identify " .. tmp:GetName()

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
    ib:AddMsg(" coins.\n\nYou have " .. pl:ShowCost(pl:GetMoney(), game.COSTSTRING_SHORT) .. ".\n\nYou want me to do it now?")
    ib:SetAccept(nil, "cast " .. what) 
    ib:SetDecline(nil, "identify") 
end

function topicSmithCast(what)
    local sum, spell, mark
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
        mark = pl:FindMarkedObject(); 
        if mark == nil then
            topicSmithIdentify()
            return
        end
    end
    ib:SetTitle("Identification...")
    if pl:PayAmount(sum) == 1 then
        if sum == 500 then
            me:IdentifyItem(pl, nil, game.IDENTIFY_ALL); 
        elseif sum == 150 then
            me:IdentifyItem(pl, mark, game.IDENTIFY_MARKED)
        else
            me:CastSpell(pl, game:GetSpellNr(spell), 1, 0, "")
        end
        ib:SetMsg("|**" .. me.name .. " takes your money **|\n\ndone!")
    else
        ib:SetMsg("You don't have enough money!")
    end
    ib:SetButton("Back", "identify") 
end

function SmithAddTopics(tl)
    tl:AddTopics("detect (.*)", topicSmithDetect) 
    tl:AddTopics("cast (.*)", topicSmithCast) 
    tl:AddTopics("repair", topicSmithRepair) 
    tl:AddTopics("itemfix (.*)", topicSmithItemFix) 
    tl:AddTopics("fix (.*)", topicSmithFix)
    tl:AddTopics("identify", topicSmithIdentify) 
    return tl
end
