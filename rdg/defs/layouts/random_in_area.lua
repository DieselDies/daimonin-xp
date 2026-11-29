return
{
    order =
    {
        "path_groups"
    },
    path_groups =
    {
        type = "group",
        members =
        {
            {
                name = "main_path",
                tooltip = "Layout generation parameters for rooms directly between the start and end rooms.",
            },
        },
        extras =
        {
            order =
            {
                "area_name",
                "prefer_furthest_walls",
                "allow_same_biome_collision",
                "room_width",
                "room_height",
                "prefabs",
            },
            area_name =
            {
                type = "string",
                tooltip = "Name of the generated area in which to place rooms.",
                default = "",
            },
            prefer_furthest_walls =
            {
                type = "bool",
                tooltip = "Constrain rooms to the outer 25% of the available area toward the walls " ..
                    "farthest from area_start.",
                default = false,
            },
            allow_same_biome_collision =
            {
                type = "bool",
                tooltip = "If checked, rooms may collide with other rooms placed in the same biome.",
                default = false,
            },
            room_width =
            {
                type = "int range",
                tooltip = "The minimum and maximum width of an individual room.",
                default = 12,
                min = 3,
                max = 60,
                increment = 1,
            },
            room_height =
            {
                type = "int range",
                tooltip = "The minimum and maximum height of an individual room.",
                default = 12,
                min = 3,
                max = 60,
                increment = 1,
            },
            prefabs =
            {
                order =
                {
                    "template",
                },
                type = "set",
                key = "filename",
                template =
                {
                    order =
                    {
                        "filename",
                        "generation_chance",
                        "boss_room",
                        "required",
                    },
                    filename =
                    {
                        type = "string",
                        tooltip = "File name of the prefab to be inserted.",
                    },
                    generation_chance =
                    {
                        type = "float",
                        tooltip = "Probability that this room will generate in this path.",
                        default = 0.5,
                        min = 0,
                        max = 1,
                    },
                    boss_room =
                    {
                        type = "bool",
                        tooltip = "Flags this prefab as a boss room. When the last room of the dungeon is generated, " ..
                            "a boss room prefab from the last biome's main path is always used if one exists. " ..
                            "Boss rooms never generate anywhere else.",
                        default = false,
                    },
                    required =
                    {
                        type = "bool",
                        tooltip = "If checked, generation will fail if this prefab cannot be loaded or placed.",
                        default = false,
                    },
                },
            },
        },
    },
}
