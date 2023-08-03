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
        default = 5,
        min = 0,
        max = 40,
        increment = 5
    },
    separation_magnitude_y =
    {
        type = "int",
        tooltip = "How far apart rooms are on the vertical axis.",
        default = 5,
        min = 0,
        max = 40,
        increment = 5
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
            order = 
            {
                "name",
                "shape",
                "monoaxial_connection",
                "floors",
                "floordecor",
                "walls",
                "prefabs",
                "boss_room_templates",
                "monsters",
                "features",
            },
            name =
            {
                type = "string",
                tooltip = "Name of this tileset (only used for organization purposes)"
            },
            shape = 
            {
                type = "selection",
                name = "shape",
                default = "rectangle",
                tooltip = "The shape for the walls of rooms in this tileset.",
                options = 
                {
                    "rectangle",
                    "circle",
                    "ellipse",
                },
                extras =
                {
                    rectangle = 
                    {
                        order = {},
                    },
                    circle = 
                    {
                        order =
                        {
                            "radius_factor",
                            "samples",
                            "noise_weight",
                        },
                        radius_factor =
                        {
                            type = "float",
                            tooltip = "Size of the room's walls relative to the size of the rectangle containing the room",
                            default = 0.9,
                            min = 0,
                            max = 1
                        },
                        samples =
                        {
                            type = "int",
                            tooltip = "Number of points to connect around the room to form walls",
                            default = 9,
                            min = 3,
                            max = 20
                        },
                        noise_weight =
                        {
                            type = "int",
                            tooltip = "Irregularity of the room's walls",
                            default = 6,
                            min = 3,
                            max = 20
                        },
                    },
                    ellipse =
                    {
                        order =
                        {
                            "radius_factor",
                            "samples",
                            "noise_weight",
                            "focus_weight",
                        },
                        radius_factor =
                        {
                            type = "float",
                            tooltip = "Size of the room's walls relative to the size of the rectangle containing the room",
                            default = 0.9,
                            min = 0,
                            max = 1
                        },
                        samples =
                        {
                            type = "int",
                            tooltip = "Number of points to connect around the room to form walls",
                            default = 9,
                            min = 3,
                            max = 20
                        },
                        noise_weight =
                        {
                            type = "int",
                            tooltip = "Irregularity of the room's walls",
                            default = 6,
                            min = 3,
                            max = 20
                        },
                        focus_weight =
                        {
                            type = "float",
                            tooltip = "Elongation of the ellipse",
                            default = 0.7,
                            min = 0,
                            max = 1
                        },
                    },
                },
            },
            monoaxial_connection =
            {
                type = "bool",
                tooltip = "If checked, connections between rooms will only be made on a single axis.",
                default = false
            },
            floors =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired floor tile in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each floor tile.",
                default = 0.0,
                min = 0,
                max = 1
            },
            floordecor =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired floor decoration in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each floor decoration.",
                default = 0.0,
                min = 0,
                max = 1
            },
            walls =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired wall in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each wall.",
                default = 0.0,
                min = 0,
                max = 1
            },
            prefabs =
            {
                type = "distribution",
                tooltip = "Type the file name of the desired prefab room in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired probability of each room being generated.",
                default = 0.0,
                min = 0,
                max = 1
            },
            boss_room_templates =
            {
                type = "distribution",
                tooltip = "Type the file name of the desired boss room in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired probability of each room being generated.",
                default = 0.0,
                min = 0,
                max = 1
            },
            monsters =
            {
                type = "monster distribution",
                tooltip = "Select a monster (designed in the Mob Creator window) from the dropdown.\n" ..
                    "Adjust the sliders to set the desired probability of each monster being generated.",
                objtype = 80,
                default = 0.0,
                min = 0,
                max = 1,
                attributes =
                {
                    order = 
                    {
                        "maxhp",
                        "randomitems",
                    },
                    maxhp =
                    {
                        type = "int",
                        min = 1,
                        max = 200,
                        tooltip = "Maximum HP of this monster at level 1.",
                    },
                    randomitems =
                    {
                        type = "string",
                        tooltip = "List of items to be randomly selected from when generating loot for this monster.\n" ..
                            "Format: \"item1&chance1;item2&chance2;...\"\n" ..
                            "Example: \"spells_fire;loot;wealth_rich&D20;wealth_special&D10;loot_base&D35;loot_magic&d14;loot_melee&d12\"",
                    },
                }
            },
            features =
            {
                type = "feature distribution",
                parameters = 
                {
                    order =
                    {
                        "file_path",
                        "max_generations",
                        "child",
                    },
                    file_path =
                    {
                        type = "string",
                        tooltip = "File path of the feature to be generated.",
                    },
                    child =
                    {
                        type = "feature distribution",
                        parameters =
                        {
                            order =
                            {
                                "file_path",
                            },
                            file_path = 
                            {
                                type = "string",
                                tooltip = "File path of the feature to be generated.",
                            },
                        },
                    },
                    max_generations =
                    {
                        type = "int",
                        tooltip = "Maximum number of times this feature will be generated in this tileset.",
                        default = 1,
                        min = 1,
                        max = 50,
                        increment = 1,
                    }
                }
            },
        },
    },
}