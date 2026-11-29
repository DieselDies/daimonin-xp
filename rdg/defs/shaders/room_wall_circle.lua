return
{
    order =
    {
        "biome",
        "radius",
        "start_density",
        "end_density",
    },
    biome =
    {
        type = "string",
        tooltip = "Name of the biome to restrict this shader to. Leave empty to include all biomes.",
        default = "",
    },
    radius =
    {
        type = "int",
        tooltip = "Radius in tiles of the wall circle around each room's center. " ..
            "Wall probability goes from the start density at the center to the end density at the radius.",
        default = 4,
        min = 1,
        max = 30,
    },
    start_density =
    {
        type = "float",
        tooltip = "Wall probability at the center of the circle.",
        default = 1,
        min = 0,
        max = 1,
    },
    end_density =
    {
        type = "float",
        tooltip = "Wall probability at the edge of the circle.",
        default = 0,
        min = 0,
        max = 1,
    },
}
