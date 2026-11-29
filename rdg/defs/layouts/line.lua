return
{
    order =
    {
        "path_groups",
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
            {
                name = "branches",
                tooltip = "Layout generation parameters for rooms along branches which are connected to the main path.\n\nBranches consist of the room connected to a Main Path room, as well as the first sub-room generated for each Branch room.",
            },
            {
                name = "sub_branches",
                tooltip = "Layout generation parameters for rooms connected to Branch rooms which are not part of that branch. These rooms could be considered leaves of the tree.",
            },
        },
        extras =
        {
            order =
            {
                "area_name",
                "room_width",
                "room_height",
                "separation_magnitude_x",
                "separation_magnitude_y",
                "monoaxial_separation",
                "max_branches",
                "start_margin",
                "branch_probability",
                "prefabs",
            },
            area_name =
            {
                type = "string",
                tooltip = "Optional name of a generated area in which to place rooms in this layout.",
                default = "",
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
            separation_magnitude_x =
            {
                type = "int range",
                tooltip = "Minimum horizontal distance between room boundaries. A value of -1 combines the walls of 2 rooms into 1 wall.",
                default = 6,
                min = -1,
                max = 30,
            },
            separation_magnitude_y =
            {
                type = "int range",
                tooltip = "Minimum vertical distance between room boundaries. A value of -1 combines the walls of 2 rooms into 1 wall.",
                default = 6,
                min = -1,
                max = 30,
            },
            monoaxial_separation =
            {
                type = "bool",
                tooltip = "If checked, rooms which are too close together are only separated along the axis with the shortest distance to prevent collision.",
                default = false,
            },
            start_margin =
            {
                type = "int range",
                tooltip = "Distance between the dungeon edge and the first room when this layout has no parent. The room is placed at a random position along a random edge.",
                default = 2,
                min = 0,
                max = 60,
            },
            max_branches =
            {
                type = "int",
                tooltip = "Maximum number of extra connections (other than main path connections) each room can attempt to generate. A biome without dead ends or loops will have this set to 0.",
                default = 1,
                min = 0,
                max = 5,
            },
            branch_probability =
            {
                type = "gaussian",
                default =
                {
                    skew = 0,
                },
                tooltip =
                {
                    tooltip = "A Gaussian distribution which determines how many offshoots each room might have.",
                    skew = "A low skew value will tend to generate fewer offshoot rooms.",
                    min = "The minimum value of the Gaussian distribution. Note that this is not necessarily the minimum number of offshoot rooms.",
                    max = "The maximum value of the Gaussian distribution. Note that this is not necessarily the minimum number of offshoot rooms.",
                    weight = "A lower weight will flatten the distribution such that the skew is less impactful.",
                },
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
