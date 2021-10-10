function vary(base, variation)
    return math.floor(base + math.random(-variation, variation))
end

return vary