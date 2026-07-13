 -- npc_trainer core logic - see guildhall/gimli.lua how to use this
local MAX = game.MAXLEVEL

require("scripts/functions/calcvalue.lua")

local real_level = player.level
local drain = player:PresentArchInOb("_drain")
if drain then
    real_level = real_level + drain.level
end

local function to_pay(skill)
  local sobj = player:GetSkill(game.TYPE_SKILL, skill)
  if sobj ~= nil then
    local slevel = sobj.level + 1
    local costs = 100 * slevel * npc.level -- trainer fee

    local sgroup = player:GetSkill(game.TYPE_SKILLGROUP, sobj.magic) -- in skill.magic we find the skill group
    if sgroup ~= nil then

      -- hybrid training - reduce the trainer fee in relation to current exp.
      -- add costs in relation to missing exp
      local exp_absolut = game:GetExpThreshold(slevel)
      if (exp_absolut) then
        local exp_relativ = exp_absolut - game:GetExpThreshold(slevel - 1)
        if (exp_relativ) then
          local sexp = sobj.experience
          local exp_delta = exp_absolut - sexp
          if exp_delta > 0 then
            costs = costs * exp_delta / exp_relativ

            -- now the exp (each 10 exp 1 copper)
            costs = costs + exp_delta / 10

            -- skill training including increasing the skill group level, we can train for double the costs
            if slevel > sgroup.level then
                costs = costs * 2
            end

            return calcValue(player, nil, game.COST_BUY , costs)
          end
        end
      end
    end
  end
  game:Log(game.LOG_INFO, "ERROR::npc_trainer.lua:to_pay()")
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
        ib:AddSelect("Learn " .. data.skill_name .. " - " .. player:ShowCost(500) , "learn " .. data.skill_name, data.icon, "I can teach you ".. data.skill_name)
      else
        local slevel = skill.level + 1 -- level to train
        if (slevel <= MAX) then
          if (slevel <= npc.level) then
            if real_level >= slevel then
              ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. player:ShowCost(to_pay(skill_number)) , "train " .. data.skill_name, data.icon, "I can train you in ".. data.skill_name)
            else
              ib:AddSelect("Train " .. data.skill_name .. " Level " .. slevel .. " - " .. player:ShowCost(to_pay(skill_number)) , "services" , data.icon, "Increase your main level.")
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
          elseif player:PayAmount(500) == 1 then -- 5 silver + npc fee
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
            if player:PayAmount(to_pay(skill_number)) == 1 then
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