-- if love ~= nil then
--     function love.conf(t)
--         t.console = true
--     end
-- end

RDG = 
{
    RESOLUTION_W = 240,
    RESOLUTION_H = 240,
    MAP_W = 24,
    MAP_H = 24,
    GENERATE_ROOM_ATTEMPTS = 50,
    GENERATE_MOB_ATTEMPTS = 10,
    BASE_DIFFICULTIES = 30,
    MOD_DIFFICULTIES = 5,

    Scripts =
    {
        SPAWN = "/random/scripts/expedition_spawn.lua",
        DEATH = "/random/scripts/expedition_death.lua",
        BOSS_DEATH = "/random/scripts/expedition_boss_death.lua",
    },

    Colors =
    {
        WALL = {1, 0, 0},
        DOOR = {0.3, 0.6, 0.1},
        FLOOR = {0, 0, 1},
        ROOM = {0.5, 0.5, 1},
        CONNECTION = {0, 1, 0},
        TRIANGLES = {0, 1, 0},
        MST = {0, 1, 1},
        START = {1, 1, 0},
        PREFAB = {0.3, 0.3, 0.6},
        CORRIDOR = {1, 1, 0},
        PATH = {0.3, 0.9, 0.2},
    }
}