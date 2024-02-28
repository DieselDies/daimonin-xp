local npc = event.me
local player = event.activator

require("interface_builder")
local ib = InterfaceBuilder()

local sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
local fame_level = 0;
if sk_fame ~= nil then
    fame_level = sk_fame.level;
end

function topicGreetings()
    ib:SetTitle("Greetings")
    ib:SetMsg("Is it not wonderful here? So peaceful. Everywhere in the world this bloody fighting, but here it looks like the world is in balance.\n\n")
    ib:AddMsg("I am responsible for the royal shop. King Sigmar instructed me to build this shop. I have no clue, where to build this shop.\n\n")
    ib:AddMsg("I hired some workers, but currently they get attacked by a swarm of bugs. Heard they are fighting like ogres against these beasts.\n\n")
    ib:AddMsg("Looks like we need to wait, till these workers are here. I hope they can handle these monsters.\n\n")
    ib:AddMsg("Good news, King Sigmar has allowed to sell royal bankcards to chosen glorious knights of the realm.\n\n")
    if (fame_level < 20) then
        ib:AddMsg("If you work more on your royal fame, perhaps you are one day one of these knights.\n\n")
        return
    end
    ib:AddMsg("But we all know, keeping such a big castle in a good shape is very costly. Also the creation of a magical bankcard costs money and time.\n\n")
    ib:AddMsg("But we all know for such a glorious knight like you, ~1 mith~ is nothing. So this is the cost of the magical bankcard.\n\n")
    ib:AddMsg("Only one coin.\n\n")
    ib:AddMsg("|" .. npc.name .. " smiles.|\n\n")
    ib:AddMsg("You wanna buy a card?")
    ib:AddLink("Yes tell me more.", "buy")
end

local function topicBuy()
    if (fame_level < 20) then
        topicGreetings()
        return
    end
    ib:SetTitle("Buy bankcard")
    ib:SetMsg("The royal bankcard comes with a shiny nice look with a touch of fresh mithril. ")
    ib:AddMsg("Our smiths are working very long on these master pieces. We engrave also your name.\n\n")
    ib:AddMsg("|" .. npc.name .. " smiles.|\n\n")
    ib:AddMsg("The royal bankcard is ~ego binded~ to the buying player, so no other player can use this.\n\n")
    ib:AddMsg("This card is magical. Where a normal bankcard can only pay from bank, this wonderful card here can sell to bank.\n\n")
    ib:AddMsg("If you think, this is not enough, than think of 11% discount on buying and 11% more profit on selling.\n\n")
    ib:AddMsg("Yes, our knights are for sure chosen. Such a nice card.\n\n")
    ib:AddMsg("|" .. npc.name .. " smiles even more.|\n\n")
    ib:AddMsg("And only one coin.\n\n")
    ib:AddMsg("|" .. npc.name .. " grins.|")
    ib:AddLink("Buy royal bankcard for only one coin", "commit buy")
end

local function topicCommitBuy()
    if (fame_level < 20) then
        topicGreetings()
        return
    end
    ib:SetTitle("Commit buy bankcard")
    ib:SetMsg("You are sure you want buy this bankcard?")
    ib:AddLink("I am sure, I know the risks, I pay this one coin.", "commit buy royal bankcard")
end

local function topicBuyCard()
    if (fame_level < 20) then
        topicGreetings()
        return
    end
    ib:SetTitle("Buy royal bankcard")
    if player:PayAmount(10000000) == 0 then -- price for card 1 mith
      ib:SetMsg("You don't have enough money!")
    else
    	ib:SetMsg("Here you have this wonderful card!")
      local obj=game:CreateObject("bankcard_royal")
      assert(obj, "Could not create bankcard_royal!")
      obj:MakeEgo(game.EGOITEM_MODE_PLAYER, player.name)
      obj:InsertInside(player)
      ib:AddIcon("Royal Bankcard", "bankcard_royal.101", "")
    end
end

require("topic_list")
tl = TopicList()
tl:SetDefault(topicGreetings)
tl:AddTopics("buy", topicBuy)
tl:AddTopics("commit buy", topicCommitBuy)
tl:AddTopics("commit buy royal bankcard", topicBuyCard)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))