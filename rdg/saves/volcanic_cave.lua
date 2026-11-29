return
{
        ["width"] = 264,
    ["height"] = 264,
    ["biome_split"] =
    {
        ["biome_split"] = "simple_biome_split",
            ["length"] = {7, 7},
    },
    ["mob_density"] = 0.041999999433756,
    ["name"] = "Volcanic Cave",
    ["biomes"] =
    {
        [1] =
        {
            ["shape"] =
            {
                ["shape"] = "ellipse",
                    ["radius_factor"] = 0.50900000333786,
                    ["focus_weight"] = 0.3289999961853,
                    ["samples"] = 9,
                    ["noise_weight"] = 6,
            },
            ["boss_room_templates"] =
            {
                ["volcanic_cave_boss1"] = 0.33000001311302,
                ["volcanic_cave_boss2"] = 0.34000000357628,
                ["volcanic_cave_boss3"] = 0.33000001311302,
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
            ["monsters"] = 
            {
                [{
                    ["arch"] = "salamand",
                }] = 0.11299999803305,
                [{
                    ["arch"] = "demon_sfire",
                }] = 0.090999998152256,
                [{
                    ["arch"] = "wyvern",
                }] = 0.12899999320507,
                [{
                    ["arch"] = "bone_devil",
                }] = 0.14499999582767,
            },
            ["corridor_style"] =
            {
                ["corridor_style"] = "direct",
                    ["placement_offset"] =
                    {
                        ["skew"] = 0,
                        ["weight"] = 1,
                        ["min"] = 0,
                        ["max"] = 1,
                    },
            },
            ["features"] =
            {
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_sacrifice",
                        ["child"] =
                        {
                        },
                }] = 0.32300001382828,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_decor1",
                        ["child"] =
                        {
                        },
                }] = 0.57499998807907,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "abandoned_campsite",
                        ["child"] =
                        {
                        },
                }] = 0.33300000429153,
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
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure2",
                        ["child"] =
                        {
                        },
                }] = 0.70999997854233,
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
                        ["file_path"] = "volcanic_fissure3",
                        ["child"] =
                        {
                        },
                }] = 0.39800000190735,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure1",
                        ["child"] =
                        {
                        },
                }] = 0.591000020504,
            },
            ["name"] = "caves",
            ["floors"] =
            {
                ["floor_volcano_2"] = 0.25,
                ["floor_volcano_3"] = 0.25,
                ["floor_volcano_1"] = 0.25,
                ["floor_volcano_4"] = 0.25,
            },
        },
    },
    ["darkness"] = 3,
}
