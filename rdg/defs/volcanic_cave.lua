return
{
    name = "Volcanic Cave System",
    width = 240,
    height = 240,
    room_width = 30,
    room_width_variance = 10,
    room_height = 30,
    room_height_variance = 10,
    extra_nodes = 0,
    loop_factor = 0.02,
    max_corridor = 100,
    separation_magnitude_x = 4,
    separation_magnitude_y = 4,
    nrof_rooms = 20,
    darkness = 2,
    decor_density = 0.05,
    mob_density = 0.02,
    mob_cluster_size = {3, 6},

    corridortemplates = 
    {
        -- {
        --     radius = 4,
        -- },
        {
            radius = 6,
        },
    },

    tilesets =
    {
        {
            template = 
            {
                shape = "rectangle",
                edge_data = {},
            },
            prefabs =
            {
                -- ["caverns_v"] = 1,
            },
            floors = 
            {
                ["floor_fs_grey1b"] = 1,
            },
            walls =
            {
                ["fwall_fstone2"] = 1,
            },
            monsters = 
            {
                [{
                    arch = "salamand",
                }] = 0.3,
                [{
                    arch = "lavagolem",
                }] = 0.3,
                [{
                    arch = "raas",
                }] = 0.2,
                [{
                    arch = "wyvern",
                    maxhp = {80, 90},
                    exp = 60,
                    randomitems =
                    {
                        "spells_fire;loot;wealth_rich&D20;wealth_special&D10;loot_base&D35;loot_magic&d14;loot_melee&d12",
                    },
                }] = 0.1,
                [{
                    arch = "dragon_red",
                    exp = 60,
                    randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
                    maxhp = 100,
                }] = 0.1,
            },
            bosses =
            {
                [{
                    arch = "dragon_skeletal",
                    exp = 80,
                    reg_f = 1,
                    randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
                    maxhp = 180,
                    dam = 100,

                }] = 1,
            },
            floordecor =
            {
            },
        },
        {
            template = 
            {
                shape = "ellipse",
                edge_data =
                {
                    radius_factor = 0.9,
                    samples = 12,
                    noise_weight = 8,
                    focus_weight = 0.5,
                },
            },
            boss_room_templates = 
            {
                ["volcanic_cave_boss1"] = 0.5,
                ["volcanic_cave_boss2"] = 0.5,
            },
            floors = 
            {
                ["floor_volcano_1"] = 0.4,
                ["floor_volcano_2"] = 0.4,
                ["floor_volcano_3"] = 0.1,
                ["floor_volcano_4"] = 0.1,
            },
            walls =
            {
                ["fwall_cave1a"] = 0.28,
                ["fwall_cave1b"] = 0.28,
                ["fwall_cave1c"] = 0.29,
                ["fwall_fire1a"] = 0.05,
                ["fwall_fire1b"] = 0.05,
                ["fwall_fire1c"] = 0.05,
            },
            prefabs =
            {
                -- ["caverns_v"] = 1,
            },
            biome_edges =
            {
                
            },
            monsters = 
            {
                [{
                    arch = "salamand",
                }] = 0.3,
                [{
                    arch = "lavagolem",
                }] = 0.3,
                [{
                    arch = "raas",
                }] = 0.2,
                [{
                    arch = "wyvern",
                    maxhp = {80, 90},
                    exp = 60,
                    randomitems =
                    {
                        "spells_fire;loot;wealth_rich&D20;wealth_special&D10;loot_base&D35;loot_magic&d14;loot_melee&d12",
                    },
                }] = 0.1,
                [{
                    arch = "dragon_red",
                    exp = 60,
                    randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
                    maxhp = 100,
                }] = 0.1,
            },
            bosses =
            {
                [{
                    arch = "dragon_skeletal",
                    exp = 80,
                    reg_f = 1,
                    randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
                    maxhp = 180,
                    dam = 100,

                }] = 1,
            },
            floordecor =
            {
                [
                    {
                        arch = "obstacle_volcano_1",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "obstacle_volcano_2",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "obstacle_volcano_3",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "obstacle_volcano_4",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "obstacle_volcano_5",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "obstacle_volcano_6",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "small_stones",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "bone_ribs",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "bone_broken",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "bone_skull",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_deco_f8.101",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_deco_f5.101",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_wall_mu1",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_wall_md1",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_pillar1",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_pillar2",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_pillar3",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_pillar4",
                    }
                ] = 0.0526,
                [
                    {
                        arch = "cave_pillar5",
                    }
                ] = 0.0526,
            },
        },
    },
}