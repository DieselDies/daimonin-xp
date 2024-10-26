-- this is only a fast solution to have a way for players who finished knight quest to add/remove their "Sir" title.
-- i want extend this to more titles stored in a datastore system
-- also a command to switch titles would be better than this npc.

npc = event.me
player = event.activator

require("interface_builder")
ib = InterfaceBuilder()

local knight_quest, knight_qstat = player:GetQuest("Knight Denagog")
-- object:CheckInventory(mode, arch, name, title, type)
local rank_force = player:CheckInventory(game.FNO_MODE_INV_ONLY, "rank_force", "RANK_FORCE")

function topicGreetings()
  ib:SetTitle("Greetings")

  if knight_qstat == game.QSTAT_DONE then
    if rank_force ~= nil then
      ib:SetMsg("Nice to see you, |" .. rank_force.title .. "| " .. player:GetName() .. ".")

      if rank_force.title ~= nil and rank_force.title ~= "" then
        ib:AddLink("Set my rank title to titleless.", "Mr")
      end

      if player.f_is_female == true then
        if rank_force.title ~= "Dame" then
          ib:AddLink("Set my rank title to Dame!", "Dame")
        end
      else -- I dont check for is_male, so every other possible situation leading to Sir.
        if rank_force.title ~= "Sir" then
          ib:AddLink("Set my rank title to Sir!", "Sir")
        end
      end
    else
     ib:SetMsg("You better talk to a dev. Your rank force is broken.")
    end
  else
    ib:SetMsg("You better speak with King Sigmar.")
  end
end

function topicMr()
  if knight_qstat == game.QSTAT_DONE then
    if rank_force ~= nil and rank_force.title ~= nil and rank_force.title ~= "" then
      player:SetRank("Mr") -- Mr is keyword to clear rank title
    end
  end
  topicGreetings()
end

function topicSir()
  if knight_qstat == game.QSTAT_DONE then
    if player.f_is_female == false then
      if rank_force ~= nil and rank_force.title ~= "Sir" then
        -- player:ChannelMsg("PA", "is now a Sir!", game.CHANNEL_MODE_EMOTE) -- only to test this
        -- should be once on king, when players finish their quest
        player:SetRank("Sir")
      end
    end
  end
  topicGreetings()
end

function topicDame()
  if knight_qstat == game.QSTAT_DONE then
    if player.f_is_female == true then
      if rank_force ~= nil and rank_force.title ~= "Dame"then
        -- player:ChannelMsg("PA", "is now a Dame!", game.CHANNEL_MODE_EMOTE) -- only to test this
        -- should be once on king, when players finish their quest
        player:SetRank("Dame")
      end
    end
  end
  topicGreetings()
end

require("topic_list")
tl = TopicList()
tl:SetDefault(topicGreetings)
tl:AddTopics("mr", topicMr)
tl:AddTopics("sir", topicSir)
tl:AddTopics("dame", topicDame)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
