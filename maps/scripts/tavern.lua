require("topic_list")
require("interface_builder")

local player = event.activator
local npc = event.me
local options = event.options

local ib = InterfaceBuilder()
ib:SetHeader(npc, npc.name)

local tavern = "our tavern"
if event.options then tavern = event.options end

local for_sale =
{
    water = {title = "water", price = 5, icon = "water.101", arch = "drink_generic", weight = 250},
    booze = {title = "booze", price = 8, icon = "booze.101", arch = "booze_generic", weight = 300},
    food =  {title = "food",  price =10, icon = "food.101", arch = "food_generic", weight = 400},
    homestone = {title = "homestone",  price = 100, icon = "homestone.101", arch = "homestone", weight = 10}
}
-- lua iterates "wild" on above table, so we define an extra order array
local order = {'water', 'booze', 'food', 'homestone'}


table.sort(for_sale)

local function topicDefault()
    ib:SetTitle("Tavern")
    ib:SetMsg("Hello! I am " .. npc.name ..".")
    ib:AddMsg("\nWelcome to " .. tavern .. ". We serve drinks and food here.")
    ib:AddMsg("\nWhat do you want?")
    for _, key in ipairs(order) do
        ib:AddLink("Buy  1 "..for_sale[key].title.. " for "..player:ShowCost(for_sale[key].price), "buy 1 "..for_sale[key].title)
        ib:AddLink("Buy 10 "..for_sale[key].title.. " for "..player:ShowCost(for_sale[key].price*10), "buy 10 "..for_sale[key].title)
        ib:AddLink("Buy 25 "..for_sale[key].title.. " for "..player:ShowCost(for_sale[key].price*25), "buy 25 "..for_sale[key].title)
    end
    player:Interface(game.GUI_NPC_MODE_NPC, ib:Build())
end

local function topicBuy(nrof, what)
    local data = for_sale[what]
    if data == nil then
        ib:SetTitle("Sorry, we don't have that")
        ib:SetMsg("Sorry, but we don't serve that here. Can I get you " ..
                  "something else?")
        ib:SetDecline("No")
        ib:SetAccept("Yes", "hello")
    else
        if nrof == nil then
            nrof="1"
        end
        if nrof <= "50" then
            ib:SetTitle("Here is my offer")
            ib:SetMsg(nrof .. " " .. data.title .. " will cost you ~" ..
                      player:ShowCost(data.price * nrof) .. "~.")
            ib:AddMsg("\nYou have ~" .. player:ShowCost(player:GetMoney()) .. "~.")
            if nrof == "1" then
                ib:AddMsg("\nYou want to buy it?")
            else
                ib:AddMsg("\nYou want to buy them?")
            end
            ib:AddIcon(data.title, data.icon, "", tonumber(nrof))
            ib:SetAccept(nil, "confirm "..nrof.." "..data.title)
            ib:SetDecline(nil, "hi")
        else
            ib:SetTitle("Tavern")
            ib:SetMsg("Sorry but we aren't a wholesaler, you can only buy " ..
                      "small amounts.")
        end
    end
    player:Interface(game.GUI_NPC_MODE_NPC, ib:Build())
end

local function topicConfirm(nrof, what)
    ib:SetTitle("Buying some Stuff")
    local data = for_sale[what]
    if nrof == nil then
        nrof = "1"
    end
    if data == nil then
        ib:SetTitle("Sorry, we don't have that")
        ib:SetMsg("Sorry, but we don't serve that here. Can I get you " .. "something else?")
        ib:SetDecline("No")
        ib:SetAccept("Yes", "hello")
    elseif nrof > "50" then
        ib:SetMsg("Sorry, but we aren't a wholesaler, you can only buy " .. "small amounts.")
    elseif player.carrying + (nrof * data.weight) >= player:GetPlayerWeightLimit() then
        ib:SetMsg("Can you explain me, how you would carry all that stuff, " ..
                  "without collapsing?")
    elseif player:PayAmount(data.price * nrof) == 1 then
        ib:SetMsg("|** " .. npc.name .. " takes your money **|")
        ib:AddMsg("\nOk, here is your " .. data.title .. "!")
        -- tmp = player:CreateObjectInsideEx(data.arch, 1, nrof)
        tmp = game:CreateObject(data.arch, 1, nrof)
        assert(tmp,"Could not create ".. data.arch .."!")
        player:PickUp(tmp, nil, nrof)
        ib:AddIcon(tmp.name, tmp:GetFace(), "", tonumber(nrof))
    else
        ib:SetMsg("You don't have enough money!")
    end
    ib:SetButton("Back", "Hi")
    player:Interface(game.GUI_NPC_MODE_NPC, ib:Build())
end

tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)
tl:AddTopics("buy%s+(%d*)%s*(.*)", topicBuy)
tl:AddTopics("confirm%s+(%d*)%s*(.*)", topicConfirm)
tl:CheckMessage(event)
