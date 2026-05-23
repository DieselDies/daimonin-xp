-- /lua/player_vars.lua
-- Advanced DataStore Wrapper / Namespace Manager
-- Wraps the low-level DataStore API into clean namespaces inside
--  the player's profile directory using unique file prefixes
--  (e.g., data/players/.../vars_scriptid.dsl)
-- Kamor & Gemini AI <2026>

PlayerVars = {}
PlayerVars.__index = PlayerVars

function PlayerVars:New(player, script_id)
    local obj = setmetatable({}, PlayerVars)
    obj.player = player
    obj.script_id = script_id

    -- The engine's DataStore utilizes io.open(filename, "wb") which cannot automatically
    -- create missing subdirectories on OS level. To maintain full cross-platform stability
    -- and avoid complex path-building or core engine overrides, we use a clean 'vars_'
    -- prefix instead of a 'vars/' subfolder.
    obj.ds_name = "vars_" .. string.lower(script_id)
    obj.ds = DataStore(obj.ds_name, player)
    return obj
end

-- Sets a variable key to a specific value. Mark data as dirty for disk save.
function PlayerVars:Set(key, value)
    self.ds:Set(key, value)
end

-- Gets a variable value. If key doesn't exist, returns the default value (or nil).
function PlayerVars:Get(key, default)
    local val = self.ds:Get(key)
    if val == nil then return default end
    return val
end

-- Deletes a variable completely from the player's data table.
function PlayerVars:Delete(key)
    self.ds:Set(key, nil)
end

-- Toggles session-only mode. If set to TRUE, all changes are kept in RAM
-- and are NOT written to the hard drive on logout/server save.
function PlayerVars:SetTemporary(b_is_temp)
    self.ds:SetPersistence(not b_is_temp)
end

-- Dynamic data dump for scripting. Uses the engine's serialization to list
-- all stored keys and values.
function PlayerVars:Dump()
    if type(self.player) == "GameObject" then
        self.player:Write("VARS DUMP: " .. self.script_id)

        local raw_string = DataStore.Serialize(self.ds._data)

        for line in string.gmatch(raw_string, "[^\r\n]+") do
            if not string.find(line, "local t =") and not string.find(line, "return t") then
                -- self.player:Write(" " .. string.trim(line))
                -- Lua 5.0/5.1 trimming via Pattern Matching
                local trimmed_line = string.match(line, "^%s*(.-)%s*$")

                if trimmed_line and trimmed_line ~= "" then
                    self.player:Write("  " .. trimmed_line)
                end
            end
        end
    end
end
