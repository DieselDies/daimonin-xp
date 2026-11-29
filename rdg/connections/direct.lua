require("tile")
require("tools.normal")
local connect = require("connections.connect")

local Direct = {}

function Direct:Connect(src, dest)
    local style = src.biome.corridor_style
    local width = table.getrange(src.biome.corridor_width)
    local conn_pts = self:GetConnectionPoints(src, dest, style)

    return connect(src, dest, conn_pts, width)
end

function Direct:GetConnectionPoints(src, dest, style)
    local src_center = src:GetCenter()
    local dest_center = dest:GetCenter()
    local dir = math.random() < 0.5 and 1 or -1
    local room_angle = src_center:angleTo(dest_center) + dir * math.pi / 2
    local max_dist = math.floor(math.sqrt(src.width ^ 2 + src.height ^ 2) / 2)
    local max = src_center:pointAtAngle(room_angle, max_dist)
    local dist, angle

    while not src:ContainsPoint(max) do
        if max_dist <= 1 then
            print("Room too small to find suitable corridor.")
            return nil
        end

        max_dist = max_dist - 1
        max = src_center:pointAtAngle(room_angle, max_dist)
    end

    angle = src_center:angleTo(max)
    dist = src_center:dist(max)
    dist = dist * Normal(style.placement_offset)

    return {{src_center:pointAtAngle(angle, dist), dest_center:pointAtAngle(angle, dist)}}
end

return Direct
