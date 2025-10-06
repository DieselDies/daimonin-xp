return
{
    order = 
    {
        "name",
        "width",
        "height",
        "darkness",
        "length",
        "decor_density",
        "mob_density",
        "biomes",
    },
    name =
    {
        type = "string", 
        tooltip = "The title of the dungeon.",
    },
    width =
    {
        type = "int",
        tooltip = "The width, in tiles, of the dungeon. Must be a multiple of 24.",
        default = 48,
        min = 48,
        max = 480,
        increment = 24,
    },
    height =
    {
        type = "int",
        tooltip = "The height, in tiles, of the dungeon. Must be a multiple of 24.",
        default = 48,
        min = 48,
        max = 480,
        increment = 24,
    },
    darkness =
    {
        type = "int",
        tooltip = "The ambient light level of the dungeon.",
        default = 3,
        min = 0,
        max = 7,
        increment = 1,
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
    decor_density = 
    {
        type = "float",
        tooltip = "Probability that any given tile will have a decorative object on it.",
        default = 0.05,
        min = 0,
        max = 1,
    },
    mob_density = 
    {
        type = "float",
        tooltip = "Probability that any given tile will have a monster on it.",
        default = 0.02,
        min = 0,
        max = 1,
    },
    biomes =
    {
        order = 
        {
            "template",
        },
        type = "set",
        template = 
        {
            order = 
            {
                "name",
                "room_width",
                "room_height",
                "separation_magnitude_x",
                "separation_magnitude_y",
                "layout",
                "shape",
                "corridor_width",
                "allow_corridor_intersection",
                "corridor_style",
                "floors",
                "floordecor",
                "walls",
                "prefabs",
                "boss_room_templates",
                "monsters",
                "features",
            },
            name =
            {
                type = "string",
                tooltip = "Name of this tileset (only used for organization purposes)",
            },
            room_width =
            {
                type = "int range",
                tooltip = "The minimum and maximum width of an individual room.",
                default = 12,
                min = 3,
                max = 60,
                increment = 1,
            },
            room_height =
            {
                type = "int range",
                tooltip = "The minimum and maximum height of an individual room.",
                default = 12,
                min = 3,
                max = 60,
                increment = 1,
            },
            separation_magnitude_x =
            {
                type = "int range",
                tooltip = "Minimum horizontal distance between room boundaries. A value of -1 will combine the walls of 2 rooms into 1 wall.",
                default = 6,
                min = -1,
                max = 30,
            },
            separation_magnitude_y =
            {
                type = "int range",
                tooltip = "Minimum vertical distance between room boundaries. A value of -1 will combine the walls of 2 rooms into 1 wall.",
                default = 6,
                min = -1,
                max = 30,
            },
            corridor_width =
            {
                type = "int range",
                tooltip = "Maximum and minimum corridor width.",
                default = 6,
                min = 3,
                max = 30,
            },
            corridor_style =
            {
                type = "selection",
                name = "corridor_style",
                default = "direct",
                tooltip = "Which algorithm to use to generate connections between rooms.",
                options =
                {
                    "direct",
                    "monoaxial",
                },
                extras =
                {
                    direct =
                    {
                        order =
                        {
                            "max_offset",
                            "offset_bias",
                        },
                        max_offset =
                        {
                            type = "float",
                            tooltip = "Maximum distance percentage between a room's center and its edges at which a corridor can be generated. A value of 0 will always have centered corridors. Normally this should be between 0 and 1, but if you REALLY want corridors at room edges may be higher.",
                            default = 0.0,
                            min = 0.0,
                            max = 5.0,
                        },
                        offset_bias =
                        {
                            type = "float",
                            tooltip = "A higher offset bias will tend to generate corridors closer to the maximum offset. An offset bias of 0 will tend to generate corridors closer to the centers of rooms. An offset of 0.5 will evenly distribute corridors between the center and the maximum offset.",
                            default = 0.0,
                            min = 0.0,
                            max = 1.0,
                        },
                    },
                    monoaxial =
                    {
                        order =
                        {
                            "max_offset",
                            "offset_bias",
                        },
                        max_offset =
                        {
                            type = "float",
                            tooltip = "Maximum distance percentage between a room's center and its edges at which a corridor can be generated. A value of 0 will always have centered corridors. Normally this should be between 0 and 1, but if you REALLY want corridors at room edges may be higher.",
                            default = 0.0,
                            min = 0.0,
                            max = 5.0,
                        },
                        offset_bias =
                        {
                            type = "float",
                            tooltip = "A higher offset bias will tend to generate corridors closer to the maximum offset. An offset bias of 0 will tend to generate corridors closer to the centers of rooms. An offset of 0.5 will evenly distribute corridors between the center and the maximum offset.",
                            default = 0.0,
                            min = 0.0,
                            max = 1.0,
                        },
                    },
                },
            },
            allow_corridor_intersection =
            {
                type = "bool",
                tooltip = "If unchecked, generation will fail if intersecting corridors are generated.",
                default = false,
            },
            layout =
            {
                type = "selection",
                name = "layout",
                default = "line",
                tooltip = "Which algorithm to use to place rooms along the main path and its branches.",
                options =
                {
                    "line",
                    "spiral",
                },
            },
            shape = 
            {
                type = "selection",
                name = "shape",
                default = "rectangle",
                tooltip = "The shape for the walls of rooms in this tileset.",
                options = 
                {
                    "rectangle",
                    "circle",
                    "ellipse",
                },
                extras =
                {
                    circle = 
                    {
                        order =
                        {
                            "radius_factor",
                            "samples",
                            "noise_weight",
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
                    },
                    ellipse =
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
                    },
                },
            },
            floors =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired floor tile in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each floor tile.",
                default = 0.0,
                min = 0,
                max = 1
            },
            floordecor =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired floor decoration in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each floor decoration.",
                default = 0.0,
                min = 0,
                max = 1
            },
            walls =
            {
                type = "distribution",
                tooltip = "Type the arch of the desired wall in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired density of each wall.",
                default = 0.0,
                min = 0,
                max = 1
            },
            prefabs =
            {
                type = "distribution",
                tooltip = "Type the file name of the desired prefab room in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired probability of each room being generated.",
                default = 0.0,
                min = 0,
                max = 1
            },
            boss_room_templates =
            {
                type = "distribution",
                tooltip = "Type the file name of the desired boss room in the box, then click \"Add\".\n" ..
                    "Adjust the sliders to set the desired probability of each room being generated.",
                default = 0.0,
                min = 0,
                max = 1
            },
            monsters =
            {
                type = "monster distribution",
                tooltip = "Select a monster arch from the dropdown and click \"Add\".\n" ..
                    "Expand the monster's tree to set its generation chance and attributes.",
                objtype = 80,
                default = 0.0,
                min = 0,
                max = 1,
                attributes =
                {
                    order = 
                    {
                        "maxhp",
                        "con",
                        "reg_f",
                        "dam",
                        "wc",
                        "ac",
                        "exp",
                        "speed",
                        "weapon_speed",
                        "maxsp",
                        "pow",
                        "magic",
                        "wis",
                        "deflect_missile",
                        "deflect_castable",
                        "attack_impact",
                        "attack_slash",
                        "attack_cleave",
                        "attack_pierce",
                        "attack_fire",
                        "attack_cold",
                        "attack_electricity",
                        "attack_poison",
                        "attack_acid",
                        "attack_sonic",
                        "attack_channelling",
                        "attack_corruption",
                        "attack_psionic",
                        "attack_light",
                        "attack_shadow",
                        "attack_lifesteal",
                        "attack_aether",
                        "attack_nether",
                        "attack_chaos",
                        "attack_death",
                        "attack_weaponmagic",
                        "attack_godpower",
                        "attack_drain",
                        "attack_depletion",
                        "attack_countermagic",
                        "attack_cancellation",
                        "attack_confusion",
                        "attack_fear",
                        "attack_slow",
                        "attack_paralyze",
                        "attack_snare",
                        "resist_impact",
                        "resist_slash",
                        "resist_cleave",
                        "resist_pierce",
                        "resist_fire",
                        "resist_cold",
                        "resist_electricity",
                        "resist_poison",
                        "resist_acid",
                        "resist_sonic",
                        "resist_channelling",
                        "resist_corruption",
                        "resist_psionic",
                        "resist_light",
                        "resist_shadow",
                        "resist_lifesteal",
                        "resist_aether",
                        "resist_nether",
                        "resist_chaos",
                        "resist_death",
                        "resist_weaponmagic",
                        "resist_godpower",
                        "resist_drain",
                        "resist_depletion",
                        "resist_countermagic",
                        "resist_cancellation",
                        "resist_confusion",
                        "resist_fear",
                        "resist_slow",
                        "resist_paralyze",
                        "resist_snare",
                        "randomitems",
                    },
                    maxhp =
                    {
                        type = "int",
                        min = 1,
                        max = 200,
                        tooltip = "Maximum HP of this monster at level 1.",
                    },
                    con =
                    {
                        type = "int",
                        min = 1,
                        max = 50,
                        tooltip = "Life regeneration rate of this monster.",
                    },
                    reg_f =
                    {
                        type = "int",
                        min = 0,
                        max = 1,
                        tooltip = "Whether this monster regenerates life during combat.",
                    },
                    dam =
                    {
                        type = "int",
                        min = 1,
                        max = 200,
                        tooltip = "Damage dealt by this monster's melee attacks at level 1.",
                    },
                    wc =
                    {
                        type = "int",
                        min = 1,
                        max = 100,
                        tooltip = "Weapon class of this monster.",
                    },
                    ac =
                    {
                        type = "int",
                        min = 1,
                        max = 100,
                        tooltip = "Armour class of this monster.",
                    },
                    exp =
                    {
                        type = "int",
                        min = 1,
                        max = 300,
                        tooltip = "Experience points awarded for defeating this monster at level 1.",
                    },
                    speed =
                    {
                        type = "float",
                        min = -5,
                        max = 5,
                        tooltip = "Speed of this monster. Negative values should normally be used, as negative values randomize the start time so all mobs aren't animated identically.",
                    },
                    weapon_speed =
                    {
                        type = "float",
                        min = 0,
                        max = 5,
                        tooltip = "Cooldown after this monster's melee attack.",
                    },
                    maxsp =
                    {
                        type = "int",
                        min = 0,
                        max = 100,
                        tooltip = "Maximum mana of this monster at level 1.",
                    },
                    pow =
                    {
                        type = "int",
                        min = 0,
                        max = 100,
                        tooltip = "Mana regeneration rate of this monster.",
                    },
                    magic =
                    {
                        type = "int",
                        min = 0,
                        max = 20,
                        tooltip = "Cooldown time (in ticks) after this monster casts a spell. Additive to spell's base cooldown.",
                    },
                    wis =
                    {
                        type = "int",
                        min = 0,
                        max = 20,
                        tooltip = "Vision range of this monster",
                    },
                    deflect_missile =
                    {
                        type = "int",
                        min = 0,
                        max = 100,
                        tooltip = "Percentage of damage deflected by this monster when hit by a missile. 0 means no deflection, 100 means all damage is deflected.",
                    },
                    deflect_castable =
                    {
                        type = "int",
                        min = 0,
                        max = 100,
                        tooltip = "Percentage of damage deflected by this monster when hit by a castable. 0 means no deflection, 100 means all damage is deflected.",
                    },
                    attack_impact =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_slash =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_cleave =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_pierce =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_fire =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_cold =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_electricity =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_poison =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_acid =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_sonic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_channelling =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_corruption =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_psionic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_light =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_shadow =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_lifesteal =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_aether =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_nether =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_chaos =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_death =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_weaponmagic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_godpower =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_drain =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_depletion =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_countermagic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_cancellation =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_confusion =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_fear =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_slow =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_paralyze =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    attack_snare =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_impact =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_slash =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_cleave =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_pierce =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_fire =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_cold =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_electricity =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_poison =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_acid =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_sonic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_channelling =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_corruption =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_psionic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_light =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_shadow =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_lifesteal =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_aether =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_nether =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_chaos =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_death =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_weaponmagic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_godpower =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_drain =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_depletion =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_countermagic =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_cancellation =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_confusion =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_fear =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_slow =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_paralyze =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    resist_snare =
                    {
                        type = "int",
                        min = -100,
                        max = 100,
                    },
                    randomitems =
                    {
                        type = "string",
                        tooltip = "List of items to be randomly selected from when generating loot for this monster. Note that this does not include loot generated by dungeon difficulty, which is handled at runtime. This should be left as default unless you want to generate treasures specific to this dungeon/mob which do not scale with difficulty.\n" ..
                            "Format: \"item1&chance1;item2&chance2;...\"\n" ..
                            "Example: \"spells_fire;loot;wealth_rich&D20;wealth_special&D10;loot_base&D35;loot_magic&d14;loot_melee&d12\"",
                    },
                }
            },
            features =
            {
                type = "feature distribution",
                parameters = 
                {
                    order =
                    {
                        "file_path",
                        "max_generations",
                        "child",
                    },
                    file_path =
                    {
                        type = "string",
                        tooltip = "File path of the feature to be generated.",
                    },
                    child =
                    {
                        type = "feature distribution",
                        parameters =
                        {
                            order =
                            {
                                "file_path",
                            },
                            file_path = 
                            {
                                type = "string",
                                tooltip = "File path of the feature to be generated.",
                            },
                        },
                    },
                    max_generations =
                    {
                        type = "int",
                        tooltip = "Maximum number of times this feature will be generated in this tileset.",
                        default = 1,
                        min = 1,
                        max = 50,
                        increment = 1,
                    }
                }
            },
        },
    },
}