-------------------------------------------------------------------------------
-- /lua/player/onedrop.lua | Special event
-- Triggered when a player finds a one/special drop.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player who found the drop
local drop = event.activator -- the drop (real item now in player's inv)

---------------------------------------
-- First we create a message.
---------------------------------------
local message = "found the "
if drop.f_one_drop then
    message = message.."one"
else
    message = message.."special"
end
message = message.." drop ~"..drop:GetName().."~!"

---------------------------------------
-- Message the player. Also play a happy sound.
---------------------------------------
player:Write("~You~ "..message, game.NDI_COLR_NAVY + game.NDI_FLAG_VIM)
player:Sound(game.SOUND_LEVEL_UP, game.SOUNDTYPE_NORMAL, player.x, player.y);

---------------------------------------
-- Below here the event is announced to the world, so respect privacy.
---------------------------------------
if player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Filter out unnamed keys
---------------------------------------
if drop.type == game.TYPE_KEY and drop.name == "key" then
    return
end

---------------------------------------
-- Announce on the PA channel.
---------------------------------------
player:ChannelMsg("PA", message, game.CHANNEL_MODE_EMOTE)
