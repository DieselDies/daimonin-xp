return 
{
    order =
    {
        "placement_offset",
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
