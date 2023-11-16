 -- npc_trainer core logic - see guildhall/gimli.lua how to use this
 -- TODO build in other bonus, discounts like we have in shop
local MAX = game.MAXLEVEL

local real_level = player.level
local drain = player:PresentArchInOb("_drain")
if drain then
    real_level = real_level + drain.level
end

local function npc_fee(costs)
  -- trainer % change depending to his level
  -- level 1 trainer wants 1% more
  -- level 10 trainer wants 10% more
  -- level 110 trainer wants 110% more
  costs = costs + costs / 100 * npc.level
  return costs
end

local function to_pay(skill)
  local sobj = player:GetSkill(game.TYPE_SKILL, skill)

  if sobj == nil then
    return 0 -- we simply return 0 here, only to avoid crash, normally the checks for the skills are outside this function
  end

  local slevel = sobj.level + 1
  -- local costs = slevel * slevel * (50+slevel) * 3 // old frahak formel
  local costs = 100 * slevel * slevel * 2

  -- skill training including increasing the skill group level, we can train for double the costs
  local sgroup = player:GetSkill(game.TYPE_SKILLGROUP, sobj.magic) -- in skill.magic we find the skill group
  if sgroup == nil or slevel > sgroup.level then
    costs = costs * 2
  end

  -- hybrid training - reduce the costs in relation to current exp.
  local exp_threshold = game:GetExpThreshold(slevel);
  if (exp_threshold) then
    local sexp = sobj.experience
    local exp_delta = exp_threshold - sexp
    if exp_delta > 0 then
      local exp_percent = 100 * exp_delta / exp_threshold
      costs = costs / 100 * exp_percent
    end
  end
  return costs
end

function topic_training() -- we need this global
  ib:SetTitle("Training")
  ib:SetMsg("You have " .. player:ShowCost(player:GetMoney()) .. ".")

  for index, data in to_train do
    local skill_number = game:GetSkillNr(data.skill_name)
    if skill_number == -1 then
      ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
    else
      local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
      if skill == nil then
        ib:AddSelect("Learn " .. data.skill_name .. " - " .. player:ShowCost(npc_fee(500)) , "learn " .. data.skill_name, data.icon, "I can teach you ".. data.skill_name)
      else
        local slevel = skill.level + 1 -- level to train
        if (slevel < MAX) then
          if (slevel <= npc.level) then
            if real_level >= slevel then
              ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. player:ShowCost(npc_fee(to_pay(skill_number))) , "train " .. data.skill_name, data.icon, "I can train you in ".. data.skill_name)
            else
              ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. player:ShowCost(npc_fee(to_pay(skill_number))) , "services" , data.icon, "Increase your main level.")
             end
          else
            ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel, "training", data.icon, "I can't train you anymore.")
          end
        else
          ib:AddSelect("Train " .. data.skill_name, "training", data.icon, "Who in the world should train you? You are really a master!")
        end
      end
    end
  end
end

local function topic_learn(skill_name) -- Sentience auto lower case parameters
  ib:SetTitle("Learn " .. skill_name)
  ib:SetLHSButton("Back" , "Training")

  if skill_name ~= nil then
    for i, data in to_train do
      if string.lower(data.skill_name) == skill_name then
        local skill_number = game:GetSkillNr(to_train[i].skill_name)
        if skill_number ~= -1 then
          if player:GetSkill(game.TYPE_SKILL, skill_number) ~= nil then
            ib:SetMsg("You like to troll me?\n\nYou already know this skill.")
          elseif player:PayAmount(npc_fee(500)) == 1 then -- 5 silver + npc fee
            player:AcquireSkill(skill_number, game.LEARN)
            ib:SetMsg("You learned " .. to_train[i].skill_name)
          else
            ib:SetMsg("You don't have enough money.\n\nCome back if you have the money.")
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

local function topic_train(skill_name)
  ib:SetTitle("Train " .. skill_name)
  ib:SetLHSButton("Back" , "Training")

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
          if (slevel > npc.level) then
            ib:SetMsg("I can't train you anymore.")
            return
          end
          if (slevel > MAX) then
            ib:SetMsg("Who in the world should train you? You are really a master!")
            return
          end

          if real_level >= slevel then
            if player:PayAmount(npc_fee(to_pay(skill_number))) == 1 then
              player:SetSkill(game.TYPE_SKILL, skill_number, 1, 0) -- SetSkill wants relative parameter so +1 level here
              ib:SetMsg("You trained " .. skill.name)
            else
              ib:SetMsg("You don't have enough money\n\nCome back if you have the money." )
            end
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

function trainerAddTopics(t) -- we need this global
  t:AddTopics({"train", "training"}, topic_training)
  t:AddTopics("learn (.*)", topic_learn)
  t:AddTopics("train (.*)", topic_train)
  return t
end