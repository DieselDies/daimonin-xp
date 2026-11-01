function Normal(skew, weight, min, max)
    if type(skew) == "table" then
        weight = skew.weight
        min = skew.min
        max = skew.max
        skew = skew.skew
    end

    skew = skew and skew or 0.5
    weight = weight and weight or 1
    min = min and min or 0
    max = max and max or 1

    local mix = math.random() * weight

    skew = skew * (max - min)
    return min + math.min(math.random() * (max - min) * (1 - mix) + skew * mix, 1)
end