local generation_steps = require("generation_steps")
local shaders = require("defs.shaders")

return
{
    order =
    {
        "name",
        "width",
        "height",
        "darkness",
        "biome_split",
        "mob_density",
        "biomes",
        "generation_steps",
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
        max = 576,
        increment = 24,
    },
    height =
    {
        type = "int",
        tooltip = "The height, in tiles, of the dungeon. Must be a multiple of 24.",
        default = 48,
        min = 48,
        max = 576,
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
    biome_split =
    {
        type = "selection",
        name = "biome_split",
        default = "simple_biome_split",
        tooltip = "How the main path length is divided between biomes.",
        options = "defs.biome_splits",
        definition = "defs.biome_splits",
    },
    mob_density = 
    {
        type = "float",
        tooltip = "Probability that any given tile will have a monster on it.",
        default = 0.02,
        min = 0,
        max = 1,
    },
    generation_steps =
    {
        type = "generation steps",
        label = "Generation steps",
        tooltip = "Add, remove, enable, and reorder generation steps. Steps not in the list are not executed.",
        steps = generation_steps,
        shaders = shaders,
    },
    biomes =
    {
        order =
        {
            "template",
        },
        type = "set",
        key = "name",
        template =
        {
            order =
            {
                "name",
                "layout",
                "shape",
                "corridor_width",
                "allow_corridor_intersection",
                "corridor_style",
                "floors",
                "floordecor",
                "walls",
                "monsters",
                "features",
            },
            name =
            {
                type = "string",
                tooltip = "Required name used to identify this biome in generation settings.",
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
                definition = "defs.connections",
                options = "defs.connections",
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
                options = "defs.layouts",
                definition = "defs.layouts",
            },
            shape =
            {
                type = "selection",
                name = "shape",
                default = "rectangle",
                tooltip = "The shape for the walls of rooms in this tileset.",
                options = "defs.shapes",
                definition = "defs.shapes",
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
                type = "set",
                key = "probability",
                tooltip = "Each item is a group of floor decorations with the probability that a floor tile gets a decoration from that group.",
                template =
                {
                    order =
                    {
                        "probability",
                        "decorations",
                    },
                    probability =
                    {
                        type = "int range",
                        tooltip = "Percent chance, per floor tile, that a decoration from this group generates. " ..
                            "The value is picked from this range for each tile.",
                        default = 5,
                        min = 0,
                        max = 100,
                    },
                    decorations =
                    {
                        type = "distribution",
                        tooltip = "Type the object name of the desired floor decoration in the box, then click \"Add\".\n" ..
                            "Adjust the sliders to set the relative density of each floor decoration within this group.",
                        default = 0.0,
                        min = 0,
                        max = 1
                    },
                },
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