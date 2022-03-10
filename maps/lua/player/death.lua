-------------------------------------------------------------------------------
-- /lua/player/death.lua | Special event
-- Triggered when a player is killed.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player who was killed
local killer = event.activator -- the killer
local killer_owner = event.other -- the killer owner
local headline = event.options -- headline of the death (how it happened, not who did it)
local detail = event.message -- details of the death (how it happened, not who did it)
local waspvp = event.parameter1 --  a PvP kill? (1/0, not boolean)
local ldt = event.parameter2 --  tick of player's last death

---------------------------------------
-- Let's get this oot of the way. Player death can be avoided by setting
-- event.returnvalue. Here is an example (not recomended but it illustrates
-- the point).
---------------------------------------
-- if player.name == "Smacky" then
--     event.returnvalue = 1
--     player:ChannelMsg("PA", "evades death! What a hero!", game.CHANNEL_MODE_EMOTE)
--     player.hitpoints = -1; player:Fix() -- prevent infinite death spiral
--     return
-- end

if player_event_interrupts.death[player.name] ~= nil then
    for _, func in pairs(player_event_interrupts.death[player.name]) do
        -- TODO: Using hooks here can potentially complicate the system. If one script
        -- decides the player shall die but the next decides they shall live, who takes priority?
        if func(player, killer, killer_owner, headline, detail, waspvp, ldt) then
            event.returnvalue = 1
            return
        end
    end
end

---------------------------------------
-- This script can be immensely powerful. There are many, many possibilities.
-- One important function though is to message those concerned about the
-- death. First we create a message.
---------------------------------------
local message = headline.." ("..detail
if killer ~= nil then
    if killer_owner ~= nil then
        message = message.." ~"..killer_owner:GetName().."'s~"
    end
    message = message.." ~"..killer:GetName().. "~"
end
message = message..")!"

---------------------------------------
-- Message the player who died. Usually it's obvious what happened, but this
-- prevents any WTF moments.
---------------------------------------
player:Write("~You~ "..message, game.NDI_COLR_PURPLE + game.NDI_FLAG_VIM)

---------------------------------------
-- Message the plsyer's group (everyone but him).
---------------------------------------
player:Write(player:GetName().." "..message, game.NDI_FLAG_GSAY)

---------------------------------------
-- Some players like to 'suicide' rapidly and repeatedly to spam the channel.
-- Each time a player dies his last_death_tick is updated. This script reads
-- that value. If he dies too quickly to seem likely, just stop now. Not 100%
-- accurate but it's good enough for quietly preventing spam.
---------------------------------------
local _, secs = game:ServerTickDiff(ldt)
if secs <= 90 then
    return
end

---------------------------------------
-- Below here the event is announced to the world, so respect privacy. Note
-- that we only care about the privacy of the player who was killed, not the
-- killer (ie, PvP).
---------------------------------------
if player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Announce on the PA channel. While a normal death (PvM or PvE) is announced
-- 'from' the player, as a bit of fun a PvP death is announced as an emote
-- 'from' the killer.
---------------------------------------
if waspvp == 0 then
    player:ChannelMsg("PA", message, game.CHANNEL_MODE_EMOTE)
else
    local announcer = killer
    local cause = detail
    if killer_owner then
        announcer = killer_owner
        cause = cause.." "..killer:GetName()
    end
    announcer:ChannelMsg("PA", "killed "..player:GetName().." ("..cause..")!", game.CHANNEL_MODE_EMOTE)
end
