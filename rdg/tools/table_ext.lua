table.getrandom =
function(tab)
    local keys = {}
    for k in pairs(tab) do table.insert(keys, k) end

    if #keys == 0 then
        return nil
    end

    return tab[keys[math.random(#keys)]]
end

-- With an input table in the form:
-- {[key] = (number < 1), [key2] = (number < 1), ...}
-- where the sum of all values <= 1, 
-- will return a random key based on the weights as well as the sum of the weights.
-- if the sum is < 1, this may return nil.
-- If tab._uniform_distribution is true, weights are ignored and a key is picked uniformly.
-- String keys beginning with "_" are metadata and are never returned.
table.getweighted =
function(tab)
    local sum = 0
    local rand = math.random()
    local keys = {}

    -- Since the order of string keys isn't guaranteed in Lua, we need a consistent ordering
    -- or we may get different results from the same seed.
    for k in pairs(tab) do
        if type(k) ~= "string" or string.sub(k, 1, 1) ~= "_" then
            table.insert(keys, k)
        end
    end

    if type(keys[1]) ~= "table" then
        table.sort(keys)
    end

    if tab._uniform_distribution and #keys > 0 then
        return keys[math.min(#keys, math.floor(rand * #keys) + 1)]
    end

    for _, key in ipairs(keys) do
        sum = sum + tab[key]
        if rand <= sum then
            return key
        end
    end

    return keys[#keys]
end

table.getset =
function(tab)
    local out = {}
    for k, v in pairs(tab) do
        if math.random() <= v then
            table.insert(out, k)
        end
    end

    return out
end

table.getrange =
function(tab)
    return math.random(tab[1], tab[2])
end

table.reverse =
function(t)
    local len = #t
    for i = len - 1, 1, -1 do
        t[len] = table.remove(t, i)
    end
end

table.wrap = 
function(tab, dist)
    for i = 1, dist do
        table.insert(tab, 1, table.remove(tab, #tab) )
    end
end
