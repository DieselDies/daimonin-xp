-------------------------------------------------------------------------------
-- /lua/player/logout.lua | Special event
-- Triggered when a player leaves the game.
-------------------------------------------------------------------------------
local player = event.me         -- the player object (or zombie dead_object)
local kicked = event.parameter1 -- 1 if kicked, 0 otherwise

-- Robust check: Only proceed if the object is still a valid player.
-- This filters out 'zombies' (double logins/disconnects) which are renamed
-- to 'noname' and changed to TYPE_DEADOBJECT in player_free().
if player and player.type == game.TYPE_PLAYER then
    -- Manage Datastore
    if player.experience == 0 then
        -- New/unused character: wipe temporary data from memory
        _data_store.forget_player(player.name)
    else
        -- Active player: ensure data is persisted on logout
        _data_store.save_player(player.name, true)
    end

    if kicked == 1 then
        -- Kicked players always get an announcement
        player:ChannelMsg("PA", "was kicked out of the game!", game.CHANNEL_MODE_EMOTE)
    else
        -- Regular logout: respect the player's privacy settings
        if not player:GetPrivacy() then
            player:ChannelMsg("PA", "left the game!", game.CHANNEL_MODE_EMOTE)
        end
    end
-- else
-- Logged as llevDebug in player.c player_free() "FREE_PLAYER(name) -> ST_DEAD"
-- We silently ignore these to avoid Lua errors with GetPrivacy or ChannelMsg.
end
