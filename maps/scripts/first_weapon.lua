-------------------------------------------------------------------------------
-- first_weapon.lua | helper script to give player a first weapon
--
-- Create and auto-equip a weapon for starting players. (see fanrir.lua)
-- Players with an equipped weapon or with exp in melee weapon skills don't get a weapon anymore.
-- There is no need to build in also a level check, including drained levels.
-- Mostly we have perhaps players skipping Fanrir quest and punching some levels,
-- so in this situation Fanrir should still give them their weapons.
-- Other situations like mages skip Fanrir quest and train to 110 without touching weapons,
-- going back to Fanrir, start this quest, would be happen close to never.
-- And if so, why not give them this weapon?
-------------------------------------------------------------------------------
local npc = event.me
local player = event.activator
local ds = DataStore("first_weapon", player)

if not ds:Get("weapon given") then
    ds:Set("weapon given", true)
    ds:WasChanged()

    if not player:GetEquipment(game.EQUIP_WEAPON1) then

        local weaponarch =
        {
            [game:GetSkillNr("slash weapons")] = "shortsword",
            [game:GetSkillNr("impact weapons")] = "mstar_small",
            [game:GetSkillNr("cleave weapons")] = "axe_small",
            [game:GetSkillNr("pierce weapons")] = "dagger_large"
        }

        local weaponname
        for k, v in pairs(weaponarch) do
            local skill = player:FindSkill(k)
            -- If we find one weapon skill with experience, player don't need anymore a first weapon.
            if skill then
                if skill.experience>0 then
                    return
                else
                    weaponname = v
                    -- We continue searching and checking the exp from other weapon skills.
                    -- If we find other skills with zero exp, we take this skill.
                    -- So on multiply learned weapon skills with all 0 exp, script chooses the last entry from loop.
                    -- !With above array definition, lua is looping the array by skill numbers, not by the above order.
                    -- Cleave 5, Impact 6, Pierce 7, Slash 8.
                    -- But normally new players starting Fanrir quest, have only one melee weapon skill.
                end
            end
        end

        if weaponname then
            local weapon = player:CreateObjectInside(weaponname, game.IDENTIFIED)
            assert(weapon, "Could not create weapon!")

            if npc.type == game.TYPE_MONSTER then
                player:Write(npc.name .. " puts a " .. weapon:GetName() ..
                    " in your hands.")
                player:Write(string.capitalize(gender_objective[npc:GetGender()]) ..
                    " says: Here, take this weapon.")
            end
            player:Apply(weapon, game.APPLY_ALWAYS)
        end
    end
end
