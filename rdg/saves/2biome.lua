return
{
        ["width"] = 240,
    ["length"] = {10, 20},
    ["name"] = "Fortress",
    ["mob_density"] = 0.019999999552965,
    ["height"] = 240,
    ["decor_density"] = 0.050000000745058,
    ["biomes"] = 
    {
        [1] = 
        {
            ["floors"] = 
            {
                ["floor_fs_grey1c"] = 1,
            },
            ["name"] = "castle",
            ["floordecor"] = 
            {
            },
            ["monsters"] = 
            {
            },
            ["corridor_width"] = {3, 3},
            ["room_width"] = {31, 34},
            ["room_height"] = {31, 34},
            ["separation_magnitude_x"] = {-1, -1},
            ["separation_magnitude_y"] = {-1, -1},
            ["prefabs"] = 
            {
            },
            ["shape"] =
            {
                ["shape"] = "rectangle",
            },
            ["allow_corridor_intersection"] = false,
            ["walls"] = 
            {
                ["wall_dungeon1.181"] = 1,
            },
            ["boss_room_templates"] = 
            {
                ["volcanic_cave_boss2"] = 1,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "monoaxial",
                ["max_offset"] = 0,
                ["offset_bias"] = 0.5,
            },
            ["layout"] =
            {
                ["layout"] = "spiral",
            },
            ["features"] = 
            {
            },
        },
        [2] = 
        {
            ["floors"] = 
            {
                ["floor_volcano_3"] = 0.25,
                ["floor_volcano_2"] = 0.25,
                ["floor_volcano_4"] = 0.25,
                ["floor_volcano_1"] = 0.25,
            },
            ["name"] = "caves",
            ["floordecor"] = 
            {
                ["obstacle_volcano_1"] = 0.10800000280142,
                ["obstacle_volcano_6"] = 0.13400000333786,
                ["obstacle_volcano_4"] = 0.15600000321865,
                ["obstacle_volcano_5"] = 0.12399999797344,
                ["obstacle_volcano_3"] = 0.048000000417233,
                ["obstacle_volcano_2"] = 0.13400000333786,
            },
            ["monsters"] = 
            {
            },
            ["corridor_width"] = {4, 4},
            ["room_width"] = {20, 25},
            ["room_height"] = {20, 25},
            ["separation_magnitude_x"] = {2, 3},
            ["separation_magnitude_y"] = {1, 1},
            ["prefabs"] = 
            {
            },
            ["shape"] =
            {
                ["shape"] = "circle",
                ["samples"] = 9,
                ["noise_weight"] = 6,
                ["radius_factor"] = 0.89999997615814,
            },
            ["allow_corridor_intersection"] = false,
            ["walls"] = 
            {
                ["fwall_cave1a"] = 0.30399999022484,
                ["fwall_fire1c"] = 0.029999999329448,
                ["fwall_fire1b"] = 0.029999999329448,
                ["fwall_cave1b"] = 0.30300000309944,
                ["fwall_cave1c"] = 0.30300000309944,
                ["fwall_fire1a"] = 0.029999999329448,
            },
            ["boss_room_templates"] = 
            {
                ["volcanic_cave_boss2"] = 1,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "direct",
                ["max_offset"] = 1,
                ["offset_bias"] = 0.5,
            },
            ["layout"] =
            {
                ["layout"] = "line",
            },
            ["features"] = 
            {
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure2",
                        ["child"] = 
                        {
                        },
                }] = 0.70999997854233,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "abandoned_campsite",
                        ["child"] = 
                        {
                        },
                }] = 0.33300000429153,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_decor1",
                        ["child"] = 
                        {
                        },
                }] = 0.57499998807907,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure1",
                        ["child"] = 
                        {
                        },
                }] = 0.591000020504,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_sacrifice",
                        ["child"] = 
                        {
                        },
                }] = 0.32300001382828,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure3",
                        ["child"] = 
                        {
                        },
                }] = 0.39800000190735,
                [{
                        ["max_generations"] = 50,
                        ["file_path"] = "volcanic_treasure_key",
                        ["child"] = 
                        {
                            [{
                                    ["file_path"] = "volcanic_treasure",
                            }] = 1,
                        },
                }] = 0.42500001192093,
                [{
                        ["max_generations"] = 4,
                        ["file_path"] = "bones1",
                        ["child"] = 
                        {
                        },
                }] = 0.20000000298023,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_wall1",
                        ["child"] = 
                        {
                        },
                }] = 0.69999998807907,
            },
        },
        [3] = 
        {
            ["floors"] = 
            {
                ["floor_fs_grey1c"] = 1,
            },
            ["name"] = "castleagain",
            ["floordecor"] = 
            {
            },
            ["monsters"] = 
            {
            },
            ["corridor_width"] = {4, 4},
            ["room_width"] = {31, 34},
            ["room_height"] = {31, 34},
            ["separation_magnitude_x"] = {0, 0},
            ["separation_magnitude_y"] = {0, 0},
            ["prefabs"] = 
            {
            },
            ["shape"] =
            {
                ["shape"] = "rectangle",
            },
            ["allow_corridor_intersection"] = false,
            ["walls"] = 
            {
                ["wall_dungeon1.181"] = 1,
            },
            ["boss_room_templates"] = 
            {
                ["volcanic_cave_boss2"] = 1,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "monoaxial",
                ["max_offset"] = 0.89700001478195,
                ["offset_bias"] = 1,
            },
            ["layout"] =
            {
                ["layout"] = "spiral",
            },
            ["features"] = 
            {
            },
        },
    },
    ["darkness"] = 3,
}
