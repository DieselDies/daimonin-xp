return
{
        ["separation_magnitude_y"] = 5,
    ["room_height_variance"] = 0,
    ["corridor_size"] = {6, 6},
    ["nrof_rooms"] = 15,
    ["darkness"] = 3,
    ["room_width"] = 34,
    ["room_width_variance"] = 0,
    ["decor_density"] = 0.050000000745058,
    ["separation_magnitude_x"] = 5,
    ["mob_density"] = 0.041999999433756,
    ["tilesets"] = 
    {
        [1] = 
        {
            ["shape"] =
            {
                ["shape"] = "ellipse",
                ["noise_weight"] = 6,
                ["focus_weight"] = 0.3289999961853,
                ["samples"] = 9,
                ["radius_factor"] = 0.50900000333786,
            },
            ["monsters"] = 
            {
                [{
                    ["arch"] = "wyvern",
                    ["weapon_speed"] = 3.5,
                    ["speed"] = -0.059999998658895,
                    ["resist_impact"] = 25,
                    ["resist_cleave"] = 25,
                    ["wc"] = 15,
                    ["maxsp"] = 20,
                    ["wis"] = 6,
                    ["resist_slash"] = 25,
                    ["attack_pierce"] = 100,
                    ["resist_pierce"] = 25,
                    ["resist_fear"] = 100,
                    ["pow"] = 10,
                    ["resist_fire"] = 100,
                    ["con"] = 15,
                    ["magic"] = 1,
                    ["ac"] = 28,
                    ["exp"] = 50,
                    ["resist_cold"] = -30,
                    ["maxhp"] = 66,
                    ["randomitems"] = "loot;wealth_normal&D65;loot_base&D34;loot_magic&d17;loot_melee&d8",
                    ["dam"] = 56,
                }] = 0.16699999570847,
                [{
                    ["arch"] = "bone_devil",
                    ["wis"] = 6,
                    ["weapon_speed"] = 3.5,
                    ["maxhp"] = 85,
                    ["speed"] = -0.059999998658895,
                    ["pow"] = 10,
                    ["con"] = 15,
                    ["ac"] = 28,
                    ["magic"] = 1,
                    ["attack_cleave"] = 100,
                    ["exp"] = 55,
                    ["wc"] = 15,
                    ["maxsp"] = 17,
                    ["randomitems"] = "loot;wealth_normal&D65;loot_base&D34;loot_magic&d9;loot_melee&d8",
                    ["dam"] = 66,
                }] = 0.16099999845028,
                [{
                    ["arch"] = "salamand",
                    ["maxhp"] = 67,
                    ["wis"] = 6,
                    ["weapon_speed"] = 3.5,
                    ["pow"] = 10,
                    ["ac"] = 28,
                    ["attack_cleave"] = 100,
                    ["con"] = 5,
                    ["speed"] = -0.059999998658895,
                    ["magic"] = 1,
                    ["resist_impact"] = 10,
                    ["exp"] = 49,
                    ["wc"] = 15,
                    ["maxsp"] = 19,
                    ["randomitems"] = "loot;wealth_normal&D65;loot_base&D34;loot_magic&d17;loot_melee&d8",
                    ["dam"] = 52,
                }] = 0.19400000572205,
                [{
                    ["arch"] = "demon_sfire",
                    ["wis"] = 6,
                    ["weapon_speed"] = 3.5,
                    ["maxhp"] = 85,
                    ["speed"] = -0.059999998658895,
                    ["pow"] = 10,
                    ["con"] = 15,
                    ["ac"] = 28,
                    ["magic"] = 1,
                    ["attack_cleave"] = 100,
                    ["exp"] = 55,
                    ["wc"] = 15,
                    ["maxsp"] = 17,
                    ["randomitems"] = "loot;wealth_normal&D65;loot_base&D34;loot_magic&d9;loot_melee&d8",
                    ["dam"] = 66,
                }] = 0.16699999570847,
            },
            ["boss_room_templates"] = 
            {
                ["volcanic_cave_boss1"] = 0.33,
                ["volcanic_cave_boss2"] = 0.34,
                ["volcanic_cave_boss3"] = 0.33,
            },
            ["floors"] = 
            {
                ["floor_volcano_4"] = 0.25,
                ["floor_volcano_3"] = 0.25,
                ["floor_volcano_2"] = 0.25,
                ["floor_volcano_1"] = 0.25,
            },
            ["walls"] = 
            {
                ["fwall_cave1a"] = 0.30399999022484,
                ["fwall_fire1c"] = 0.029999999329448,
                ["fwall_cave1b"] = 0.30300000309944,
                ["fwall_fire1b"] = 0.029999999329448,
                ["fwall_cave1c"] = 0.30300000309944,
                ["fwall_fire1a"] = 0.029999999329448,
            },
            ["features"] = 
            {
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure1",
                        ["child"] = 
                        {
                        },
                }] = 0.591000020504,
                [{
                        ["max_generations"] = 50,
                        ["file_path"] = "volcanic_treasure_key",
                        ["child"] = 
                        {
                            [{
                                    ["file_path"] = "volcanic_treasure",
                            }] = 1,
                        },
                }] = 1,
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
                        ["file_path"] = "volcanic_fissure2",
                        ["child"] = 
                        {
                        },
                }] = 0.70999997854233,
                [{
                        ["max_generations"] = 1,
                        ["file_path"] = "volcanic_fissure3",
                        ["child"] = 
                        {
                        },
                }] = 0.39800000190735,
                [{
                    ["max_generations"] = 1,
                    ["file_path"] = "abandoned_campsite",
                    ["child"] = 
                    {
                    },
                }] = 0.15,
                [{
                    ["max_generations"] = 1,
                    ["file_path"] = "volcanic_wall1",
                    ["child"] = 
                    {
                    },
                }] = 0.7,
                [{
                    ["max_generations"] = 4,
                    ["file_path"] = "bones1",
                    ["child"] = 
                    {
                    },
                }] = 0.2,
            },
            ["monoaxial_connection"] = false,
            ["prefabs"] = 
            {
            },
            ["name"] = "caves",
            ["floordecor"] = 
            {
                ["obstacle_volcano_5"] = 0.12399999797344,
                ["obstacle_volcano_6"] = 0.13400000333786,
                ["obstacle_volcano_4"] = 0.15600000321865,
                ["obstacle_volcano_1"] = 0.10800000280142,
                ["obstacle_volcano_3"] = 0.048000000417233,
                ["obstacle_volcano_2"] = 0.13400000333786,
            },
        },
    },
    ["height"] = 264,
    ["room_height"] = 35,
    ["name"] = "Volcanic Cave",
    ["width"] = 264,
}
