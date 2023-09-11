player = event.activator
npc = event.me
require("interface_builder")
ib = InterfaceBuilder()

-- don't use group -1 or group -2, its used intern in script
skill_list =
{
  {skill_name = "Cleave Weapons", group = 1},
  {skill_name = "Impact Weapons", group = 1},
  {skill_name = "Pierce Weapons", group = 1},
  {skill_name = "Slash Weapons", group = 1},
  {skill_name = "Bow archery", group = 2},
  {skill_name = "Crossbow archery", group = 2},
  {skill_name = "Sling archery", group = 2}
}

local function topicDefault()
  ib:SetTitle("Greetings")
  ib:SetMsg("Hello! I can change your skills for money\n\n")
  ib:SetMsg("Let me check, what I can do for you ...\n\n")

  local skill_counter = 0
  local skill_index = -1
  local current_skill = nil

  local noskill=true
  for index, data in skill_list do
    local skill_number=game:GetSkillNr(data.skill_name)
    if skill_number==-1 then
      ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
    else
      local skill = player:GetSkill(game.TYPE_SKILL, skill_number)
      if skill ~= nil then
        ib:AddLink("I can change your " .. skill.name .. " (Level " .. skill.level .. ").", "change " .. skill.name)
        noskill=false
      end
    end
  end
  if noskill==true then
    ib:AddMsg("\n\nSorry, you have no skills, I could change for you.\n\nI can't help you.")
  end
end

local function change(skill_name)
  ib:SetTitle("Change Skill")

  local skill_number=-1
  local group=-1
  local noskill=true
  for index, data in skill_list do
    if skill_name == string.lower(data.skill_name) then
      -- Sentience auto lowercases parameter before calling functions, so we can only compare lower cased strings
      skill_name=data.skill_name -- undo this behaviour
      group=data.group -- remember this for later
      noskill=false
      break
    end
  end

  -- skill is not in our list
  if noskill == true then
    ib:AddMsg("\n\nI can't train your " .. skill_name .." skill, whatever.")
    return
  end

  -- script error: wrong skillname in array
  local skill_number=game:GetSkillNr(skill_name)
  if skill_number==-1 then
    ib:AddMsg("\n\nERROR : There is no definition for " .. skill_name .."!")
    return
  end

  -- player didn't know that skill
  local skill_from = player:GetSkill(game.TYPE_SKILL, skill_number)
  if skill_from == nil then
    ib:AddMsg("\n\nYou didn't know " .. skill_name .."!")
    return
  end

  local noskill=true
  for index, data in skill_list do
    if skill_name ~= data.skill_name then -- skip the skill we want change from
      local skill_number=game:GetSkillNr(data.skill_name)
      if skill_number==-1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
      else
        if data.group == group then -- only allow transfers in same group
          local skill_to = player:GetSkill(game.TYPE_SKILL, skill_number)
          if skill_to == nil then
            ib:AddLink("Change " .. skill_from.name .. " (" .. skill_from.level ..") to " .. data.skill_name .. ".", "change " .. skill_from.name .. " to " .. data.skill_name)
            noskill=false
          else -- logic for multi skills
            if skill_from.experience~=skill_to.experience then
              ib:AddLink("Change " .. skill_from.name .. " (" .. skill_from.level ..") to " .. skill_to.name .. " (" .. skill_to.level .. ").", "change " .. skill_from.name .. " to " .. skill_to.name)
              noskill=false
            end
          end
        end
      end
    end
  end
  if noskill==true then
    ib:AddMsg("\n\nSorry, you have no skills, I could change to for you.\n\nI can't help you.")
  end
end

local function change_to(skill_from_name, skill_to_name)
  ib:SetTitle("Change Skill")

  if skill_from_name==skill_to_name then
    ib:AddMsg("\n\nFunny, a comedian!")
    return
  end

  local skill_from = nil
  local skill_to = nil
  local group1=-1
  local group2=-2

  -- we make error handling a little shorter here
  for index, data in skill_list do
    -- Sentience auto lowercases para before calling function, so we can only compare lower cased strings
    if string.lower(data.skill_name) == skill_from_name then
      skill_from_name=data.skill_name -- undo the SENTInce lowercase for output
      local skill_number=game:GetSkillNr(data.skill_name)

      if skill_number==-1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
        return
      else
        skill_from = player:GetSkill(game.TYPE_SKILL, skill_number)
        if skill_from == nil then
          ib:AddMsg("\n\nYou didn't know " .. skill_from_name .."!")
          return
        end
        group1=data.group
      end
    end

    if string.lower(data.skill_name) == skill_to_name then
      skill_to_name=data.skill_name

      local skill_number=game:GetSkillNr(data.skill_name)
      if skill_number==-1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
        return
      else
        skill_to = player:GetSkill(game.TYPE_SKILL, skill_number)
        -- no nil check here, we want allow to change to not knows skills
        group2=data.group
      end
    end
  end

  if group1 ~= group2 then
    ib:AddMsg("I can't change this!")
    return
  end

  if skill_to==nil then
    ib:AddMsg("I can change your ~" .. skill_from_name .. "~ (Level ~" .. skill_from.level .. "~)\n")
    ib:AddMsg("to ~".. skill_to_name .. "~.\n\n")
    ib:AddMsg("This will cost you ~" .. skill_from.level .."~ Gold.\n\n")
  else
    if skill_from.experience==skill_to.experience then
      ib:AddMsg("\n\nFunny, a comedian!")
      return
    else
      ib:AddMsg("I can swap ~" .. skill_from_name .. "~ (Level ~" .. skill_from.level .. "~ exp ~".. skill_from.experience .."~)\n")
      ib:AddMsg("with ~".. skill_to_name .. "~ (Level ~" .. skill_to.level .. "~ exp ~" .. skill_to.experience .. "~).\n\n")
      ib:AddMsg("This will cost you ~" .. skill_from.level + skill_to.level .."~ Gold.\n\n")
    end
  end
  ib:AddMsg("You are sure you want this?\n")
  ib:AddLink("Yes I want!", "commit change " .. skill_from_name .. " to " .. skill_to_name)
end

-- TODO we have 2 redundant sanity checks, make a function for this
local function commit_change_to(skill_from_name, skill_to_name)
  ib:SetTitle("Commit Change Skill")
  local skill_counter = 0
  local current_skill = nil
  local valid = false

    if skill_from_name==skill_to_name then
    ib:AddMsg("\n\nFunny, a comedian!")
    return
  end

  local skill_from = nil
  local skill_to = nil
  local group1=-1
  local group2=-2

  -- we make error handling a little shorter here
  for index, data in skill_list do
    -- Sentience auto lowercases para before calling function, so we can only compare lower cased strings
    if string.lower(data.skill_name) == skill_from_name then
      skill_from_name=data.skill_name -- undo the SENTInce lowercase for output
      local skill_number=game:GetSkillNr(data.skill_name)

      if skill_number==-1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
        return
      else
        skill_from = player:GetSkill(game.TYPE_SKILL, skill_number)
        if skill_from == nil then
          ib:AddMsg("\n\nYou didn't know " .. skill_from_name .."!")
          return
        end
        group1=data.group
      end
    end

    if string.lower(data.skill_name) == skill_to_name then
      skill_to_name=data.skill_name

      local skill_number=game:GetSkillNr(data.skill_name)
      if skill_number==-1 then
        ib:AddMsg("\n\nERROR : There is no definition for " .. data.skill_name .."!")
        return
      else
        skill_to = player:GetSkill(game.TYPE_SKILL, skill_number)
        -- no nil check here, we want allow to change to not knows skills
        group2=data.group
      end
    end
  end

  if group1 ~= group2 then
    ib:AddMsg("I can't change this!")
    return
  end

  if skill_to==nil then
    if player:PayAmount(skill_from.level * 10000) == 1 then -- 10000 = 1 gold
      ib:AddMsg("As you wish!\n\n")
      ib:AddMsg("Changed ~" .. skill_from.name .. "~ at Level ~" .. skill_from.level .. "~ (Exp ~" .. skill_from.experience .."~)\n\n")
      ib:AddMsg("to ~".. skill_to_name .."~.")
      local weapon = player:GetEquipment(game.EQUIP_WEAPON1)
      if weapon ~= nil then
        player:Apply(weapon, game.UNAPPLY_ALWAYS) -- what happens to a cursed weapon?
      end

      -- changing skills, we need to set the new skill FIRST, before removing the old skill
      -- if not set_exp could adjusting main level down and up perhaps
      local temp=game:GetSkillNr(skill_to_name)
      player:AcquireSkill(temp, game.LEARN)
      player:SetSkill(player:GetSkill(game.TYPE_SKILL, temp), 0, skill_from.experience)
      player:AcquireSkill(game:GetSkillNr(skill_from_name), game.UNLEARN)
      player:Fix() -- better call a fix player here
    else
      ib:SetMsg("\nYou don't have enough money.\nCome back if you have the money." )
    end
  else
    if skill_from.experience~=skill_to.experience then
      if player:PayAmount((skill_from.level + skill_to.level) * 10000) == 1 then -- 10000 = 1 gold
        ib:AddMsg("As you wish!\n\n")
        ib:AddMsg("Swaped ~" .. skill_from.name .. "~ at Level ~" .. skill_from.level .. "~ (Exp ~" .. skill_from.experience .. "~)\n\n")
        ib:AddMsg("with ~" .. skill_to_name .. "~ at Level ~" .. skill_to.level .. "~ (Exp ~" .. skill_to.experience .."~) !\n\n")

        -- swapping skills, we need to adjust the lower skill FIRST
        -- if not set_exp could adjusting main level down and up perhaps
        if skill_from.experience>skill_to.experience then
          lower_skill=skill_to
          higher_skill=skill_from
        else
          lower_skill=skill_from
          higher_skill=skill_to
        end

        local low_exp = lower_skill.experience
        local high_exp = higher_skill.experience
        player:SetSkill(lower_skill, 0, high_exp - low_exp) -- we need to add delta exp
        player:SetSkill(higher_skill, 0, -(high_exp - low_exp)) -- we need to sub delta exp

        player:Fix() -- better call a fix player here
        player:Sound(player.x, player.y, game.SOUND_LEARN_SPELL ) -- SetSkill triggers no sound, so we do this here

      else
        ib:SetMsg("\nYou don't have enough money.\nCome back if you have the money.")
      end
    else
      ib:SetMsg("\nFunny. You have not better things to do?")
    end
  end
end

require("topic_list")
local tl = TopicList()
tl:AddGreeting(nil, topicDefault)
tl:SetDefault(topicDefault)

tl:AddTopics("change (.*)", change)
tl:AddTopics("change (.*) to (.*)", change_to)
tl:AddTopics("commit change (.*) to (.*)", commit_change_to)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
