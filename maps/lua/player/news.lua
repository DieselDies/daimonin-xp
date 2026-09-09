-- maps/lua/player/news.lua
-- Designed & Coded by Daimonin Dev Team (with Gemini AI pair-programming)

-- Executed via /news
-- Admins (SA) can use: /news add <Title> ; <Text>, /news del <Index>, /news clear

local player = event.me
local msg = event.message or "" -- should be guaranteed not NULL

-- 1. Connect to global DataStore
local ds = DataStore("news")
local news_data = ds:Get("entries")

-- Initialize empty array if no news exist
if not news_data then
    news_data = {}
end

-- Helper: Save DataStore
local function save_news()
    ds:Set("entries", news_data)
end

-- Helper: Split command and arguments (Lua 5.0 compatible)
local function get_command_args(str)
    if not str or str == "" then return "", "" end
    local _, _, cmd, rest = string.find(str, "^%s*(%S+)%s*(.*)$")
    if cmd then
        return string.lower(cmd), rest
    end
    return "", ""
end

local cmd, rest = get_command_args(msg)

--------------------------------------------------------------------------------
-- ADMIN ACTIONS (add, del, clear)
--------------------------------------------------------------------------------

if cmd == "add" then
    -- Format: /news add <Title> ; <Text>
    -- Splits at the first ';' character (spaces around ';' are automatically trimmed)
    local _, _, title, text = string.find(rest, "^%s*(.-)%s*;%s*(.-)%s*$")

    if not title or title == "" then
        title = rest
        text = nil
    end

    if not title or title == "" then
        player:Write("Syntax error! Usage: /news add <Title> [; <Text>]", game.COLOR_RED)
        return
    end

    local new_entry = {
        id = os.time(),
        date = os.date("%Y-%m-%d"),
        author = player.name,
        title = title,
        text = text
    }

    -- Insert at the top (newest first)
    table.insert(news_data, 1, new_entry)

    -- FIFO Ringbuffer: Keep maximum 10 news entries (Lua 5.0 compatible)
    while table.getn(news_data) > 10 do
        table.remove(news_data, table.getn(news_data)) -- Removes last element
    end

    save_news()
    player:Write("News entry successfully added!", game.COLOR_GREEN)
    return

elseif cmd == "del" then
    -- Format: /news del <Index>
    local table_entries = table.getn(news_data)

    if table_entries == 0 then
        player:Write("There are no news entries to delete.", game.COLOR_RED)
        return
    end

    local target_index = tonumber(rest)

    if not target_index or target_index < 1 or target_index > table_entries then
        player:Write(string.format("Usage: /news del <1-%d>", table_entries), game.COLOR_RED)
        return
    end

    table.remove(news_data, target_index)
    save_news()
    player:Write("News entry removed.", game.COLOR_GREEN)
    return

elseif cmd == "clear" then
    -- Format: /news clear
    if table.getn(news_data) == 0 then
        player:Write("There are no news entries to clear.", game.COLOR_RED)
        return
    end

    news_data = {}
    save_news()
    player:Write("All news entries have been cleared.", game.COLOR_GREEN)
    return
end

--------------------------------------------------------------------------------
-- READ / DISPLAY NEWS (Standard action for players)
--------------------------------------------------------------------------------

player:Write("================ [ REALM NEWS ] ================", game.COLOR_NAVY)

if table.getn(news_data) == 0 then
    player:Write("There are currently no active realm news.", game.COLOR_WHITE)
else
    for i, entry in ipairs(news_data) do
        -- Format: [1] 2026-09-09 - Title (by Author)
        player:Write(string.format("[%d] %s - %s (by %s)", i, entry.date, entry.title, entry.author), game.COLOR_YELLOW)
        if entry.text and entry.text ~= "" then
            player:Write("    " .. entry.text, game.COLOR_WHITE)
        end
    end
end

player:Write("=============================================", game.COLOR_NAVY)
