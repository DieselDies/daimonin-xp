return
{
    order =
    {
        "boundaries",
    },
    boundaries =
    {
        type = "set",
        key = "length",
        tooltip = "Specify the length in rooms of each biome along the dungeon's main path.",
        template =
        {
            order =
            {
                "length",
                "connection_source",
            },
            length =
            {
                type = "int range",
                default = 1,
                min = 1,
                max = 30,
                tooltip = "The length in rooms of this biome index.",
            },
            connection_source = require("defs.biome_split_connection_source"),
        },
    },
}

