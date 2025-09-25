function vary(base, variation)
    local v = math.random() * variation

    if math.random() < 0.5 then
        return base + v
    else
        return base - v
    end
end

return vary