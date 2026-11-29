return
{
    order =
    {
        "length",
        "boundaries",
    },
    boundaries =
    {
        type = "set",
        key = "connection_source",
        tooltip = "Add one entry for each biome index, in order. Each applies to the transition at the end of that biome; the last entry is unused.",
        template =
        {
            order =
            {
                "connection_source",
            },
            connection_source = require("defs.biome_split_connection_source"),
        },
    },
    length =
    {
        type = "int range",
        tooltip = "A roll between the minimum and maximum values will be the shortest number of rooms from start to end.",
        default = 7,
        min = 1,
        max = 30,
        increment = 1,
    },
}

