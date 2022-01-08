table.getrandom =
function(tab)
    local keys = {}
    for k in pairs(tab) do table.insert(keys, k) end
    return tab[keys[math.random(#keys)]]
end

-- With an input table in the form:
-- {[key] = (number < 1), [key2] = (number < 1), ...}
-- where the sum of all values <= 1, 
-- will return a random key based on the weights as well as the sum of the weights.
-- if the sum is < 1, this may return nil.
table.getweighted =
function(tab)
    local sum = 0
    local rand = math.random()

    for name, odds in pairs(tab) do
        sum = sum + odds

        if rand <= sum then
            return name
        end
    end

    return nil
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