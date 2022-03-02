-------------------------------------------------------------------------------
-- /lua/player/quest.lua | Special event
-- Triggered when a player finishes a quest.
-------------------------------------------------------------------------------
---------------------------------------
-- These are the event members useful to this script.
---------------------------------------
local player = event.me -- the player who finoshed a quest
local quest = event.activator -- the quest trigger

---------------------------------------
-- Below here the event is announced to the world, so respect privacy.
---------------------------------------
if player:GetPrivacy() == true then
    return
end

---------------------------------------
-- Announce on the PA channel.
---------------------------------------
local message = "quest "..quest:GetName()
local t = quest.last_eat + 1 -- total repeats allowed
if t >= 2 then
    local l = quest.food + 1 -- repeats left
    message = "repeatable "..message.." for the "..tostring(t - l)
    local n = math.fmod(t - l, 100) -- nth repeat, modulated to 0-99
    if n <= 3 or
        n >= 21 then
        n = math.fmod(t - l, 10) -- nth repeat, modulated to 0-9
        if n == 3 then
            message = message.."rd"
        elseif n == 2 then
            message = message.."nd"
        elseif n == 1 then
            message = message.."st"
        else
            message = message.."th"
        end
    else
        message = message.."th"
    end
    if l == 0 then
        message = message.." and final"
    end
    message = message.." time"
end
player:ChannelMsg("PA", "finished the "..message.."!", game.CHANNEL_MODE_EMOTE)
