return
{
    {
        name = "biome_split",
        label = "Biome split",
        failure = "Biome split failed.",
        run = function(dungeon)
            return dungeon:BiomeSplit()
        end,
    },
    {
        name = "generate_areas",
        label = "Generate areas",
        failure = "Area generation failed.",
        params =
        {
            order =
            {
                "areas",
            },
            areas =
            {
                order =
                {
                    "template",
                },
                type = "set",
                key = "name",
                tooltip = "Named areas are randomly positioned within the dungeon. Layouts can link to these areas.",
                template =
                {
                    order =
                    {
                        "name",
                        "width",
                        "height",
                    },
                    name =
                    {
                        type = "string",
                        tooltip = "Name used by layouts to link to this area.",
                    },
                    width =
                    {
                        type = "int range",
                        tooltip = "Minimum and maximum width of this area.",
                        default = 30,
                        min = 30,
                        max = 400,
                        increment = 10,
                    },
                    height =
                    {
                        type = "int range",
                        tooltip = "Minimum and maximum height of this area.",
                        default = 30,
                        min = 30,
                        max = 400,
                        increment = 10,
                    },
                },
            },
        },
        run = function(dungeon, step)
            return dungeon:GenerateAreas(step.params)
        end,
    },
    {
        name = "shader",
        label = "Shader",
        failure = "Shader failed.",
        supports_shader = true,
        run = function(dungeon, step)
            return dungeon:ApplyShaders(step)
        end,
    },
    {
        name = "load_features",
        label = "Load features",
        run = function(dungeon)
            return dungeon:LoadFeatures()
        end,
    },
    {
        name = "load_prefab_rooms",
        label = "Load prefab rooms",
        failure = "Required prefab room selection failed.",
        run = function(dungeon)
            return dungeon:LoadPrefabRooms()
        end,
    },
    {
        name = "generate_main_path",
        label = "Generate main path",
        failure = "Room generation failed.",
        run = function(dungeon)
            return dungeon:GenerateMainPath()
        end,
    },
    {
        name = "generate_branches",
        label = "Generate branches",
        failure = "A required prefab room could not be placed.",
        run = function(dungeon)
            return dungeon:GenerateBranches()
        end,
    },
    {
        name = "align_to_origin",
        label = "Align to origin",
        failure = "Attempted to generate a dungeon larger than maximum dimensions.",
        run = function(dungeon)
            if dungeon.delay_alignment then
                return true
            end

            return dungeon:AlignToOrigin()
        end,
    },
    {
        name = "place_rooms",
        label = "Place rooms",
        failure = "Room placement failed.",
        run = function(dungeon)
            return dungeon:PlaceRooms()
        end,
    },
    {
        name = "fill_floors",
        label = "Fill floors",
        run = function(dungeon)
            return dungeon:FillFloors()
        end,
    },
    {
        name = "connect_rooms",
        label = "Connect rooms",
        failure = "Room connection failed.",
        run = function(dungeon)
            return dungeon:ConnectRooms()
        end,
    },
    {
        name = "decorate",
        label = "Decorate",
        run = function(dungeon)
            return dungeon:Decorate()
        end,
    },
    {
        name = "add_features",
        label = "Add features",
        failure = "Feature addition failed.",
        run = function(dungeon)
            return dungeon:AddFeatures()
        end,
    },
    {
        name = "populate_mobs",
        label = "Populate mobs",
        run = function(dungeon)
            return dungeon:PopulateMobs()
        end,
    },
    {
        name = "verify_paths",
        label = "Verify paths",
        failure = "A* validation failed.",
        run = function(dungeon)
            return dungeon:VerifyPaths()
        end,
    },
}
