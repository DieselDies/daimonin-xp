local npc = event.me
local player = event.activator

require("interface_builder")
local ib = InterfaceBuilder()

function topicGreetings()
  ib:SetTitle("Greetings")
  ib:SetMsg("Welcome to Stonehaven bank.\n\n")
  ib:AddMsg("If you wanna open an account or wanna do bank transactions go to the human workers.\n\n")
  ib:AddMsg("I am the summoned mage golem to sell bankcards.\n\n")
  ib:AddMsg("You wanna buy a card?")
  ib:AddLink("Yes I want.", "buy")
end

local function topicBuy()
  ib:SetTitle("Buy bankcard")

  ib:AddMsg(
[[
We have 3 cards in our stock.

Our basic card is our ~bronze card~.
This card has basic functionality to buy in shops.
Price is around ~1 gold~.

Our advanced card is our ~silver card~.
This card grants you ~5% discount~ in shops.
This card is reserved for advanced players ~level 50~.
Price is around ~10 gold~.

Our expert card is our ~gold card~.
This card grants you ~10% discount~ in shops.
This card is reserved for expert players ~level 100~.
Price is around ~100 gold~.

All cards are ~ego binded~ to the buying player, so no other player can use this.
]])
  -- ignore drained levels, not worth to build this in here
  ib:AddLink("Buy bronze card", "buy bronze bankcard")
  if player.level>=50 then
    ib:AddLink("Buy silver card", "buy silver bankcard")
  end
  if player.level>=100 then
    ib:AddLink("Buy gold card", "buy gold bankcard")
  end
end

local function topicBuyBronzeBankcard()
  ib:SetTitle("Confirm buy bronze bankcard")
  if player:PayAmount(10000) == 0 then -- price for card 1 gold
    ib:SetMsg("You don't have enough money!")
  else
  	ib:SetMsg("Here you have!\n\n")
    local obj=game:CreateObject("bankcard_bronze")
    assert(obj, "Could not create bankcard_bronze!")
    obj:MakeEgo(game.EGOITEM_MODE_PLAYER, player.name)
    obj:InsertInside(player)
  end
end

local function topicBuySilverBankcard()
  ib:SetTitle("Confirm buy silver bankcard")
  if player.level<50 then
    ib:SetMsg("This card is reserved for advanced players ~level 50~!")
  else
    if player:PayAmount(100000) == 0 then -- price for card 10 gold
      ib:SetMsg("You don't have enough money!")
    else
    	ib:SetMsg("Here you have!")
      local obj=game:CreateObject("bankcard_silver")
      assert(obj, "Could not create bankcard_silver!")
      obj:MakeEgo(game.EGOITEM_MODE_PLAYER, player.name)
      obj:InsertInside(player)
    end
  end
end

local function topicBuyGoldBankcard()
  ib:SetTitle("Confirm buy gold bankcard")
  if player.level<100 then
    ib:SetMsg("This card is reserved for expert players ~level 100~!")
  else
    if player:PayAmount(1000000) == 0 then -- price for card 100 gold
      ib:SetMsg("You don't have enough money!")
    else
    	ib:SetMsg("Here you have!")
      local obj=game:CreateObject("bankcard_gold")
      assert(obj, "Could not create bankcard_gold!")
      obj:MakeEgo(game.EGOITEM_MODE_PLAYER, player.name)
      obj:InsertInside(player)
    end
  end
end

require("topic_list")
tl = TopicList()
tl:SetDefault(topicGreetings)
tl:AddTopics("buy", topicBuy)
tl:AddTopics("buy bronze bankcard", topicBuyBronzeBankcard)
tl:AddTopics("buy silver bankcard", topicBuySilverBankcard)
tl:AddTopics("buy gold bankcard", topicBuyGoldBankcard)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))