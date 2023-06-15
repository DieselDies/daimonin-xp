return
{
    order =
    {
        "monsters",
    },
    monsters =
    {
        order = 
        {
            "entries",
            "template",
        },
        type = "set",
        entries = {},
        template = 
        {
            order =
            {
                "arch",
                "name",
                "maxhp",
                "item_quality",
                "dam",
                "ac",
                "exp",
                "speed",
                "maxsp",
                "wc",
                "level",
                "con",
                "randomitems",
            },
            arch = 
            {
                type = "archetype",
                default = "<none>",
                objtype = 80,
                tooltip = "The arch of the monster."
            },
            name =
            {
                type = "string",
                tooltip = "The name of the monster."
            },
            maxhp =
            {
                type = "string",
                tooltip = "The maximum health of the monster at level 1. The server will calculate the actual health based on the monster's level if auto-scaling is used.",
            },
            item_quality =
            {
                type = "string",
                tooltip = "Monster's level color to use for auto-scaling. Lower numbers correlate with weaker monsters relative to map level.",
            },
            dam =
            {
                type = "string",
                tooltip = "The damage the monster does at level 1. The server will calculate the actual damage based on the monster's level if auto-scaling is used.",
            },
            ac =
            {
                type = "string",
                tooltip = "The armor class of the monster at level 1. The server will calculate the actual armor class based on the monster's level if auto-scaling is used.",
            },
            exp =
            {
                type = "string",
                tooltip = "The experience the monster gives at level 1. The server will calculate the actual experience based on the monster's level if auto-scaling is used.",
            },
            speed =
            {
                type = "string",
                tooltip = "The speed of the monster. Negative values will randomize the monster's remaining action cooldown. Higher magnitudes are faster.",
            },
            maxsp =
            {
                type = "string",
                tooltip = "The maximum spell points of the monster at level 1. The server will calculate the actual spell points based on the monster's level if auto-scaling is used.",
            },
            wc =
            {
                type = "string",
                tooltip = "The weapon class of the monster at level 1. The server will calculate the actual weapon class based on the monster's level if auto-scaling is used.",
            },
            level =
            {
                type = "string",
                tooltip = "The level of the monster. If this is specified, auto-scaling will be disabled.",
            },
            con =
            {
                type = "string",
                tooltip = "The monster's health regeneration rate.",
            },
            randomitems =
            {
                type = "string",
                tooltip = "The distribution of items the monster will drop when killed.",
            },
        }
    }    
}