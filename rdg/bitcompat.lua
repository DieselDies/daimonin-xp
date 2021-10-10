--------------------------------------------------
-- This is used to replace the "bit" table which is deprecated in
-- Lua 5.3. It must be a separate file as it is a blatant syntax error
-- in versions prior to 5.3. require() is the only function I could
-- find which doesn't attempt to load code in a conditional statement
-- which is not satisfied. This file can be removed when Love adopts
-- Lua 5.3 or later.
--------------------------------------------------

return {
    band = function(a, b)
        return a & b
    end
}