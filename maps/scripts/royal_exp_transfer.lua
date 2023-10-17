player = event.activator
npc = event.me
require("interface_builder")
ib = InterfaceBuilder()

local MONEY_EXP_FACTOR = 100 -- this means 1 copper is worth 100 royal experience

-- this is easiest solution atm to add this skill to players, could be done better
local sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
if sk_fame==nil then
  player:AcquireSkill(game.SKILL_ROYAL_FAME, game.LEARN) -- this function has no return, so we need to get the skill again
  sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
  if sk_fame==nil then
    assert(sk_fame, "error: skill royal fame")
  end
end

-- sub function called from toValue
local function toVal(amount, name)
  amount = tonumber(amount)
  if amount == nil or amount == 0 then
    return 0
  end
  if string.sub("copper",1,string.len(name))==name then
    return amount
  end
  if string.sub("silver",1,string.len(name))==name then
    return amount*100
  end
  if string.sub("gold",1,string.len(name))==name then
    return amount*10000
  end
  if string.sub("mithril",1,string.len(name))==name then
    return amount*10000000
  end
  return 0
end

-- transfer a money string like 1g2SILver3cop to value
-- uses same logic than c equivalent get_money_from_string, but don't use money object
-- 0 is nothing, +x is x, -1 is all
local function toValue(text)
  if string.sub(text,1,3)=="all" then
    return -1
  end
  local value = 0
  local mode=false
  local s_amount=""
  local s_name=""
  local length=string.len(text)
  for i=1, length, 1 do

    local c=string.sub(text,i,i)
    if c ~= " " then -- we ignore all white spaces, so our logic also works 1g2s3c
      if mode == false then -- mode is number
        if tonumber(c) ~= nil then
          s_amount = s_amount .. c -- this char is still the value
        else -- switch mode
          mode=true
          s_name=c -- here starts the coin name
        end
      else -- mode is text
        if tonumber(c) == nil then
           s_name=s_name .. c
        else -- now we have full amount and text
           value = value + toVal(s_amount, s_name)
           s_amount=c -- here starts the next number
           s_name=""
           mode=false
        end
      end
    end
  end
  value = value + toVal(s_amount, s_name) -- for the last text pair
  return value

end

local function topicDefault()
  ib:SetTitle("Greetings")

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    --force.experience=170; -- for fast script testing MAX 2000000000
    ib:SetMsg("The royal family thanks you for fighting against our enemies.\n\n")
    ib:AddMsg("You have currently ~" .. force.experience .. "~ unused royal experience.\n\n")
    ib:AddMsg("What do you want to do with this?")
    ib:AddLink("I want money!", "bounty hunter")
    -- ib:AddLink("I want train skills!", "")
    -- ib:AddLink("I want special currency for the royal shop!", "")
    ib:AddLink("I want royal fame!","royal fame")
  end
end

local function topicBountyHunter()
  ib:SetTitle("Bounty Hunter")

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ unused royal experience.\n\n")
    ib:AddMsg("The royal house can give you ~" .. player:ShowCost(force.experience/MONEY_EXP_FACTOR) .. "~ for this.\n\n")

    if math.floor(force.experience/MONEY_EXP_FACTOR) > 0 then
      ib:AddMsg(
[[
Enter the amount of money you want to transfer.
For example you can enter ~money 4 silver, 2 gold~ or
simply ~money all~ to transfer all your royal experience.
]])
      ib:AddLink("money all", "money all")
      ib:SetTextfield("money ")
    end
  end
end

-- what is here the money string similar to bank logic, only difference we don't need spaces between the coin names
function topicMoney(what)
  ib:SetTitle( "Bounty Hunter" )

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or math.floor(force.experience/MONEY_EXP_FACTOR) == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local amount = toValue(what)
    local experience=0
    if amount == -1 then
      amount = math.floor(force.experience/MONEY_EXP_FACTOR) -- withdraw "all" or the max possible amount
    end

    if amount == 0 then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    else
      local experience=amount*MONEY_EXP_FACTOR
      ib:AddMsg("You want to transfer ~".. experience .. "~ royal experience\n\n")
      ib:AddMsg("to ~" .. player:ShowCost(amount).. "~?\n\n")

      if experience>force.experience then
        ib:AddMsg("Sure, you only need to grind ~".. experience-force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        ib:AddMsg("You are sure? You can't reverse this!")
        ib:AddLink("Yes, give me the money!", "commit money " .. experience)
      end
    end
  end
end

-- what is here the exp a player want to transfer to money
function topicCommitMoney(what)
  ib:SetTitle( "Bounty Hunter" )
  force = player:PresentArchInOb("_royal_experience")
  local experience = 0
  if (force~=nil) then
    experience=force.experience
  end

  local transfer = tonumber(what)
  if transfer==nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
  elseif transfer<=0 or transfer>2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
  else
    if transfer>experience then
      ib:AddMsg("Sure, you only need to grind ~".. transfer-experience .. "~ more exp!\n\n")
      ib:AddMsg("I will wait for you here.")
    else
      money=math.floor(transfer/MONEY_EXP_FACTOR)
      if money==0 then
        ib:AddMsg("You need at least ".. MONEY_EXP_FACTOR .. " experience for a transfer.")
      else  -- finally the transfer
        ib:AddMsg(""..npc.name.. " gives you ~" .. player:ShowCost(money).. "~\n\n")
        ib:AddMsg("for your ~".. money*100 .. "~ royal experience.\n\n")
        force.experience=force.experience-money*100
        ib:AddMsg("You now have ~".. force.experience .. "~ royal experience.\n\n")
        local m = math.floor(money/10000000)
        money = money - m*10000000
        local g = math.floor(money/10000)
        money = money - g*10000
        local s = math.floor(money/100)
        local c = money -s*100
        ib:SetCoins(c, s, g, m)
        player:AddMoney(c, s, g, m)
      end
    end
  end
end

local function topicRoyalFame()
  ib:SetTitle("Glory Hunter")

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ unused royal experience.\n\n")
    ib:AddMsg("Your royal fame is level ~" .. sk_fame.level .. "~ exp ~".. sk_fame.experience .."~.\n\n")

    if sk_fame.level>=game.MAXLEVEL then
      ib:AddMsg("You reached the highest royal fame level!\n\n")
      ib:AddMsg("|"..npc.name.." bows to you.|\n\nIt's a honour to meet you.")
    else
      local exp_to = game:GetExpThreshold(sk_fame.level+1) - sk_fame.experience

      ib:AddMsg("You need ~" .. exp_to .. "~ exp for royal fame level ~".. sk_fame.level+1 .."~.\n\n")
      ib:AddMsg("Enter the amount of exp you want to transfer\n")
      ib:AddMsg("or ~fame all~ to transfer all your exp.\n\n")

      if force.experience>=exp_to then
        ib:AddLink("fame to level ".. sk_fame.level+1, "fame ".. exp_to)
      end
      ib:AddLink("fame all", "fame ".. force.experience)
      ib:SetTextfield("fame ")
    end
  end
end

-- what is here the fame
function topicFame(what)
  ib:SetTitle( "Glory hunter" )

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local transfer = tonumber(what)
    if transfer==nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    elseif transfer<=0 or transfer>2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
    else
      if transfer>force.experience then
        ib:AddMsg("Sure, you only need to grind ~".. transfer-force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        ib:AddMsg("Transfer ~" .. transfer .."~ royal experience to royal fame?\n\n")
        ib:AddMsg("You are sure? You can't reverse this!")
        ib:AddLink("Yes, give me the fame!", "Commit fame " .. transfer)
      end
    end
  end
end

-- what is here the fame
function topicCommitFame(what)
  ib:SetTitle( "Commit Fame" )

  force = player:PresentArchInOb("_royal_experience")
  if force==nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local transfer = tonumber(what)
    if transfer==nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    elseif transfer<=0 or transfer>2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
    else
      -- cap value to max possible value if needed
      if transfer>game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience then
        transfer = game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience
      end

      if transfer>force.experience then
        ib:AddMsg("Sure, you only need to grind ~".. transfer-force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        ib:AddMsg("So it's enough for you to serve the royal family?\n\n")
        ib:AddMsg("|"..npc.name.." shakes your hand and thanks you.|\n\n")
        ib:AddMsg("You transfer ~" .. transfer .."~ royal experience to royal fame!\n\n")

        player:SetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME, 0, transfer) -- 0 relative +0 level, +transfer exp
        force.experience=force.experience-transfer
        player:Sound(player.x, player.y, game.SOUND_LEARN_SPELL ) -- SetSkill triggers no sound, so we do this here
      end
    end
  end
end

require("topic_list")
local tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)

tl:AddTopics("bounty hunter",topicBountyHunter)
tl:AddTopics("money (.*)", topicMoney)
tl:AddTopics("commit money (.*)", topicCommitMoney)

tl:AddTopics("royal fame",topicRoyalFame)
tl:AddTopics("fame (.*)",topicFame)
tl:AddTopics("commit fame (.*)",topicCommitFame)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))