return
{
        ["height"] = 576,
    ["biomes"] =
    {
        [1] =
        {
            ["shape"] =
            {
                ["shape"] = "circle",
                    ["radius_factor"] = 0.89999997615814,
                    ["samples"] = 10,
                    ["noise_weight"] = 6,
            },
            ["walls"] =
            {
                ["fwall_fire1a"] = 0.029999999329448,
                ["fwall_cave1b"] = 0.30300000309944,
                ["fwall_fire1b"] = 0.029999999329448,
                ["fwall_cave1c"] = 0.30300000309944,
                ["fwall_fire1c"] = 0.029999999329448,
                ["fwall_cave1a"] = 0.30399999022484,
            },
            ["corridor_width"] = {6, 6},
            ["layout"] =
            {
                ["layout"] = "line",
                    ["path_groups"] =
                    {
                        ["main_path"] =
                        {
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
                            ["separation_magnitude_y"] = {6, 6},
                            ["separation_magnitude_x"] = {6, 6},
                            ["room_height"] = {21, 30},
                        },
                        ["branches"] =
                        {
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
                            ["separation_magnitude_y"] = {6, 6},
                            ["separation_magnitude_x"] = {6, 6},
                            ["room_height"] = {12, 12},
                        },
                        ["sub_branches"] =
                        {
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
                            ["separation_magnitude_y"] = {6, 6},
                            ["separation_magnitude_x"] = {6, 6},
                            ["room_height"] = {12, 12},
                        },
                    },
            },
            ["monsters"] = 
            {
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
            ["features"] =
            {
                [{
                        ["file_path"] = "volcanic_fissure1",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.591000020504,
                [{
                        ["file_path"] = "volcanic_wall1",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.69999998807907,
                [{
                        ["file_path"] = "volcanic_decor1",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.57499998807907,
                [{
                        ["file_path"] = "volcanic_treasure_key",
                        ["max_generations"] = 50,
                        ["child"] =
                        {
                            [{
                                    ["file_path"] = "volcanic_treasure",
                            }] = 1,
                        },
                }] = 0.42500001192093,
                [{
                        ["file_path"] = "volcanic_sacrifice",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.32300001382828,
                [{
                        ["file_path"] = "abandoned_campsite",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.33300000429153,
                [{
                        ["file_path"] = "volcanic_fissure2",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.70999997854233,
                [{
                        ["file_path"] = "volcanic_fissure3",
                        ["max_generations"] = 1,
                        ["child"] =
                        {
                        },
                }] = 0.39800000190735,
                [{
                        ["file_path"] = "bones1",
                        ["max_generations"] = 4,
                        ["child"] =
                        {
                        },
                }] = 0.20000000298023,
            },
            ["name"] = "fdsa",
            ["allow_corridor_intersection"] = false,
            ["floordecor"] =
            {
                [1] =
                {
                    ["probability"] = {5, 5},
                    ["decorations"] =
                    {
                        ["obstacle_volcano_3"] = 0.048000000417233,
                        ["obstacle_volcano_6"] = 0.13400000333786,
                        ["obstacle_volcano_2"] = 0.13400000333786,
                        ["obstacle_volcano_4"] = 0.15600000321865,
                        ["obstacle_volcano_1"] = 0.10800000280142,
                        ["obstacle_volcano_5"] = 0.12399999797344,
                    },
                },
            },
            ["floors"] =
            {
                ["floor_volcano_2"] = 0.25,
                ["floor_volcano_3"] = 0.25,
                ["floor_volcano_1"] = 0.25,
                ["floor_volcano_4"] = 0.25,
            },
        },
        [2] =
        {
            ["shape"] =
            {
                ["shape"] = "rectangle",
            },
            ["walls"] =
            {
                ["wall_dungeon1.181"] = 1,
            },
            ["corridor_width"] = {4, 4},
            ["layout"] =
            {
                ["layout"] = "line",
                    ["path_groups"] =
                    {
                        ["main_path"] =
                        {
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
                                [1] =
                                {
                                    ["filename"] = "volcanic_cave_boss2",
                                    ["generation_chance"] = 1,
                                    ["boss_room"] = true,
                                    ["required"] = true,
                                },
                            },
                            ["room_width"] = {34, 44},
                            ["separation_magnitude_y"] = {-1, -1},
                            ["separation_magnitude_x"] = {-1, -1},
                            ["room_height"] = {34, 44},
                        },
                        ["branches"] =
                        {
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
                            ["separation_magnitude_y"] = {-1, -1},
                            ["separation_magnitude_x"] = {-1, -1},
                            ["room_height"] = {16, 29},
                        },
                        ["sub_branches"] =
                        {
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
                            ["separation_magnitude_y"] = {-1, -1},
                            ["separation_magnitude_x"] = {-1, -1},
                            ["room_height"] = {12, 12},
                        },
                    },
            },
            ["monsters"] = 
            {
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "monoaxial",
                    ["minimize_corridor_length"] = true,
                    ["include_doors"] = true,
                    ["placement_offset"] =
                    {
                        ["skew"] = 0,
                        ["weight"] = 1,
                        ["min"] = 0,
                        ["max"] = 0.75,
                    },
            },
            ["features"] =
            {
            },
            ["name"] = "asdf",
            ["allow_corridor_intersection"] = false,
            ["floordecor"] =
            {
            },
            ["floors"] =
            {
                ["floor_fs_grey1c"] = 1,
            },
        },
    },
    ["biome_split"] =
    {
        ["biome_split"] = "simple_biome_split",
            ["length"] = {7, 7},
    },
    ["mob_density"] = 0.019999999552965,
    ["name"] = "Separation test dungeon",
    ["width"] = 576,
    ["darkness"] = 3,
}
