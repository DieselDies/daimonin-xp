return
{
    order =
    {
        "placement_offset",
        "minimize_corridor_length",
        "include_doors",
    },
    include_doors =
    {
        type = "bool",
        default = true,
        tooltip = "Place doors in room walls removed to connect rooms.",
    },
    minimize_corridor_length =
    {
        type = "bool",
        default = false,
        tooltip = "Minimize the length of corridors connecting two rooms. This only affects angled corridors, as direct-connected corridors are already at their shortest.",
    },
    placement_offset =
    {
        type = "gaussian",
        default =
        {
            skew = 0,
        },
        tooltip =
        {
            tooltip = "A Gaussian distribution which determines where corridors will be placed relative to the line formed between the centers of two rooms.",
            skew = "A low skew value tends to generate corridors closer to the center of the room, while a high skew value tends to generate them towards the edges.",
            min = "The minimum offset from the centerline at which to generate corridors.",
            max = "The maximum offset from the centerline at which to generate corridors.",
            weight = "A lower weight flattens the distribution, making the skew less impactful.",
        },
    },
}
