
--------------------------------------------------
-- Flood-fills a given shape by calling the callback on each point
-- within the shape. The boundary function is used to toggle whether we're
-- inside the bounds or not.
--------------------------------------------------
local function floodfill(width, height, x, y, boundary, callback, include_bounds, check_diag, visited)
    local queue = require("luagraphs.data.queue").create()

    callback(x, y)
    queue:enqueue({x = x, y = y})

    local function fill_and_enqueue(next)
        callback(next.x, next.y)

        if not boundary(next.x, next.y) then
            -- must create a new table here because tables are passed by reference in Lua
            queue:enqueue({x = next.x, y = next.y})
        end
    end

    while not queue:isEmpty() do
        local pos = queue:dequeue()

        local next = {x = pos.x - 1, y = pos.y}
        if next.x > 0 and not visited(next.x, next.y) and include_bounds then
            fill_and_enqueue(next)
        end

        next = {x = pos.x + 1, y = pos.y}
        if next.x <= width and not visited(next.x, next.y) and include_bounds then
            fill_and_enqueue(next)
        end

        next = {x = pos.x, y = pos.y - 1}
        if next.y > 0 and not visited(next.x, next.y) and include_bounds then
            fill_and_enqueue(next)
        end

        next = {x = pos.x, y = pos.y + 1}
        if next.y <= height and not visited(next.x, next.y) and include_bounds then
            fill_and_enqueue(next)
        end

        if check_diag then
            next = {x = pos.x - 1, y = pos.y - 1}
            if next.x > 0 and next.y > 0 and not visited(next.x, next.y) and include_bounds then
                fill_and_enqueue(next)
            end

            next = {x = pos.x - 1, y = pos.y + 1}
            if next.x > 0 and next.y <= height and not visited(next.x, next.y) and include_bounds then
                fill_and_enqueue(next)
            end

            next = {x = pos.x + 1, y = pos.y - 1}
            if next.x <= width and next.y > 0 and not visited(next.x, next.y) and include_bounds then
                fill_and_enqueue(next)
            end

            next = {x = pos.x + 1, y = pos.y + 1}
            if next.x <= width and next.y <= height and not visited(next.x, next.y) and include_bounds then
                fill_and_enqueue(next)
            end
        end
    end
end

return floodfill