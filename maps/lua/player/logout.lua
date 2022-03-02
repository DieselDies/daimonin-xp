-------------------------------------------------------------------------------
-- /lua/player/logout.lua | Special event
-- Triggered when a player leaves the game.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player who logged out
local kicked = event.parameter1 -- thrown out for bad behaviour? (1/0, not boolean)

---------------------------------------
-- TODO: this would be a nice place to unload the datastore, but
-- it might still be referenced by some script, so we can't do that.

-- Grommit 11-May-2008: wrap with validity check. It's possible for a script
-- to lose the player (believe me, I've done it!), and for this to be called
-- with a nil activator. The server then goes into an infinite loop.
---------------------------------------
if game:IsValid(player) then
    if player.experience == 0 then
        -- Don't save data for unused characters.
        -- Also, we _must_ delete the data from memory, since the character
        -- name will be reused. We just hope no script is still referencing it.
        _data_store.forget_player(player.name)
    else
        -- For safety we save real player's datastore when they
        -- log out. It would be nice to be able to free it here too.
        -- Maybe we can move it over to a weak table?
        _data_store.save_player(player.name, true)
    end
end

---------------------------------------
-- Below here the event is announced to the world, so respect privacy, unless
-- the player was kicked.
---------------------------------------
if kicked == 1 or
    player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Announce on the PA channel.
---------------------------------------
if kicked == 0 then
    player:ChannelMsg("PA", "left the game!", game.CHANNEL_MODE_EMOTE)
else
    player:ChannelMsg("PA", "was kicked out of the game!", game.CHANNEL_MODE_EMOTE)
end
