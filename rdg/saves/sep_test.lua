return
{
        ["darkness"] = 3,
    ["height"] = 576,
    ["length"] = {9, 12},
    ["biomes"] =
    {
        [1] =
        {
            ["allow_corridor_intersection"] = false,
            ["floors"] =
            {
                ["floor_volcano_4"] = 0.25,
                ["floor_volcano_3"] = 0.25,
                ["floor_volcano_2"] = 0.25,
                ["floor_volcano_1"] = 0.25,
            },
            ["corridor_width"] = {6, 6},
            ["walls"] =
            {
                ["fwall_cave1a"] = 0.30399999022484,
                ["fwall_fire1c"] = 0.029999999329448,
                ["fwall_fire1b"] = 0.029999999329448,
                ["fwall_cave1c"] = 0.30300000309944,
                ["fwall_cave1b"] = 0.30300000309944,
                ["fwall_fire1a"] = 0.029999999329448,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "direct",
                ["placement_offset"] =
                {
                    ["skew"] = 0,
                    ["weight"] = 1,
                    ["min"] = 0,
                    ["max"] = 0.67900002002716,
                },
            },
            ["shape"] =
            {
                ["shape"] = "circle",
                ["radius_factor"] = 0.89999997615814,
                ["samples"] = 9,
                ["noise_weight"] = 6,
            },
            ["monsters"] = 
            {
            },
            ["name"] = "fdsa",
            ["features"] =
            {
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
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure1",
                        ["child"] =
                        {
                        },
                }] = 0.591000020504,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure3",
                        ["child"] =
                        {
                        },
                }] = 0.39800000190735,
                [{
                        ["max_generations"] = 4,
                        ["file_path"] = "bones1",
                        ["child"] =
                        {
                        },
                }] = 0.20000000298023,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_decor1",
                        ["child"] =
                        {
                        },
                }] = 0.57499998807907,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure2",
                        ["child"] =
                        {
                        },
                }] = 0.70999997854233,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_wall1",
                        ["child"] =
                        {
                        },
                }] = 0.69999998807907,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_sacrifice",
                        ["child"] =
                        {
                        },
                }] = 0.32300001382828,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "abandoned_campsite",
                        ["child"] =
                        {
                        },
                }] = 0.33300000429153,
            },
            ["boss_room_templates"] =
            {
                ["volcanic_cave_boss2"] = 1,
            },
            ["layout"] =
            {
                ["layout"] = "line",
                ["path_groups"] =
                {
                    ["main_path"] =
                    {
                        ["separation_magnitude_y"] = {6, 6},
                        ["monoaxial_separation"] = false,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 0.64700001478195,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                        },
                        ["room_width"] = {21, 30},
                        ["room_height"] = {21, 30},
                        ["separation_magnitude_x"] = {6, 6},
                    },
                    ["branches"] =
                    {
                        ["separation_magnitude_y"] = {6, 6},
                        ["monoaxial_separation"] = true,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 0,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                        },
                        ["room_width"] = {12, 12},
                        ["room_height"] = {12, 12},
                        ["separation_magnitude_x"] = {6, 6},
                    },
                    ["sub_branches"] =
                    {
                        ["separation_magnitude_y"] = {6, 6},
                        ["monoaxial_separation"] = false,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 0,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                        },
                        ["room_width"] = {12, 12},
                        ["room_height"] = {12, 12},
                        ["separation_magnitude_x"] = {6, 6},
                    },
                },
            },
            ["floordecor"] =
            {
                ["obstacle_volcano_6"] = 0.13400000333786,
                ["obstacle_volcano_1"] = 0.10800000280142,
                ["obstacle_volcano_3"] = 0.048000000417233,
                ["obstacle_volcano_2"] = 0.13400000333786,
                ["obstacle_volcano_4"] = 0.15600000321865,
                ["obstacle_volcano_5"] = 0.12399999797344,
            },
        },
        [2] =
        {
            ["allow_corridor_intersection"] = false,
            ["floors"] =
            {
                ["floor_fs_grey1c"] = 1,
            },
            ["corridor_width"] = {4, 4},
            ["walls"] =
            {
                ["wall_dungeon1.181"] = 1,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "monoaxial",
                ["placement_offset"] =
                {
                    ["skew"] = 0,
                    ["weight"] = 1,
                    ["min"] = 0,
                    ["max"] = 0.75,
                },
            },
            ["shape"] =
            {
                ["shape"] = "rectangle",
            },
            ["monsters"] = 
            {
            },
            ["name"] = "asdf",
            ["features"] =
            {
            },
            ["boss_room_templates"] =
            {
                ["volcanic_cave_boss2"] = 1,
            },
            ["layout"] =
            {
                ["layout"] = "line",
                ["path_groups"] =
                {
                    ["main_path"] =
                    {
                        ["separation_magnitude_y"] = {-1, -1},
                        ["monoaxial_separation"] = false,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 0.71700000762939,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                        },
                        ["room_width"] = {34, 44},
                        ["room_height"] = {34, 44},
                        ["separation_magnitude_x"] = {-1, -1},
                    },
                    ["branches"] =
                    {
                        ["separation_magnitude_y"] = {-1, -1},
                        ["monoaxial_separation"] = true,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 1,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                            [1] =
                            {
                                ["filename"] = "fortress_armoury",
                                ["generation_chance"] = 1,
                            },
                        },
                        ["room_width"] = {16, 29},
                        ["room_height"] = {16, 29},
                        ["separation_magnitude_x"] = {-1, -1},
                    },
                    ["sub_branches"] =
                    {
                        ["separation_magnitude_y"] = {-1, -1},
                        ["monoaxial_separation"] = false,
                        ["max_branches"] = 1,
                        ["branch_probability"] =
                        {
                            ["skew"] = 0,
                            ["weight"] = 1,
                            ["min"] = 0,
                            ["max"] = 1,
                        },
                        ["prefabs"] =
                        {
                        },
                        ["room_width"] = {12, 12},
                        ["room_height"] = {12, 12},
                        ["separation_magnitude_x"] = {-1, -1},
                    },
                },
            },
            ["floordecor"] =
            {
            },
        },
    },
    ["name"] = "Separation test dungeon",
    ["decor_density"] = 0.050000000745058,
    ["mob_density"] = 0.019999999552965,
    ["width"] = 576,
}
