tabcount = 0

function tab(str)
    for i = 1, tabcount do
        str = str .. "    "
    end

    return str
end
