return
{
    order =
    {
        "length",
        "start_density",
    },
    length =
    {
        type = "int",
        tooltip = "Number of tiles over which wall fill fades from the starting density to 0%.",
        default = 5,
        min = 1,
        max = 30,
    },
    start_density =
    {
        type = "int range",
        tooltip = "Starting wall fill probability at the area boundary, as a percentage.",
        default = 100,
        min = 0,
        max = 100,
        increment = 1,
    },
}
