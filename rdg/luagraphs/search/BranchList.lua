local function branchList(graph, node)
    local branches = {}

    for _, neighbor in pairs(graph:adj(node):enumerate()) do
        local bfs = require("luagraphs.search.BreadthFirstSearch").create()
        branches[neighbor:other(node)] = bfs:run(graph, neighbor:other(node), node)
    end

    return branches
end

return branchList