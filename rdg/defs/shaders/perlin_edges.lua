return
{
    order =
    {
        "min_fill_depth",
        "max_fill_depth",
        "density",
        "noise_scale",
    },
    min_fill_depth =
    {
        type = "int range",
        tooltip = "Range for the minimum Perlin edge fill depth in tiles.",
        default = 1,
        min = 1,
        max = 30,
        increment = 1,
    },
    max_fill_depth =
    {
        type = "int range",
        tooltip = "Range for the maximum Perlin edge fill depth in tiles.",
        default = 5,
        min = 1,
        max = 30,
        increment = 1,
    },
    density =
    {
        type = "float",
        tooltip = "Overall fill density at the area edge.",
        default = 1,
        min = 0,
        max = 1,
    },
    noise_scale =
    {
        type = "float",
        tooltip = "Scale of the Perlin noise pattern. Smaller values make larger clusters.",
        default = 0.1,
        min = 0.01,
        max = 1,
    },
}
