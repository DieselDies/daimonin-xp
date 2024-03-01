-------------------------------------------------------------------------------
-- flame_geyser.lua
--
-- Causes a so-called flame geyser to erupt, damaging any sucker who is caught
-- in it.
-------------------------------------------------------------------------------
local me = event.me

---------------------------------------
-- Do nothing 2/3 of the time.
-- FIXME: Inefficient but requires a change to timers.
---------------------------------------
if math.random() >= 0.66 then
    return
end

---------------------------------------
-- Make the geyser explode.
-- A flame appears on the central square (the geyser itself) and randomly
-- 'spurts' out 0, 1, or 2 squares in each of the eiight directions. Any player
-- caught in a spurt is 'burned' for an amount of damage proportional to his
-- current hp (also taking into account his fire resistance).
-- (Currently) A player cannot be killed properly by a script, so the burn
-- damage will never reduce a player to <1 hp.
---------------------------------------
--------------------
-- Try to create a spurt of flame at x, y.
-- Returns nil if not created (ie, there is a wall) or the created object.
--------------------
local function spurt(x, y)
    if me.map:IsWallOnSquare(x, y) then
        return
    end

    local geyser = game:LoadObject("arch arch_misc\nlayer 7\nno_save 1\n" ..
                                   "name spurt of flame\nis_used_up 1\n" ..
                                   "food 4\nanimation firebreath\n" ..
                                   "is_animated 1\nanim_speed 2\n" ..
                                   "speed 1.0\nflying 1\nglow_radius 1\n" ..
                                   "no_pick 1\nend")

    assert(geyser, "Could not create flame geyser object!")
    assert(geyser:SetPosition(me.map, x, y, game.OVERLAY_FIXED) == 0,
           "Could not insert spurt at '" .. me.map.orig_path .. "', " .. x ..
           ", " .. y .. "!")

    return geyser
end

--------------------
-- Causes damage to victim (min to max percent damage of current hp).
--------------------
local function burn(victim, min, max, msg)
    ---------
    -- As we can't kill, if victim's hp is already 1, or his fire resistance is
    -- 100% (=immunity) just return.
    ---------
    if victim.hitpoints == 1 or
       victim.resist_fire >= 100 then
        return
    end

    local damage, resist

    damage = math.ceil(victim.hitpoints * 0.01 *
                       ((math.random(max - min + 1) + min - 1)))
    resist = math.floor(damage * 0.01 * victim.resist_fire)
    damage = math.min(victim.hitpoints - 1, math.max(1, damage - resist))

    victim.hitpoints = victim.hitpoints - damage

    if victim.type == game.TYPE_PLAYER then
        -- FIXME: 8 = game.COLOR_PURPLE, only defined in trunk.
        victim:Write("You are " .. msg .. " for " .. damage .. " (-" ..
                     resist .. ") damage.", 8)
    end
end

--------------------
-- dir.max is the maximum number of directions a geyser can spurt. As this is a
-- fixed clockwise rotation from north, only 0 and 8 are really useful.
-- dir.x and dir.y are the x and y offsets for each direction.
--------------------
local dir = {
    max = nil,
    x = {
        [0] =  0,
        [1] =  0,
        [2] =  1,
        [3] =  1,
        [4] =  1,
        [5] =  0,
        [6] = -1,
        [7] = -1,
        [8] = -1
    },
    y = {
        [0] =  0,
        [1] = -1,
        [2] = -1,
        [3] =  0,
        [4] =  1,
        [5] =  1,
        [6] =  1,
        [7] =  0,
        [8] = -1
    }
}

for pass = 1, 4 do
    if pass == 1 or
       pass == 4 then
        -- FIXME: 16 = game.SOUND_MAGIC_FIRE, only defined in trunk.
        me.map:PlaySound(me.x, me.y, 16, game.SOUNDTYPE_SPELL)
        dir.max = 0
    else
        dir.max = 8
    end

    for d = 0, dir.max do
        if d == 0 or
           (d >= 1 and math.random() >= 0.4) then
            local flamed = spurt(me.x + dir.x[d], me.y + dir.y[d])

            if flamed then
                for obj in map_objects(flamed.map, flamed.x, flamed.y) do
--                    FIXME: GMASTER_MODE_MM is incompatible with branches.
--                    if obj.type == game.TYPE_PLAYER and
--                       obj:GetGmasterMode() ~= game.GMASTER_MODE_MM then
                    ---------
                    -- 10-20% damage if a player is one square away from a
                    -- geyser.
                    ---------
                    if obj.type == game.TYPE_PLAYER or
                       obj.type == game.TYPE_MONSTER then
                        burn(obj, 10, 20, "scorched")
                    end
                end
            end

            if d >= 1 then
                local flamed = spurt(me.x + dir.x[d] * 2, me.y + dir.y[d] * 2)

                if flamed then
                    for obj in map_objects(flamed.map, flamed.x, flamed.y) do
--                        FIXME: GMASTER_MODE_MM is incompatible with branches.
--                        if obj.type == game.TYPE_PLAYER and
--                           obj:GetGmasterMode() ~= game.GMASTER_MODE_MM then
                        ---------
                        -- 2-5% damage if a player is two squares away from a
                        -- geyser.
                        ---------
                        if obj.type == game.TYPE_PLAYER or
                           obj.type == game.TYPE_MONSTER then
                            burn(obj, 2, 5, "singed")
                        end
                    end
                end
            end
        end
    end

    coroutine.yield(0.05 + (0.05 * math.random(3)))

    if not game:IsValid(me) then
        return
    end
end
