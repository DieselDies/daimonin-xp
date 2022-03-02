-------------------------------------------------------------------------------
-- /lua/player/login.lua | Special event
-- Triggered when a player enters the game.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player who logged in
local born = event.parameter1 -- new player? (1/0, not boolean)

---------------------------------------
-- Below here the event is announced to the world, so respect privacy.
---------------------------------------
if player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Announce on the PA channel.
---------------------------------------
if born == 0 then
    player:ChannelMsg("PA", "entered the game!", game.CHANNEL_MODE_EMOTE)
else
    player:ChannelMsg("PA", "entered the game for the first time!", game.CHANNEL_MODE_EMOTE)
end
