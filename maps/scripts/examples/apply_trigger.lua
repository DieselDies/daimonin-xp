-- shows some examples to trigger quests via new functions

local player = event.activator

-- player:TriggerQuestItem(qname, [item], [message])

-- player:TriggerQuestItem("Questus Items", nil, nil) -- delivers all 4 quests items to quest example 21

-- delivers all 5 soulstones to quest example 20
-- player:TriggerQuestItem("Find Soulstones", nil, nil)

-- delivers 1 soulstone to quest example 20 game:CreateObject
-- this is only dummy object to trigger. we need only the matching name and the nrof
-- the quest item generated in player directory gets all the information from the quest object inside the quest object themself
-- tmp = game:CreateObject("quest_object", 1, 1)
-- tmp.name = "Soulstone"
-- tmp.quantity = 1 -- lua side nrof is named quantity
-- player:TriggerQuestItem("Find Soulstones", tmp, nil) -- delivers 1 soulstone to quest example 20
-- tmp is deleted by gc

-- delivers 1 soulstone to quest example 20 using game:CreateQuestItem
-- tmp = game:CreateQuestItem("Soulstone", 1)
-- player:TriggerQuestItem("Find Soulstones", tmp, nil)

-- delivers 1 soulstone to quest example 20 in one line
-- player:TriggerQuestItem("Find Soulstones", game:CreateQuestItem("Soulstone", 1))
