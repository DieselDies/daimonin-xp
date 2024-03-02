-- script using npc_quest.lua, for more information see quest_example.lua and npc_quest.lua
player = event.activator
npc = event.me

white_list =
{
    {name = "Demon lords pendant"},

    {artifact = "hat_warlock"},
    {artifact = "cloak_warlock"},
    {artifact = "shoulder_warlock"},
    {artifact = "bracers_warlock"},
    {artifact = "gauntlets_warlock"},
    {artifact = "armour_warlock"},
    {artifact = "belt_warlock"},
    {artifact = "legs_warlock"},
    {artifact = "boots_warlock"},
    {artifact = "shield_warlock"},

    {artifact = "helmet_life"},
    {artifact = "cloak_life"},
    {artifact = "shoulder_life"},
    {artifact = "bracers_life"},
    {artifact = "gauntlets_life"},
    {artifact = "armour_life"},
    {artifact = "belt_life"},
    {artifact = "legs_life"},
    {artifact = "boots_life"},
    {artifact = "shield_life"},

    {artifact = "helmet_moroch"},
    {artifact = "cloak_moroch"},
    {artifact = "shoulder_moroch"},
    {artifact = "bracers_moroch"},
    {artifact = "gauntlets_moroch"},
    {artifact = "armour_moroch"},
    {artifact = "belt_moroch"},
    {artifact = "legs_moroch"},
    {artifact = "boots_moroch"},
    {artifact = "shield_moroch"},

    {artifact = "helmet_shadow"},
    {artifact = "cloak_shadow"},
    {artifact = "shoulder_shadow"},
    {artifact = "bracers_leather"},
    {artifact = "gauntlets_shadow"},
    {artifact = "armour_shadow"},
    {artifact = "belt_shadow"},
    {artifact = "legs_shadow"},
    {artifact = "boots_shadow"},
    {artifact = "shield_shadow"},

    {artifact = "pendant_agrion"},
    {artifact = "pendant_agrion_priest"},

    {artifact = "shoulders_wizard"},

    {artifact = "ring_mystique"},
    {artifact = "ring_agrion"},
    {artifact = "ring_priest"},
    {artifact = "ring_combat"},
    {artifact = "ring_strife"},

    {artifact = "shield_demonic"},
    {artifact = "helm_raas"},

    -- dragon silencer
    {artifact = "cleave_dragon"},
    {artifact = "impact_dragon"},
    {artifact = "pierce_dragon"},
    {artifact = "slash_dragon"},

    -- of the elven hunters
    {artifact = "crossbow_rare"},
    {artifact = "bow_rare"},
    {artifact = "sling_rare"}

}

-- we need at least one match, if more attributes are in list, all must match
function is_in_list(obj)
    local found = 0
    for index, data in white_list do
        if data.arch ~= nil then
            if data.arch ~= obj.arch then
                break;
            else
                found = 1
            end
        end

        if data.name ~= nil then
            if data.name ~= obj.name then
                found = 0
                break
            else
                found = 1
            end
        end

        if data.title ~= nil then
            if data.title ~= obj.title then
                found = 0
                break
            else
                found = 1
            end
        end
    end
    return found
end

require("interface_builder")
ib = InterfaceBuilder()

require("quest_builder")
qb = QuestBuilder()

quests =
{
    {name = "Lost Booze", type = game.QUEST_ITEM} -- we change this to level 2 requirement?
}

quest_items =
{
    {questnr=1, amount=1, type = "quest_object", icon = "booze.101", name = "Boozie"}
}

-- descriptions
function quest_description(questnr)
    if questnr == 1 then
        ib:SetDesc("Bring meh boozie from meh 'ouse fer meh. Meh 'ouse is aroun' on the east part o' town.", 0, 4, 0, 0)
    end
end

-- quest rewards
function quest_reward(questnr)
    if questnr==1 then
        ib:AddMsg("Meh boozie! Teres meh boozun... Tankee much. ... 'Ere, ave yer coin.")
        ib:SetCoins(4, 0, 0, 0)
        player:AddMoneyEx(0, 4, 0, 0)
    end
end

require("/scripts/npc_quest.lua")
addQuests()
questnr = qb:Build(player)

function topicGreetings()
    ib:SetTitle("Cheers")
    if questnr == 0 then
        local obj = player:FindMarkedObject()
            ib:SetMsg("Yeh ave yerself uh day o goodun!\n\n")
            ib:AddMsg("|**Carthson burps.**|\n\n")
        if obj == nil then
            ib:AddMsg("Yeh ave ego?")
        else
            if obj.egomode == 0 then
                ib:AddMsg("Giver 'ere! Wha? No, no ego.")
            elseif obj.egomode == game.EGOITEM_MODE_FUN then
                ib:AddMsg("Giver 'ere! Wha? Yer troll? Do sis alone.")
            elseif obj.egomode == game.EGOITEM_MODE_UNBOUND or obj.egomode == game.EGOITEM_MODE_PLAYER then
                ib:AddMsg("Giver 'ere! Yeh, yeh, lets' 'see.\n\n")
                ib:AddMsg("|**Carthson graps a piece of paper out of his pouch.**|\n\n")
                ib:AddMsg("Hm? Sis? No, sis is other.\n\n")
                ib:AddMsg("|**Carthson burps.**|\n\n")
                ib:AddMsg("Or sis? No, not sis.\n\n")
                ib:AddMsg("|**Carthson is so drunken, he can barley read it.**|\n\n")

                if is_in_list(obj) then
                    ib:AddMsg("Yes. sis is in list. Yer want me remove sis ego?")
                    ib:AddLink("Yes, remove ego.", "remove ego")
                else
                ib:AddMsg("No, no. Sis s not on list.")
                end
            else
                ib:AddMsg("Giver 'ere! Wha? No, no. Tu stron' magic.")
            end
        end
        return
    end
    ib:SetMsg("|^Quest^|\n\n\n")
    ib:SetLHSButton("Quest")
    if questnr==1 then
        local qstat = qb:GetStatus(questnr)
        if qstat == game.QSTAT_NO then
            ib:AddMsg("'Lo der chap. Yer look like uh nice feller, so take yeh a set an' 'ave a bet o meh boozish... Jus' uh sec... whas tis? Someun tooked meh boozie! Why dat varmet, I swears, wen I git em--ah, oh. I mustuv lef meh boozun a 'ome in meh booze ches'. Would yeh be uh nice feller an' fetch meh boozit fo' some coin? ")
            ib:AddLink("Start quest "..quests[questnr].name, "accept quest")
        else
            ib:AddMsg("Yeh found meh boozie yet? I been awaitin 'ere fo' it.")
            ib:AddLink("Finish quest "..quests[questnr].name, "finish quest")
        end
    end
end

function topicRemoveEgo()
    if questnr == 0 then
        local obj = player:FindMarkedObject()
        if obj ~= nil then
            if obj.egomode == game.EGOITEM_MODE_UNBOUND or obj.egomode == game.EGOITEM_MODE_PLAYER then
                if is_in_list(obj) then
                    ib:SetTitle("Remove Ego")
                    ib:AddMsg("|**Carthson graps your item and focus it.**|\n\n")
                    ib:AddMsg("bssupsm\n\n")
                    ib:AddMsg("|**Carthson burps.**|\n\n")
                    ib:AddMsg("bssupsmnego\n\n")
                    ib:AddMsg("|**Carthson burps.**|\n\n")
                    ib:AddMsg("Da, yer have it back.\n\n")

                    if obj.egomode == game.EGOITEM_MODE_UNBOUND then
                        player:ChangeEgomode(obj, 0)
                    elseif obj.egomode == game.EGOITEM_MODE_PLAYER then
                        player:ChangeEgomode(obj, game.EGOITEM_MODE_FUN)
                        ib:AddMsg("Remove yer name alone.")
                    end
                    return
                end
            end
        end
    end
    topicGreetings()
end
-- this was the original answer when player lied
-- ib:AddMsg("Meh Boozie? Yous gots meh boozie? Giver 'ere! Wha? No, you don' gots meh boozie... comere when yeh gots it.\n")

-- this was the original answer when player finished the quest
-- ib:SetMsg("Yeh ave yerself uh day o goodun!")

require("topic_list")
tl = TopicList()
tl:SetDefault(topicGreetings)
tl:AddTopics("remove ego", topicRemoveEgo)
tl = questAddTopics(tl)
ib:ShowSENTInce(game.GUI_NPC_MODE_NPC, tl:CheckMessage(event, true))