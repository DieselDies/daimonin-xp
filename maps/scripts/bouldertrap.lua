-- determines x and y positions to place the next boulder
local function calc_next_placement(posx, posy, aim_dir)
    local xoff, yoff = 0, 0

    if aim_dir == game.NORTH then
        xoff, yoff = 0, -1
    elseif aim_dir == game.NORTHEAST then
        xoff, yoff = 1, -1
    elseif aim_dir == game.EAST then
        xoff, yoff = 1, 0
    elseif aim_dir == game.SOUTHEAST then
        xoff, yoff = 1, 1
    elseif aim_dir == game.SOUTH then
        xoff, yoff = 0, 1
    elseif aim_dir == game.SOUTHWEST then
        xoff, yoff = -1, 1
    elseif aim_dir == game.WEST then
        xoff, yoff = -1, 0
    elseif aim_dir == game.NORTHWEST then
        xoff, yoff = -1, -1
    end

    return posx + xoff, posy + yoff
end

-- Creates an array of boulders and places them in a line. Then, move the boulders
-- in a direction and kill anything in the boulders' path. Boulders which collide
-- with a non-sentient object will be destroyed, and destroy the object as well.
-- Objects named "boulderstop" will not be destroyed, but do destroy the boulders.
function CreateBoulders(num_boulders, start_map, start_x, start_y, dir)
    assert(type(num_boulders) == "number", "CreateBoulders: Arg #1 must be a number.")
    assert(type(start_map) == "Map", "CreateBoulders: Arg #2 must be a map.")
    assert(type(start_x) == "number", "CreateBoulders: Arg #3 must be a number.")
    assert(type(start_y) == "number", "CreateBoulders: Arg #4 must be a number.")
    assert(type(dir) == "number", "CreateBoulders: Arg #5 must be a number.")

    assert(dir >= game.NORTH and dir <= game.NORTHWEST, "CreateBoulders: Arg #5 must be a valid direction.")

    local boulders      = {}
    local cury          = 0
    local curx          = 0
    local tmpdir        = dir
    local boulderarch   = [[arch boulder
blocksview 1
can_roll 0
end]]
    local boulder = game:LoadObject(boulderarch)
    local tmp

    curx = start_x
    cury = start_y

    tmpdir = tmpdir + 2
    if tmpdir > game.NORTHWEST then
        tmpdir = tmpdir - game.NORTHWEST
    end
    
    for i=1, num_boulders do
        tmp = boulder:Clone()
        tmp:SetPosition(start_map, curx, cury, game.OVERLAY_FIXED)
        table.insert(boulders, tmp)
        curx, cury = calc_next_placement(curx, cury, tmpdir)
    end

    -- Now all of the boulders are in a table. Now for the fun part! >:D
    local delay     = 0.25 -- A constant speed for the boulders to move.
    local num_remaining_boulders = num_boulders

    repeat
        coroutine.yield(delay)

        for i=1, num_boulders do
            if boulders[i] ~= nil then
                if not game:IsValid(boulders[i]) then
                    boulders[i] = nil
                    num_remaining_boulders = num_remaining_boulders - 1
                else
                    local tmpx, tmpy = calc_next_placement(boulders[i].x, boulders[i].y, dir)

                    if boulders[i].map:MapTileAt(tmpx, tmpy) then
                        boulders[i]:SetPosition(tmpx, tmpy, game.OVERLAY_FIXED)
    
                        for obj in map_objects(boulders[i].map, boulders[i].x, boulders[i].y) do
                            if obj.f_no_pass and obj ~= boulders[i] then
                                boulders[i]:Remove()
                                if obj.name ~= 'boulderstop' then
                                    obj:Remove()
                                end
        
                                -- Don't use table.remove() because that will "pop back" the data.
                                -- This will do just enough to ensure that no boulder is skipped.
                                boulders[i] = nil
                                num_remaining_boulders = num_remaining_boulders - 1
                            end
                            if boulders[i] ~= nil then
                                if obj.type == game.TYPE_PLAYER then
                                    local mode = obj:GetGmasterMode()
                                    if mode ~= game.GMASTER_MODE_SA and mode ~= game.GMASTER_MODE_MM then
                                        obj:Write('You find yourself being crushed by a large boulder!')
                                        obj:Kill(boulders[i])
                                    end
                                elseif obj.type == game.TYPE_MONSTER then
                                    obj:Kill(boulders[i])
                                end
                            end
                        end
                    else
                        boulders[i]:Remove()
                        boulders[i] = nil
                        num_remaining_boulders = num_remaining_boulders - 1
                    end
                end
            end
        end
    until num_remaining_boulders == 0
end