-- player, npc, ib, to_train, tl need to be global
player = event.activator
npc = event.me

require("interface_builder")
ib = InterfaceBuilder()

-- skill_name must be the correct lua definition for the skill, icon must be a valid icon
to_train =
{
  {skill_name = "Cleave Weapons", icon = "axe_small.101"},
  {skill_name = "Impact Weapons", icon = "club.101"},
  {skill_name = "Pierce Weapons", icon = "dagger.101"},
  {skill_name = "Slash Weapons", icon = "shortsword.101"},
  {skill_name = "Throwing", icon = "t_dagger.101"}
}

local function topic_greeting()
  ib:SetTitle("Greetings")
  ib:SetMsg("Ey, you want some weapon training?\n\n")
  ib:AddMsg("I know a lot about weapons.\n\n")
  ib:AddMsg("I can train you to handle cleave, impact, pierce, slash weapons and can show you, how to become better in this skills.\n\n")
  ib:AddMsg("I also know some basics about throwing weapon skills, if you need some training there.")
  ib:AddLink("Sure.", "training")
  ib:SetLHSButton("Training", "training")
end

require("/scripts/npc_trainer.lua")

require("topic_list")
tl = TopicList()
tl:SetDefault(topic_greeting)
tl = trainerAddTopics(tl)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))
