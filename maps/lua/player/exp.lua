-------------------------------------------------------------------------------
-- /lua/player/exp.lua | Special event
-- Triggered when a player gains/loses exp.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player whose exp changed
local skill = event.activator -- the skill affected
local skillgroup = event.other -- the skillgroup affected

local ds = DataStore("110_list")

-------------------
-- There are 8 possibly relevant integers which the script knows about. This is
-- too many to be passed as event.parameterNm so instead we pass them as a
-- string in event.options.
--
--   exp_bonus:   bonus exp (server, guild or player(exp amulet));
--   lvl_drained: drained levels;
--   exp_skill:   exp gained/lost in skill;
--   lvl_skill:   lvl gained/lost in skill;
--   exp_group:   exp gained/lost in skillgroup;
--   lvl_group:   lvl gained/lost in skillgroup;
--   exp_main:    exp gained/lost in main;
--   lvl_main:    lvl gained/lost in main;
--
-- These are relative values. The absolute current
-- values are held in .experience and .level of skill, skillgroup, and player.
--
-- player.level already has drained levels subtracted.
-------------------
local _, _, exp_bonus, lvl_drained, exp_skill, lvl_skill, exp_group, lvl_group, exp_main, lvl_main = string.find(event.options,
    "(%d+) (%d+) (%-?%d+) (%-?%d+) (%-?%d+) (%-?%d+) (%-?%d+) (%-?%d+)")
exp_bonus = tonumber(exp_bonus)
lvl_drained = tonumber(lvl_drained)
exp_skill = tonumber(exp_skill)
lvl_skill = tonumber(lvl_skill)
exp_group = tonumber(exp_group)
lvl_group = tonumber(lvl_group)
exp_main = tonumber(exp_main)
lvl_main = tonumber(lvl_main)

---------------------------------------
-- Give players some info. Feed the 110_list, announce to PA channel and trigger the "sparkly level up" effect.
---------------------------------------
local message
if skill.last_eat == game.INDIRECT then
    message = "~" .. tostring(math.abs(exp_skill)) .. "~ "
    if exp_bonus > 0 then
        message = message .. "(~" .. tostring(exp_bonus) .. "~ bonus) "
    end
    message = message .. "experience "
else
    message = "~" .. tostring(math.abs(lvl_skill)) .. "~ level"
    if math.abs(lvl_skill) > 1 then
        message = message .. "s "
    else
        message = message .. " "
    end
end
if lvl_skill ~= 0 then
    message = message .. "(and are now level ~" .. tostring(skill.level) .. "~) "
end
if exp_skill > 0 then
    player:Write("You gain " .. message .. "in " .. skill:GetName() .. "!", game.NDI_COLR_ORANGE)
elseif exp_skill < 0 then
    player:Write("You lose " .. message .. "in " .. skill:GetName() .. "!", game.NDI_COLR_PURPLE)
end

local maxlevel_rank = 0

if lvl_skill ~= 0 then
    if lvl_main > 0 then

        -- Keep track of who makes it to 110
        if player.level + lvl_drained == 110 and not ds:Get(player.name) then
            ds:Set(player.name, true)
            local standings = ds:Get("standings")

            if standings == nil then
                standings = {}
            end

            table.insert(standings, player.name)
            maxlevel_rank = table.getn(standings)
            ds:Set("standings", standings)
            DataStore.Save("110_list")
        end

        player:Write("Your main level increases to ~" .. tostring(player.level + lvl_drained) .. "~!", game.NDI_COLR_ORANGE + game.NDI_FLAG_VIM)
        player:AddSparkly("level_up", 2.5)
        player:Sound(player.x, player.y, game.SOUND_LEVEL_UP, game.SOUNDTYPE_NORMAL)
    elseif lvl_main < 0 then
        player:Write("Your main level decreases to ~" .. tostring(player.level + lvl_drained) .. "~!", game.NDI_COLR_PURPLE)

    elseif lvl_skill > 0 then
        player:AddSparkly("level_up", 2.5)
        player:Sound(player.x, player.y, game.SOUND_LEVEL_UP, game.SOUNDTYPE_NORMAL)
    end
end

---------------------------------------
-- Below here the event is announced to the world, so respect privacy.
---------------------------------------
if player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Announce on the PA channel.
---------------------------------------
-- we announce each main level and we announce each skill reaching MAXLEVEL
-- but we don't produce two messages when player reach first time MAXLEVEL
-- the rank system is static to level 110 and "110_list", if we someday increase MAXLEVEL we need to fix this.
if lvl_skill > 0 and skill.level == game.MAXLEVEL then
    -- skill:GetName has integrated colour change to green, we only use green "level", when players reached max
    player:ChannelMsg("PA", "levelled up to ~level " .. game.MAXLEVEL .. "~ in " .. skill:GetName() .. "!", game.CHANNEL_MODE_EMOTE)
elseif lvl_main > 0 then
    player:ChannelMsg("PA", "levelled up to level " .. player.level + lvl_drained .. "!", game.CHANNEL_MODE_EMOTE)
end

if maxlevel_rank > 0 then
    -- this is a very special moment, we make the whole message yellow!
    player:ChannelMsg("PA", "|is the " .. maxlevel_rank .. " player to reach max level!|", game.CHANNEL_MODE_EMOTE)
end