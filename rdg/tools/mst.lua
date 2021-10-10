-- https://github.com/asundheim/lua_minimum_spanning_tree

local Delaunay = require("tools.delaunay")

local mst = {}
function mst.tree(points, edges, loop_weight)
  vertices = {points[1]}
  tree = {}
  loop_weight = loop_weight or 0
  
  while #vertices ~= #points do
    ln = 10000
    temp1 = nil
    temp2 = nil
    for i = 1, #vertices do
      for p = 1, #points do
        if doesexist(vertices,points[p])==false then
            if points[p]:dist(vertices[i])<ln and edgeSame(Delaunay.Edge(points[p],vertices[i]),edges) then
              ln = points[p]:dist(vertices[i])
              temp1 = points[p]
              temp2 = vertices[i]
            end
          end
        end
      end

      table.insert(vertices,temp1)
      table.insert(tree, Delaunay.Edge(temp1,temp2))
    end
    
    for i = 1, #edges do
      f = math.random(1,#edges)
      if edgeSame(edges[f],tree) == false and math.random() < loop_weight then
        table.insert(tree,edges[f])
      end
    end

    --for i = 1,#tree do
      --print(tree[i][1],tree[i][2],tree[i][3],tree[i][4])
    --end
    return tree
end
function dist(x1,y1,x2,y2)
  return math.sqrt(math.pow(math.abs(x2-x1),2)+math.pow(math.abs(y2-y1),2))
end

function same(x1,y1,x2,y2,edg)
  for i = 1,#edg do
    if (x1==edg[i][1] and y1 == edg[i][2] and x2 == edg[i][3] and y2 == edg[i][4]) or (x2 == edg[i][1] and y2 == edg[i][2] and x1 == edg[i][3] and y1 == edg[i][4]) then
      return true
    end
  end
  return false
end

function doesexist(tab, val)
    for i=1,#tab do
        if val == tab[i] then
            return true
        end
    end
    return false
end

function edgeSame(a,b)
    for i=1,#b do
      if a:same(b[i]) then
        return true
      end
    end
    return false
  end

return mst