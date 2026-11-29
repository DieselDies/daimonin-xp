return
{
    order =
    {
        "biome",
        "radius",
        "count",
    },
    biome =
    {
        type = "int",
        tooltip = "Number of the biome whose last room has (some of) its walls removed.",
        default = 1,
        min = 1,
        max = 20,
    },
    radius =
    {
        type = "int",
        tooltip = "Radius in tiles of each circle in which walls are erased.",
        default = 4,
        min = 1,
        max = 30,
    },
    count =
    {
        type = "int",
        tooltip = "Number of circles to erase walls from. Each circle is centered on a random point within the room.",
        default = 3,
        min = 1,
        max = 50,
    },
}
