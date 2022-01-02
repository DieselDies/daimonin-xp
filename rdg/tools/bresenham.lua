--==================================================================================
-- Copyright (C) 2015 - 2017 by Robert Machmer                                     =
--                                                                                 =
-- Permission is hereby granted, free of charge, to any person obtaining a copy    =
-- of this software and associated documentation files (the "Software"), to deal   =
-- in the Software without restriction, including without limitation the rights    =
-- to use, copy, modify, merge, publish, distribute, sublicense, and/or sell       =
-- copies of the Software, and to permit persons to whom the Software is           =
-- furnished to do so, subject to the following conditions:                        =
--                                                                                 =
-- The above copyright notice and this permission notice shall be included in      =
-- all copies or substantial portions of the Software.                             =
--                                                                                 =
-- THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR      =
-- IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,        =
-- FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE     =
-- AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER          =
-- LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,   =
-- OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN       =
-- THE SOFTWARE.                                                                   =
--==================================================================================

local Bresenham = {
    _VERSION     = "2.1.0",
    _DESCRIPTION = "Bresenham's line algorithm written in Lua." ,
    _URL         = 'https://github.com/rm-code/bresenham/',
}

function Bresenham.line(ox, oy, ex, ey, callback, ... )
    local dist_x = math.abs(ex - ox)
    local dist_y = -math.abs(ey - oy)
    local error = dist_x + dist_y
    local step_x = 1
    local step_y = 1
    local counter = 0

    if ox >= ex then
        step_x = -1
    end

    if oy >= ey then
        step_y = -1
    end

    while true do
        if callback then
            local continue = callback(ox, oy, counter, ...)

            if not continue then
                return false, counter
            end
        end

        counter = counter + 1

        if ox == ex and oy == ey then
            return true, counter
        end

        if 2 * error - dist_y > dist_x - 2 * error then
            error = error + dist_y
            ox = ox + step_x
        else
            error = error + dist_x
            oy = oy + step_y
        end
    end
end

function Bresenham.ray(ox, oy, angle, callback, ... )
    local dist_x = math.abs(ex - ox)
    local dist_y = -math.abs(ey - oy)
    local error = dist_x + dist_y
    local step_x = 1
    local step_y = 1
    local counter = 0

    if ox >= ex then
        step_x = -1
    end

    if oy >= ey then
        step_y = -1
    end

    while true do
        if callback then
            local continue = callback(ox, oy, counter, ...)

            if not continue then
                return false, counter
            end
        end

        counter = counter + 1

        if ox == ex and oy == ey then
            return true, counter
        end

        if 2 * error - dist_y > dist_x - 2 * error then
            error = error + dist_y
            ox = ox + step_x
        else
            error = error + dist_x
            oy = oy + step_y
        end
    end
end

return Bresenham