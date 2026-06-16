-- transfer royal exp to money, fame, skills or vouchers
-- todo remove redundance in script

player = event.activator
npc = event.me
require("interface_builder")
ib = InterfaceBuilder()

local MAX = game.MAXLEVEL

require("scripts/functions/getreallevel.lua")
local real_level = getRealLevel(player)

local MONEY_EXP_FACTOR = 1 -- this means 1 royal experience = 1 copper
local VOUCHERPRICE = 5000000 -- voucher price in royal experience

-- this is not targeted by npc_trainer, instead we use it intern here
to_train =
{
  {skill_name = "Punching", icon = "sk_011.101"},
  {skill_name = "Cleave Weapons", icon = "sk_005.101"},
  {skill_name = "Impact Weapons", icon = "sk_006.101"},
  {skill_name = "Pierce Weapons", icon = "sk_007.101"},
  {skill_name = "Slash Weapons", icon = "sk_008.101"},
  {skill_name = "Throwing", icon = "sk_016.101"},
  {skill_name = "bow archery", icon = "sk_012.101"},
  {skill_name = "crossbow archery", icon = "sk_014.101"},
  {skill_name = "sling archery", icon = "sk_013.101"},
  {skill_name = "Find Traps", icon = "sk_002.101"},
  {skill_name = "Remove Trap", icon = "sk_015.101"},
  {skill_name = "Divine Prayers", icon = "sk_001.101"},
  {skill_name = "Wizardry Spells", icon = "sk_017.101"},
  {skill_name = "Magic Devices", icon = "sk_004.101"}
}

-- this is easiest solution atm to add this skill to players, could be done better
local sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
if sk_fame == nil then
  player:AcquireSkill(game.SKILL_ROYAL_FAME, game.LEARN) -- this function has no return, so we need to get the skill again
  sk_fame = player:GetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME)
  if sk_fame == nil then
    assert(sk_fame, "error: skill royal fame")
  end
end

-- sub function called from toValue
local function toVal(amount, name)
  amount = tonumber(amount)
  if amount == nil or amount == 0 then
    return 0
  end
  if string.sub("copper", 1, string.len(name)) == name then
    return amount
  end
  if string.sub("silver", 1, string.len(name)) == name then
    return amount * 100
  end
  if string.sub("gold", 1, string.len(name)) == name then
    return amount * 10000
  end
  if string.sub("mithril", 1, string.len(name)) == name then
    return amount * 10000000
  end
  return 0
end

-- transfer a money string like 1g2SILver3cop to value
-- uses same logic than c equivalent get_money_from_string, but don't use money object
-- 0 is nothing, +x is x, -1 is all
local function toValue(text)
  if string.sub(text, 1, 3) == "all" then
    return -1
  end
  local value = 0
  local mode = false
  local s_amount = ""
  local s_name = ""
  local length = string.len(text)
  for i = 1, length, 1 do

    local c = string.sub(text, i, i)
    if c ~= " " then -- we ignore all white spaces, so our logic also works 1g2s3c
      if mode == false then -- mode is number
        if tonumber(c) ~= nil then
          s_amount = s_amount .. c -- this char is still the value
        else -- switch mode
          mode = true
          s_name = c -- here starts the coin name
        end
      else -- mode is text
        if tonumber(c) == nil then
           s_name = s_name .. c
        else -- now we have full amount and text
           value = value + toVal(s_amount, s_name)
           s_amount = c -- here starts the next number
           s_name = ""
           mode = false
        end
      end
    end
  end
  value = value + toVal(s_amount, s_name) -- for the last text pair
  return value
end

-- calculate the experience, we need to reach next skill level
local function to_pay(skill)
  local sobj = player:GetSkill(game.TYPE_SKILL, skill)

  if sobj == nil then
    return 0 -- we simply return 0 here, only to avoid crash, normally the checks for the skills are outside this function
  end

  local slevel = sobj.level + 1

  local costs = 0
  local exp_threshold = game:GetExpThreshold(slevel);
  if (exp_threshold) then
    local sexp = sobj.experience
    costs = exp_threshold - sexp
  end
  return costs
end

local function topicDefault()
  ib:SetTitle("Greetings")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    --force.experience=2000000000; -- for fast script testing MAX 2000000000
    ib:SetMsg("The royal family thanks you for fighting against our enemies.\n\n")
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
    ib:AddMsg("What do you want to do with this?")
    ib:AddLink("I want money!", "bounty hunter")
    ib:AddLink("I want royal fame!", "royal fame")
    ib:AddLink("I want train my skills!", "training")
    ib:AddLink("I want buy royal vouchers!", "voucher")
  end
end

local function topicBountyHunter()
  ib:SetTitle("Bounty Hunter")
  ib:SetLHSButton("Back", "hello")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
    ib:AddMsg("The royal house can give you ~" .. player:ShowCost(force.experience/MONEY_EXP_FACTOR) .. "~ for this.\n\n")

    if math.floor(force.experience / MONEY_EXP_FACTOR) > 0 then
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
  ib:SetTitle("Bounty Hunter")
  ib:SetLHSButton("Back", "bounty hunter")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or math.floor(force.experience / MONEY_EXP_FACTOR) == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local amount = toValue(what)
    local experience = 0
    if amount == -1 then
      amount = math.floor(force.experience / MONEY_EXP_FACTOR) -- withdraw "all" or the max possible amount
    end

    if amount == 0 then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    else
      local experience = amount * MONEY_EXP_FACTOR
      ib:AddMsg("You want to transfer ~".. experience .. "~ royal experience\n\n")
      ib:AddMsg("to ~" .. player:ShowCost(amount).. "~?\n\n")

      if experience > force.experience then
        ib:AddMsg("Sure, you only need to grind ~" .. experience - force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        ib:AddMsg("You are sure? You can't reverse this!")
        ib:AddLink("Yes, give me the money.", "commit money " .. experience)
      end
    end
  end
end

-- what is here the exp a player want to transfer to money
function topicCommitMoney(what)
  ib:SetTitle("Bounty Hunter")
  ib:SetLHSButton("Back", "bounty hunter")

  force = player:PresentArchInOb("_royal_experience")
  local experience = 0
  if (force~=nil) then
    experience=force.experience
  end

  local transfer = tonumber(what)
  if transfer==nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
  elseif transfer <= 0 or transfer > 2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
  else
    if transfer > experience then
      ib:AddMsg("Sure, you only need to grind ~" .. transfer-experience .. "~ more exp!\n\n")
      ib:AddMsg("I will wait for you here.")
    else
      money = math.floor(transfer / MONEY_EXP_FACTOR)
      if money == 0 then
        ib:AddMsg("You need at least ".. MONEY_EXP_FACTOR .. " experience for a transfer.")
      else  -- finally the transfer
        ib:AddMsg("" .. npc.name .. " gives you ~" .. player:ShowCost(money).. "~\n\n")
        ib:AddMsg("for your ~".. money * MONEY_EXP_FACTOR .. "~ royal experience.\n\n")
        force.experience = force.experience - money * MONEY_EXP_FACTOR
        ib:AddMsg("You now have ~" .. force.experience .. "~ royal experience.\n\n")
        local m = math.floor(money / 10000000)
        money = money - m * 10000000
        local g = math.floor(money / 10000)
        money = money - g * 10000
        local s = math.floor(money / 100)
        local c = money -s*100
        ib:SetCoins(c, s, g, m)
        player:AddMoney(c, s, g, m)
      end
    end
  end
end

local function topicRoyalFame()
  ib:SetTitle("Glory Hunter")
  ib:SetLHSButton("Back", "hello")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
    ib:AddMsg("Your royal fame is level ~" .. sk_fame.level .. "~ exp ~".. sk_fame.experience .."~.\n\n")

    if sk_fame.level >= game.MAXLEVEL then
      ib:AddMsg("You reached the highest royal fame level!\n\n")
      ib:AddMsg("|"..npc.name.." bows to you.|\n\nIt's a honour to meet you.")
    elseif sk_fame.level >= real_level then
      ib:AddMsg("Increase you main level first!")
    else
      local exp_to = game:GetExpThreshold(sk_fame.level + 1) - sk_fame.experience

      ib:AddMsg("You need ~" .. exp_to .. "~ exp for royal fame level ~".. sk_fame.level + 1 .."~.\n\n")
      ib:AddMsg("Enter the amount of exp you want to transfer\n")
      ib:AddMsg("or ~fame all~ to transfer all your exp.\n\n")

      if force.experience >= exp_to then
        ib:AddLink("fame to level " .. sk_fame.level + 1, "fame " .. exp_to)
      end
      ib:AddLink("fame all", "fame " .. force.experience)
      ib:SetTextfield("fame ")
    end
  end
end

-- what is here the fame
function topicFame(what)
  ib:SetTitle("Glory hunter")
  ib:SetLHSButton("Back", "royal fame")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local transfer = tonumber(what)
    if transfer == nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    elseif transfer <= 0 or transfer > 2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
    else
      if transfer > force.experience then
        ib:AddMsg("Sure, you only need to grind ~" .. transfer-force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        -- cap value to max possible value if needed
        if transfer > game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience then
          transfer = game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience
        end

        if transfer > game:GetExpThreshold(real_level) - sk_fame.experience then
          transfer = game:GetExpThreshold(real_level) - sk_fame.experience
        end

        if transfer > 0 then
          ib:AddMsg("Transfer ~" .. transfer .. "~ royal experience to royal fame?\n\n")
          ib:AddMsg("You are sure? You can't reverse this!")
          ib:AddLink("Yes, give me the fame!", "Commit fame " .. transfer)
        else
          ib:AddMsg("You cannot transfer more royal experience to royal fame!")
        end
      end
    end
  end
end

-- what is here the fame
function topicCommitFame(what)
  ib:SetTitle("Commit Fame")
  ib:SetLHSButton("Back", "royal fame")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before asking me to reward you.\n\n")
  else
    local transfer = tonumber(what)
    if transfer == nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
    elseif transfer <= 0 or transfer > 2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
    else

      if transfer > force.experience then
        ib:AddMsg("Sure, you only need to grind ~" .. transfer-force.experience .. "~ more exp!\n\n")
        ib:AddMsg("I will wait for you here.")
      else
        -- cap value to max possible value if needed
        if transfer > game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience then
          transfer = game:GetExpThreshold(game.MAXLEVEL) - sk_fame.experience
        end

        if transfer > game:GetExpThreshold(real_level) - sk_fame.experience then
          transfer = game:GetExpThreshold(real_level) - sk_fame.experience
        end

        if transfer > 0 then
          ib:AddMsg("So it's enough for you to serve the royal family?\n\n")
          ib:AddMsg("|" .. npc.name .. " shakes your hand and thanks you.|\n\n")
          ib:AddMsg("You transfer ~" .. transfer .. "~ royal experience to royal fame!\n\n")

          player:SetSkill(game.TYPE_SKILL, game.SKILL_ROYAL_FAME, 0, transfer) -- 0 relative +0 level, +transfer exp
          force.experience = force.experience - transfer
          player:Sound(player.x, player.y, game.SOUND_LEARN_SPELL) -- SetSkill triggers no sound, so we do this here
        else
          ib:AddMsg("You cannot transfer more royal experience to royal fame!")
        end
      end
    end
  end
end

function topicTraining()
  ib:SetTitle("Train Skills")
  ib:SetLHSButton("Back", "hello")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.")

    for index, data in to_train do
      local skill_number = game:GetSkillNr(data.skill_name)
      if skill_number == -1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .. "!")
      else
        local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
        -- players can only train skills when they know them. Other we ignore here.
        if skill ~= nil then
          local slevel = skill.level + 1 -- level to train
          if (slevel < MAX) then
            if (slevel <= sk_fame.level) then
              if real_level >= slevel then
                -- We have skill names including space char, but space is also the separator when sending SENTIence commands
                -- I bypass this problem here by replacing space with underline char and later undo this.
                ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. to_pay(skill_number) .. " exp" , "train " .. string.gsub(data.skill_name, " ", "_"), data.icon, "I can train you in " .. data.skill_name)
              else
                ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. to_pay(skill_number) .. " exp" , "training" , data.icon, "Increase your main level.")
               end
            else
              ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. to_pay(skill_number) .. " exp" , "training", data.icon, "Increase your fame level.")
            end
          else
            ib:AddSelect("Train " .. data.skill_name, "training", data.icon, "Who in the world should train you? You are really a master!")
          end
        end
      end
    end
  end
end

-- show the skills defined in array and learned by player, build links
local function topicTrain(skill_name)
  if skill_name ~= nil then
    skill_name = string.gsub(skill_name, "_", " ")
  end
  ib:SetTitle("Train " .. skill_name)
  ib:SetLHSButton("Back", "training")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")

    if skill_name ~= nil then
      for i, data in to_train do
        if string.lower(data.skill_name) == skill_name then
          local skill_number = game:GetSkillNr(to_train[i].skill_name)
          if skill_number ~= -1 then
            skill = player:GetSkill(game.TYPE_SKILL, skill_number)
            if skill == nil then
              ib:SetMsg("You like to troll me?\n\nYou better learn this skill first, before try to train it.")
              return
            end

            local slevel = skill.level + 1
            if (slevel > sk_fame.level) then
              ib:SetMsg("Increase your fame level.")
              return
            end
            if (slevel > MAX) then
              ib:SetMsg("Who in the world should train you? You are really a master!")
              return
            end

            if real_level >= slevel then
              local costs = to_pay(skill_number)
              ib:AddMsg("Your " .. skill.name .. " is level ~" .. skill.level .. "~ exp ~".. skill.experience .."~.\n\n")

              ib:AddMsg("You need ~" .. costs .. "~ exp for " .. skill.name .. " level ~".. slevel .."~.\n\n")
              ib:AddMsg("Enter the amount of exp you want to transfer\n")
              ib:AddMsg("or ~train " .. skill.name .. " all~ to transfer all your exp.\n\n")

              local name = string.gsub(skill.name," ","_")
              if costs <= force.experience then
                ib:AddLink("Train " .. skill.name .. " to level " .. slevel, "train " .. name .. " " .. costs)
              end
              ib:AddLink("Train " .. skill.name .. " all", "train " .. name .. " " .. force.experience)
              ib:SetTextfield("train " .. name .. " ")
              return

            else
              ib:SetMsg("Increase your main level.")
            end
            return
          end
          ib:SetMsg("Skill definition error.")
          return
        end
      end
    end
  ib:SetMsg("I don't know this skill.")
  end
end

-- this logic need to handle all kind of wrong user input, it adjusts to the max possible allowed transfer, it allows partial exp transfer
local function topicTrainExp(skill_name, transfer)
  if skill_name ~= nil then
    skill_name = string.gsub(skill_name, "_", " ")
  end

  ib:SetTitle("Train " .. skill_name)
  ib:SetLHSButton("Back", "training")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    transfer = tonumber(transfer)
    if transfer == nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
      return
    elseif transfer <= 0 or transfer > 2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
      return
    end

    if skill_name ~= nil then
      for i, data in to_train do
        if string.lower(data.skill_name) == skill_name then
          local skill_number = game:GetSkillNr(to_train[i].skill_name)
          if skill_number ~= -1 then
            skill = player:GetSkill(game.TYPE_SKILL, skill_number)
            if skill == nil then
              ib:SetMsg("You like to troll me?\n\nYou better learn this skill first, before try to train it.")
              return
            end

            local level = skill.level + 1
            if (level > MAX) then
              ib:SetMsg("Who in the world should train you? You are really a master!")
              return
            end

            ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
            ib:AddMsg("You want to transfer ~" .. transfer .. "~ royal experience.\n\n")

            -- use a loop to find out, how high we are allowed to train (main level and fame level cap)
            local allowed_transfer = 0
            repeat
              if (level > real_level) then
                ib:AddMsg("You cannot train higher than your main level ~" .. real_level .. "~.\n\n")
                break
              end
              if (level > sk_fame.level) then
                ib:AddMsg("You cannot train higher than your fame level ~" .. sk_fame.level .. "~.\n\n")
                break
              end

              local exp_threshold = game:GetExpThreshold(level);
              if (exp_threshold) then
                local costs = exp_threshold - skill.experience - allowed_transfer -- ugly, this whole logic could be improved

                if costs > transfer then -- we allow also transfer exp without reaching next level
                  costs = transfer
                end

                if costs > 0 then
                  allowed_transfer = allowed_transfer + costs
                  transfer = transfer - costs
                else
                  -- we handle negative costs, same as zero costs, we ignore this and break the loop
                  break
                end

                if transfer > 0 then -- this means for sure we have enough exp to reach next level
                  level = level + 1
                end
              else
                break  -- this is ugly, but prevent us from endless loop, when we have exp_threshold == nil
              end
            until (transfer <= 0)

            if allowed_transfer > 0 then
              if transfer > 0 then
                ib:AddMsg("You can only transfer ~" .. allowed_transfer .. "~ royal experience.\n\n")
              end
              ib:AddMsg("Transfer ~" .. allowed_transfer .. "~ royal experience to " .. skill_name .. "?\n\n")
              ib:AddMsg("You are sure? You can't reverse this!")
              ib:AddLink("Yes, transfer the royal experience!", "commit train " .. string.gsub(skill_name, " ", "_") .. " " .. allowed_transfer)
            end
            return
          end
          ib:SetMsg("Skill definition error.")
          return
        end
      end
    end
  ib:SetMsg("I don't know this skill.")
  end


end

-- this is a lot of redundancy to topicTrainExp
local function topicCommitTrainExp(skill_name, transfer)
  if skill_name ~= nil then
    skill_name = string.gsub(skill_name, "_", " ")
  end
  ib:SetTitle("Commit Train " .. skill_name)
  ib:SetLHSButton("Back", "training")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil or force.experience == 0 then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    transfer = tonumber(transfer)
    if transfer == nil then
      ib:AddMsg("WHAT did you said? You are mumbling.")
      return
    elseif transfer <= 0 or transfer > 2000000000 then
      ib:AddMsg("Is this a typo or a troll?\n\nYou can't transfer this.")
      return
    end

    if skill_name ~= nil then
      for i, data in to_train do
        if string.lower(data.skill_name) == skill_name then
          local skill_number = game:GetSkillNr(to_train[i].skill_name)
          if skill_number ~= -1 then
            skill = player:GetSkill(game.TYPE_SKILL, skill_number)
            if skill == nil then
              ib:SetMsg("You like to troll me?\n\nYou better learn this skill first, before try to train it.")
              return
            end

            local level = skill.level + 1
            if (level > MAX) then
              ib:SetMsg("Who in the world should train you? You are really a master!")
              return
            end

            -- use a loop to find out, how high we are allowed to train (main level and fame level cap)
            local allowed_transfer = 0
            repeat
              if (level > real_level) then
                ib:AddMsg("You cannot train higher than your main level ~" .. real_level .. "~.\n\n")
                break
              end
              if (level > sk_fame.level) then
                ib:AddMsg("You cannot train higher than your fame level ~" .. sk_fame.level .. "~.\n\n")
                break
              end

              local exp_threshold = game:GetExpThreshold(level);
              if (exp_threshold) then
                local costs = exp_threshold - skill.experience - allowed_transfer

                if costs > transfer then -- we allow also transfer exp without reaching next level
                  costs = transfer
                end

                if costs > 0 then
                  allowed_transfer = allowed_transfer + costs
                  transfer = transfer - costs
                else
                  -- we handle negative costs, same as zero costs, we ignore this and break the loop
                  break
                end

                if transfer > 0 then -- this means for sure we have enough exp to reach next level
                  level = level + 1
                end
              else
                break  -- this is ugly, but prevent us from endless loop, when we have exp_threshold == nil
              end
            until (transfer <= 0)

            if allowed_transfer > 0 then
              if (transfer > 0) then
                ib:AddMsg("You can only transfer ~" .. allowed_transfer .. "~ royal experience.")
                return
              end
              player:SetSkill(game.TYPE_SKILL, skill_number, 0, allowed_transfer) -- SetSkill wants relative parameter so +exp here
              force.experience = force.experience - allowed_transfer
              ib:AddMsg("You transfered ~" .. allowed_transfer .."~ royal experience to " .. skill_name ..".\n\n")
            end
            return
          end
          ib:SetMsg("Skill definition error.")
          return
        end
      end
    end
  ib:SetMsg("I don't know this skill.")
  end
end

local function topicVoucher()
  ib:SetTitle("Voucher Hunter")
  ib:SetLHSButton("Back", "hello")

  force = player:PresentArchInOb("_royal_experience")
  if force == nil then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
    ib:AddMsg("One voucher costs ~" .. VOUCHERPRICE .. "~ royal experience.\n\n")

    if force.experience < VOUCHERPRICE then
      ib:AddMsg("You better hunt more enemies, before thinking of buying royal vouchers.\n\n")
      return
    end

    local limit = math.floor(force.experience / VOUCHERPRICE)
    ib:AddMsg("You can buy up to ~" .. limit .. "~ royal vouchers.\n\n")
    ib:AddMsg("How many vouchers do you want buy?\n\n")

    ib:AddMsg("Enter the amount of vouchers you want to buy.\n\n")
    ib:AddLink("voucher 1", "voucher 1")
    ib:SetTextfield("voucher ")
  end
end

local function topicBuyVoucher(vouchers)
  ib:SetTitle("Buy Voucher")
  ib:SetLHSButton("Back", "voucher")

  vouchers = tonumber(vouchers)
  if vouchers == nil or vouchers <=0 then
    ib:AddMsg("WHAT did you said? You are mumbling.")
    return
  end

  force = player:PresentArchInOb("_royal_experience")
  if force == nil then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    if force.experience < vouchers * VOUCHERPRICE then
      ib:AddMsg("You better hunt more enemies, before thinking of buying royal vouchers.\n\n")
      return
    else
      ib:AddMsg("You have currently ~" .. force.experience .. "~ royal experience.\n\n")
      ib:AddMsg("One voucher costs ~" .. VOUCHERPRICE .. "~ royal experience.\n\n")
      ib:AddMsg("You want to buy ~" .. vouchers .. "~ for ~" .. vouchers * VOUCHERPRICE .. "~ royal experience.\n\n")
      ib:AddMsg("Are you sure?")
      ib:AddLink("Yes give me the vouchers", "commit voucher " .. vouchers)
    end
  end
end

local function topicCommitVoucher(vouchers)
  ib:SetTitle("Commit Voucher")
  ib:SetLHSButton("Back", "voucher")

  vouchers = tonumber(vouchers)
  if vouchers == nil or vouchers <=0 then
    ib:AddMsg("WHAT did you said? You are mumbling.")
    return
  end

  force = player:PresentArchInOb("_royal_experience")
  if force == nil then
    ib:AddMsg("You better slay our enemies before talking to me.\n\n")
  else
    if force.experience < vouchers * VOUCHERPRICE then
      ib:AddMsg("You better hunt more enemies, before thinking of buying royal vouchers.\n\n")
      return
    else

      -- todo generate the vouchers ...

      local ob = game:CreateObject("voucher", game.IDENTIFIED, vouchers)
      if ob == nil then
        ib:AddMsg("Error: Can't create vouchers.") -- todo script error msg
        return
      end

      local pickedup = player:PickUp(ob, nil, vouchers)
      if pickedup == nil then
        ib:AddMsg("Error: Can't pickup vouchers.") -- todo script error msg
        return
      end

      force.experience = force.experience - vouchers * VOUCHERPRICE
      ib:AddMsg("You spent ~" .. vouchers * VOUCHERPRICE .. "~ exp and bought ~" .. vouchers .. "~ vouchers.\n\n")
      ib:AddMsg("You have now ~" .. force.experience .. "~ royal experience.\n\n")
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

tl:AddTopics("royal fame", topicRoyalFame)
tl:AddTopics("fame (.*)", topicFame)
tl:AddTopics("commit fame (.*)", topicCommitFame)

tl:AddTopics("training", topicTraining)
tl:AddTopics("train (.*)", topicTrain)
tl:AddTopics("train (.*) (.*)", topicTrainExp)
tl:AddTopics("commit train (.*) (.*)", topicCommitTrainExp)

tl:AddTopics("voucher", topicVoucher)
tl:AddTopics("voucher (.*)", topicBuyVoucher)
tl:AddTopics("commit voucher (.*)", topicCommitVoucher)

ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))