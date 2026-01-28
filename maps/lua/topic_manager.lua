-- /lua/topic_manager.lua
-- Fast lightweight replacement for topic_list.lua.
-- Performance-optimized for static lists and intelligent click-flow.
-- Kamor & Gemini AI (2025/2026)

-- --- WHY TOPICMANAGER? ---
-- The legacy topic_list.lua forced scripters into a rigid corset of "default" handlers
-- (rumors, background, services, etc.) that players rarely used but which slowed down
-- every single message dispatch.

-- DESIGN PHILOSOPHY 2026:
-- 1. FREEDOM: No more forced standards. The scripter decides what an NPC says,
--    not a "hardcoded ego-dev" standard. We don't need NPCs that spam "I have no services"
--    by default. If a scripter wants rumors, they add them. If not, the code stays clean.
-- 2. EFFICIENCY: Every keyword defined but never used by a player is dead weight.
--    TopicManager focuses on the "Click-Flow" – using links and buttons to guide players.
-- 3. MINIMALISM: We only respect the hardcoded client default 'hello' (T-key)
--    and catch empty strings, sending both directly to your registered default handler.
--    Everything else is routed through your 'topicList' patterns. If no match is found,
--    it also falls back to your default handler for a seamless player experience.

-- CONCLUSION:
-- This core is lean, fast, and stays out of your way. It allows you to focus on
-- your creative ideas instead of filling out a "standardized form" for every NPC.

-- USAGE:
-- local tm = TopicManager(topicDefault, optionalTopicList)
-- tm:Dispatch(event)

TopicManager = {}

-- Constructor: Allows TopicManager(default, list) syntax
setmetatable(TopicManager, {
    __call = function(...)
        -- build an instanced table
        -- print("Table called!", ...) -- our lua version is to old for this syntax, we need to use:
        -- print("Table called!", unpack(arg))
        local t = {}
        setmetatable(t, {__index = TopicManager})

        table.remove(arg, 1) -- arg index 1 is the table itself, we don't want send to our function
        t:New(unpack(arg)) -- unpack(arg) distributes the arguments to New(topicDefault, topicList)
        return t
    end
})

-- Initialize the manager
function TopicManager:New(topicDefault, topicList)
    if type(topicDefault) ~= "function" then
        error("TopicManager:New: First argument must be a function.")
    end
    self.default = topicDefault

    -- if defined, use extern static topicList, other case create an intern empty list to work with
    if type(topicList) == "table" then
        self.list = topicList
    else
        self.list = {}
    end
end

-- Dynamically add a new topic pattern
function TopicManager:AddTopic(pattern, handler)
    if (type(pattern) ~= "string" and type(pattern) ~= "table") or type(handler) ~= "function" then
        error("TopicManager:AddTopic: First argument must be string or table, Second argument must be function.")
    end
    table.insert(self.list, { pattern, handler })
end

-- Internal helper: Handles pattern matching and captures
local function _match_and_handle(msg, pattern, handler)
    -- our lua version doesn't support newer Variadic return values like
    -- local start, finish, capture1, capture2, ... = string.find(message, pattern)
    -- so we put string.find results in a table
    -- Enforce strict start-to-finish matching with optional surrounding whitespace
    local results = { string.find(msg, "^%s*" .. pattern .. "%s*$") }
    if results[1] ~= nil then
        -- Remove start and finish indices, leaving only regex captures
        table.remove(results, 1)
        table.remove(results, 1)

        handler(unpack(results)) -- call handler
        return true
    end

    return false
end

-- Routes the 'event.message' to the correct function
function TopicManager:Dispatch(ev)
    if ev == nil then
        ev = event
    end
    local message = ev.message -- message is lowercased and guaranteed not nil

    -- Fast-path for common UI interactions
    if message == "hello" or message == "" then
        self.default()
        return
    end

    -- Iterate through the topic list
    for i, topic_data in ipairs(self.list) do
        local pattern = topic_data[1]
        local handler = topic_data[2]

        if type(handler) == "function" then
            -- Support for table-based multi-patterns
            if type(pattern) == "table" then
                for _, p in ipairs(pattern) do
                    if _match_and_handle(message, p, handler) then
                        return -- match found, handler called, exit
                    end
                end
            -- Support for single string patterns
            elseif type(pattern) == "string" then

                if _match_and_handle(message, pattern, handler) then
                    return -- match found, handler called, exit
                end
            end
        else
            game:Log(game.LOG_DEBUG, "WARNING: TopicManager found a non-function handler for pattern: " .. tostring(pattern))
        end
    end

    self.default() -- fallback call : empty list or no match
    return
end
