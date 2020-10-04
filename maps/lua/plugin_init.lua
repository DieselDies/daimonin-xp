-------------------------------------------------------------------------------
-- This script loads and executes when the plugin is loaded, it is meant to
-- load libraries, extend system libraries and other fancy things.
--
-- Please use local variables for anything done in here...
--
-- Also note that this script is _only_ loaded at server startup.
-------------------------------------------------------------------------------
---------------------------------------
-- Lua 5.1 renames a few standard library functions. Let's do that here for
-- forward compatibility. If we ever do upgrade the plugin to 5.1+ this must
-- be removed.
---------------------------------------
string.gmatch = string.gfind
package = {}; package.loadlib = loadlib; loadlib = nil
math.fmod = math.mod

-------------------------------------------------------------------------------
-- Disable insecure (IO) functions. If you _really_ need to use any of these,
-- please contact the Daimonin development team.
-------------------------------------------------------------------------------
---------------------------------------
-- Security wrappers.
---------------------------------------
local orig_io_open = io.open
io.exists = function(filename)
    file = orig_io_open(filename, "r")
    if file ~= nil then
        io.close(file)
        return true
    end
    return false
end

function wrap_loadfile()
    local orig_loadfile = loadfile
    return function(filename)
        -- Don't allow null chars in filename
        assert(not string.find(filename, "%z"), "Filename contains null char")

        -- only allow loading of datastore lua files:
        assert(string.find(filename, "\.dsl$"), "Can only load datastore files")

        -- Call the original loadfile
        return orig_loadfile(filename)
    end
end

function wrap_io_open()
    local orig_io_open = io.open
    return function(filename, mode)
        -- Don't allow null chars in filename
        assert(not string.find(filename, "%z"), "Filename contains null char")

        -- only allow loading of datastore lua files:
        assert(string.find(filename, "\.dsl$"), "Can only open datastore files")

        -- Call the original loadfile
        return orig_io_open(filename, mode)
    end
end

function wrap_os_remove()
    local orig_os_remove = os.remove
    return function(filename)
        -- Don't allow null chars in filename
        assert(not string.find(filename, "%z"), "Filename contains null char")

        -- only allow deletion of datastore lua files:
        assert(string.find(filename, "\.dsl$"), "Can only delete datastore files")

        -- Call the original loadfile
        return orig_os_remove(filename)
    end
end

---------------------------------------
-- Potentially dangerous functions in the base lib.
---------------------------------------
dofile = nil
package.loadlib = nil
loadfile = wrap_loadfile()
-- require = nil -- require is wrapped by the plugin code
-- Potentially dangerous functions in the IO lib:
io.open = wrap_io_open()
io.lines = nil
io.input = nil
io.output = nil
-- Many functions in the OS library are dangerous:
os.execute = nil
os.remove = wrap_os_remove()
os.rename = nil
os.exit = nil
os.setlocale = nil
-- The debug library can be used to get around the wrappers
debug = {
    -- processevent() returns a table which is the event table but usefully
    -- stringified and numerically indexed. This makes it ideal for printing
    -- out via a run through with ipairs(). A second return is either a
    -- GameObject if such was found in the event table, or nil. NOTE: I say
    -- event table but it is not a standard table and can be difficult to work
    -- with. The calling function must pass event as arg #1 and should
    -- encapsulate this call in pcall().
    ["processevent"] = function(E)
        local ev = {
            [1] = { ["key"] = "me0" },
            [2] = { ["key"] = "activator0" },
            [3] = { ["key"] = "other0" },
            [4] = { ["key"] = "message0" },
            [5] = { ["key"] = "options0" },
            [6] = { ["key"] = "parameter4" },
            [7] = { ["key"] = "returnvalue0" } }
        local reporter = nil
        for i, v in ipairs(ev) do 
            local c1, c2 = string.match(v["key"], "(%l+)(%d+)")
            local max = tonumber(c2)
            local n = 0
            repeat
                local val
                if max == 0 then
                    val = E[c1]
                elseif n < max then
                    n = n + 1
                    val = E[c1..n]
                end
                local typ = type(val)
                if typ == "string" then
                    val = string.format("%q", val)
                elseif typ == "GameObject" or
                    typ == "Map" then
                    if game:IsValid(val) == false then
                        val = "invalid"
                    elseif typ == "GameObject" then
                        reporter = val
                    end
                end
                if n == 0 then
                    v["key"] = c1
                    v["val"] = tostring(val)
                else
                    if n == max then
                        v["key"] = c1.."s"
                    end
                    if n >= 2 then
                        v["val"] = v["val"]..", "..tostring(val)
                    else
                        v["val"] = tostring(val)
                    end
                end
                v["typ"] = typ
            until n == max
        end
        return ev, reporter
    end,
    ["traceback"] = debug.traceback }

-- Not convinced this is actually useful. I mean, why would anyone want to?
--
-- Smacky 20190223
-- -------------------------------------------------------------------------------
-- -- Stubs useful for testing lua scripts outside of Daimonin.
-- -------------------------------------------------------------------------------
-- if game == nil then
--     local orig_print = print
--     game = {}
--     function game:Log(lev, ...)
--         orig_print(unpack(arg))
--     end
-- end

-------------------
-- Extend type() to recognize addon tables.
--
-- These are tables which encapsulate addon data and provide methods for the
-- manipulation of that data. Addon tables have a metatable with a
-- __metatable metamethod which is a function returning 3 strings: "addon";
-- "<secondary>"; "<tertiary>". -- type(v) returns these three strings or just
-- one string as normal for other types.
-- 
-- So the three strings act as a 'fingerprint' for an addon: "addon" identifies
-- this as a special addon table and guarantees that there are two more
-- strings;  "<secondary>" identifies the subtype addon and may be "module" or
-- "utility"; "<tertiary>" identifies the subsubtype addon and depends on what
-- <secondary> was -- by convention utilities have a two-letter identifier and
-- modules have a three or more-letter identifier. All strings are lower case
-- letters only.
-------------------
function wrap_type()
    local orig_type = type
    return function(v)
        local t = orig_type(v)
        if t ~= "table" then
            return t
        end
        local mt = getmetatable(v)
        if type(mt) ~= "function" then
            return t
        end
        local a, b, c = mt()
        if a ~= "addon" or
            type(b) ~= "string" or
            type(c) ~= "string" then
            return t
        end
        return a, b, c
    end
end
type = wrap_type()

---------------------------------------
-- Magic errorhandler, sends script errors to MWs/MMs/SAs (either globally via
-- the MW channel or individually to any such gmasters directly involved in the
-- script's running, depending on the availabilitt of the channel or method).
---------------------------------------
function _error(prefix)
    -------------------
    -- Prefix. The error prefix tends to contain '`' chars which are
    -- interpreted by Dai as 'toggle underline'. We don't want this so change
    -- them to '''.
    -------------------
    prefix = string.gsub(prefix, "`", "'")
    local message = prefix .. "\n"

    -------------------
    -- Affix all the event data. Also this is a convenient time to ascertain
    -- our reporter. It does not matter who or what it is, any GameObject will
    -- do.
    -------------------
    local ok, special, reporter = pcall(debug.processevent, event)
    if ok == false then
        message = message..special.."\n"
    else
        for _, v in ipairs(special) do
            message = message..v["key"].." = "..v["val"].." ("..v["typ"]..")\n"
        end
    end

    -------------------
    -- Finally suffix with a traceback.
    -------------------
    message = message .. debug.traceback()

    -------------------
    -- Where reporter is nil or messaging the MW channel fails, just return the
    -- entire message. The server logs this in the tech logs.
    -------------------
    if reporter == nil or
        not reporter:ChannelMsg("MW", message, game.CHANNEL_MODE_SYSTEM) then
        return message
    -------------------
    -- Otherwise return the prefix (which is the basic error) and a quick note
    -- as the detail is already logged in the chat logs. The server logs this
    -- in the tech logs.
    -------------------
    else
        return prefix .. "\n(See chat logs for details.)"
    end
end

-- Shutdown hook called when server unloads the plugin
function _shutdown()
    _data_store.save(true)
end

-- Redirect print() to game:Log()
function print(...)
    local text = ""
    if arg.n >= 1 then
        text = tostring(arg[1])
        for i=2,arg.n do
            text = text .. "\t" .. tostring(arg[i])
        end
    end
    game:Log(game.LOG_INFO, text)
end


--
-- A couple of extensions to the string library
--

function string.capitalize(s, b_keep)
    local t
    if type(s) == "table" then
        t = s
    else
        t = { [1] = s }
    end
    for i, v in ipairs(t) do
        if type(v) == "string" then
            local leading, first, rest = string.match(v, "^(%s*)(%a?)(.*)")
            if first and first ~= "" then
                first = string.upper(first)
            end
            if rest and rest ~= "" and not b_keep then
                rest = string.lower(rest)
            end
            t[i] = leading .. first .. rest
        end
    end
    return table.concat(t, " ")
end

-- string.split() function
function string.split(s, sep)
    if s == nil then return nil end
    if sep == nil or sep == "" then
        sep = "%s"
    end
    local t={}, n
    for n in string.gfind(s, "[^" .. sep .. "]+") do
        table.insert(t, n)
    end
    return t
end

---------
-- string.camelcase outputs a camelcase conversion of s with all
-- non-alphanumeric characters removed.
---------
function string.camelcase(s)
    local out = string.lower(s)
    out = string.gsub(out, "'s", "s")
    out = string.gsub("_"..out, "(%W+)(%l?)", function(x, l) return string.upper(l) end)
    return out
end

---------
-- string.match is a useful addition the the Lua 5.1 library so emulate it.
---------
if not string.match then
    function string.match(s, pattern, init)
        local t = { string.find(s, pattern, init) }
        if t[1] ~= nil then
            if t[3] == nil then
                return s
            else
                table.remove(t, 1)
                table.remove(t, 1)
                return unpack(t)
            end
        end
        return nil
    end
end

---------
-- math.within([int, ]e[, min[, max]])
--
-- int is optional boolean (defaults to true). e is number. min is optional
-- number or nil. max is optional number or nil.
--
-- If min is number and e <= min, return min. Otherwise if max number and e >=
-- max, return max. Otherwise return e.
--
-- But also, if int is true (or unspecified) any fractional part of the return
-- is removed.
---------
function math.within(int, e, min, max)
    if type(int) == "number" then
        max = min
        min = e
        e = int
        int = true
    end
    if type(min) == "number" and
        e <= min then
        e = min
    elseif type(max) == "number" and
        e >= max then
        e = max
    end
    if int then
        if e < 0 then
            e = math.ceil(e)
        else
            e = math.floor(e)
        end
    end
    return e
end

---------
-- Useful equivalents to the C fixed width integer constants [U]INT#_[MIN|MAX]
--
-- Note the 64 bit values aren't actually 64 bits! This is an artefact of Lua;
-- it's not really 64 bit safe. On most systems a lua_Number is stored in a
-- (C) double which only has 52/53 bytes available for integers (this might
-- change up or down if you compile the server for specific rare systems --
-- edit these values accordingly). Lua 5.3 apparently allows real 64 bit
-- values.
--
-- All that said, 2^52 or so is a bloody huge number, probably already more
-- than ample for Dai purposes.
---------
math.u8max = 2 ^ 8 - 1
math.u16max = 2 ^ 16 - 1
math.u32max = 2 ^ 32 - 1
math.u64max = 2 ^ 53 - 1
math.s8min = 2 ^ 7 - 1
math.s8max = -(2 ^ 7)
math.s16min = 2 ^ 15 - 1
math.s16max = -(2 ^ 15)
math.s32min = 2 ^ 31 - 1
math.s32max = -(2 ^ 31)
math.s64min = 2 ^ 52 - 1
math.s64max = -(2 ^ 52)

-- Very useful and elegant iterator functions for for loops
-- for obj in obj_inventory(object) loops through the inventory of object
function obj_inventory(obj)
    local iterator = function(_, last)
        return last.below
    end
    return iterator, nil, { below = obj.inventory }
end

-- for obj in map_objects(map, x, y) loops through all the objects on square
function map_objects(map, x, y)
    local iterator = function(_, last)
        return last.below
    end
    return iterator, nil, { below = map:GetFirstObjectOnSquare(x, y) }
end

-- for obj in multipart(object) loops through all the parts of object starting at head
function multipart(obj)
    local iterator = function(_, last)
        return last.more
    end
    if obj.head then
        return iterator, nil, { more = obj.head }
    else
        return iterator, nil, { more = obj }
    end
end

-- for obj in environment(object) loops through the environments of object
function environment(obj)
    local iterator = function(_, last)
        return last.environment
    end
    return iterator, nil, { enviroment = obj.environment }
end

-------------------
-- absolute_path() returns the absolute path of suffix based on prefix.
-- Becuase the map readying methods only work on absolute paths, but these are
-- shunned in all other circumstances (ie, exit paths).
-------------------
function absolute_path(prefix, suffix)
    ---------
    -- If suffix is already absolute, nothing to do. Return it unaltered.
    ---------
    if string.sub(suffix, 1, 1) == "/" then
        return suffix
    end

    local len = string.len(prefix)

    ---------
    -- Find the last / in prefix. This separates the filename from the dirs.
    ---------
    for i = 1, len do
        if string.sub(prefix, i, i) == "/" then
            len = i
        end
    end

    ---------
    -- Truncate prefix.
    ---------
    prefix = string.sub(prefix, 1, len)

    ---------
    -- Concatenate prefix and suffix to get the absolute path. Return this.
    ---------
    return prefix .. suffix
end

-------------------
-- Tables of gender-specific nouns and pronouns.
--
-- Use eg, "blah " .. gender_possessive[obj:GetGender()] .. " item." for "blah
-- his item."
--
-- Note that the possessive is in the sense of, eg, "that is her item" rather
-- than "that item is hers". I think this form will prove the more useful.
-------------------
gender_noun = {
    [game.NEUTER] = "neuter",
    [game.MALE] = "male",
    [game.FEMALE] = "female",
    [game.HERMAPHRODITE] = "hermaphrodite" }
gender_objective = {
    [game.NEUTER] = "it",    
    [game.MALE] = "he",  
    [game.FEMALE] = "she",
    [game.HERMAPHRODITE] = "they" }
gender_subjective = {
    [game.NEUTER] = "it",    
    [game.MALE] = "him", 
    [game.FEMALE] = "her",
    [game.HERMAPHRODITE] = "them" }
gender_possessive = {
    [game.NEUTER] = "its",   
    [game.MALE] = "his", 
    [game.FEMALE] = "her",
    [game.HERMAPHRODITE] = "their" }

-------------------
-- Means data_store is globally known to all scripts; does not need to be
-- explicitly required.
-------------------
require("data_store")

-------------------
-- If ../maps/lua/locality/init.lua exists, require it. This file is only
-- available with the official maps. It sets up the Locality structure (for
-- rumours, etc). If it does not exist, provide some stubs so everything still
-- works.
-------------------
--if io.exists("../maps/lua/locality/init.lua") then
--    require("locality/init")
--else
    Locality = {}
    function Locality.SpreadRumour()
        return "|[THIS SPACE INTENTIONALLY LEFT BLANK]|"
    end
--end
