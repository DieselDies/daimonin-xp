return 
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
}
