return
{
    order = 
    {
        "name",
        "width",
        "height",
        "darkness",
        "room_width",
        "room_width_variance",
        "room_height",
        "room_height_variance",
        "separation_magnitude_x",
        "separation_magnitude_y",
        "nrof_rooms",
        "corridor_size",
        "decor_density",
        "mob_density",
        "tilesets",
    },
    name =
    {
        type = "string", 
        tooltip = "The title of the dungeon.",
    },
    width =
    {
        type = "int",
        tooltip = "The width, in tiles, of the dungeon. Must be a multiple of 24.",
        default = 48,
        min = 48,
        max = 480,
        increment = 24,
    },
    height =
    {
        type = "int",
        tooltip = "The height, in tiles, of the dungeon. Must be a multiple of 24.",
        default = 48,
        min = 48,
        max = 480,
        increment = 24,
    },
    darkness =
    {
        type = "int",
        tooltip = "The ambient light level of the dungeon.",
        default = 3,
        min = 0,
        max = 7,
        increment = 1,
    },
    room_width =
    {
        type = "int",
        tooltip = "The average width of an individual room.",
        default = 30,
        min = 5,
        max = 60,
        increment = 1,
    },
    room_width_variance =
    {
        type = "int",
        tooltip = "Variance from the average room width (both smaller and larger). Larger numbers here mean the room may be much larger or much smaller than the average.",
        default = 10,
        min = 0,
        max = 20,
        increment = 1,
    },
    room_height =
    {
        type = "int",
        tooltip = "The average height of an individual room.",
        default = 30,
        min = 5,
        max = 60,
        increment = 1,
    },
    room_height_variance =
    {
        type = "int",
        tooltip = "Variance from the average room height (both smaller and larger). Larger numbers here mean the room may be much larger or much smaller than the average.",
        default = 10,
        min = 0,
        max = 20,
        increment = 1,
    },
    separation_magnitude_x =
    {
        type = "int",
        tooltip = "How far apart rooms are on the horizontal axis.",
        default = 4,
        min = 1,
        max = 10,
        increment = 1
    },
    separation_magnitude_y =
    {
        type = "int",
        tooltip = "How far apart rooms are on the vertical axis.",
        default = 4,
        min = 1,
        max = 10,
        increment = 1
    },
    nrof_rooms =
    {
        type = "int",
        tooltip = "Number of rooms which will be generated.",
        default = 15,
        min = 1,
        max = 30,
        increment = 1
    },
    corridor_size =
    {
        type = "int range",
        tooltip = "Maximum and minimum corridor width.",
        default = 6,
        min = 3,
        max = 15
    },
    decor_density = 
    {
        type = "float",
        tooltip = "Probability that any given tile will have a decorative object on it.",
        default = 0.05,
        min = 0,
        max = 1
    },
    mob_density = 
    {
        type = "float",
        tooltip = "Probability that any given tile will have a monster on it.",
        default = 0.02,
        min = 0,
        max = 1
    },

    tilesets =
    {
        order = 
        {
            "template",
        },
        type = "set",
        template = 
        {
            type = "string",
            tooltip = "temp"
            --type = "set",
        }
    },

    -- tilesets.
    -- {
    --     {
    --         template = 
    --         {
    --             shape = "rectangle",
    --             edge_data = {},
    --         },
    --         prefabs =
    --         {
    --             -- ["caverns_v"] = 1,
    --         },
    --         floors = 
    --         {
    --             ["floor_fs_grey1b"] = 1,
    --         },
    --         walls =
    --         {
    --             ["fwall_fstone2"] = 1,
    --         },
    --         monsters = 
    --         {
    --             [{
    --                 arch = "salamand",
    --             }] = 0.3,
    --             [{
    --                 arch = "lavagolem",
    --             }] = 0.3,
    --             [{
    --                 arch = "raas",
    --             }] = 0.2,
    --             [{
    --                 arch = "wyvern",
    --                 maxhp = {80, 90},
    --                 exp = 60,
    --                 randomitems =
    --                 {
    --                     "spells_fire;loot;wealth_rich&D20;wealth_special&D10;loot_base&D35;loot_magic&d14;loot_melee&d12",
    --                 },
    --             }] = 0.1,
    --             [{
    --                 arch = "dragon_red",
    --                 exp = 60,
    --                 randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
    --                 maxhp = 100,
    --             }] = 0.1,
    --         },
    --         bosses =
    --         {
    --             [{
    --                 arch = "dragon_skeletal",
    --                 exp = 80,
    --                 reg_f = 1,
    --                 randomitems = "spells_fire;loot;wealth_rich&D50;loot_base&D34;loot_magic&d17;loot_melee&d12",
    --                 maxhp = 180,
    --                 dam = 100,

    --             }] = 1,
    --         },
    --         floordecor =
    --         {
    --         },
    --     },
}