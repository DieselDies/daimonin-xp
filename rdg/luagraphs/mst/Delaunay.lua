

local Delaunay = {}
Delaunay.__index = Delaunay

function Delaunay:run(G)
    local vertices = G:vertices()
    local nvertices = G:vertexCount()
    assert(#vertices > 2, "Cannot triangulate, needs more than 3 vertices")

    if nvertices == 3 then
      return {Triangle(unpack(vertices))}
    end
  
    local trmax = nvertices * 4
  
    local minX, minY = vertices[1].x, vertices[1].y
    local maxX, maxY = minX, minY
  
    for i = 1, g:vertexCount() do
      local vertex = vertices[i]
      vertex.id = i
      if vertex.x < minX then minX = vertex.x end
      if vertex.y < minY then minY = vertex.y end
      if vertex.x > maxX then maxX = vertex.x end
      if vertex.y > maxY then maxY = vertex.y end
    end
  
      local convex_mult = Delaunay.convexMultiplier
    local dx, dy = (maxX - minX) * convex_mult, (maxY - minY) * convex_mult
    local deltaMax = max(dx, dy)
    local midx, midy = (minX + maxX) * 0.5, (minY + maxY) * 0.5
  
    local p1 = Point(midx - 2 * deltaMax, midy - deltaMax)
    local p2 = Point(midx, midy + 2 * deltaMax)
    local p3 = Point(midx + 2 * deltaMax, midy - deltaMax)
    p1.id, p2.id, p3.id = nvertices + 1, nvertices + 2, nvertices + 3
    vertices[p1.id] = p1
    vertices[p2.id] = p2
    vertices[p3.id] = p3
  
    local triangles = {}
    triangles[#triangles + 1] = Triangle(vertices[nvertices + 1],
                                         vertices[nvertices + 2],
                                         vertices[nvertices + 3]
                                )
  
    for i = 1, nvertices do
    
      local edges = {}
      local ntriangles = #triangles
  
      for j = #triangles, 1, -1 do
        local curTriangle = triangles[j]
        if curTriangle:inCircumCircle(vertices[i]) then
          edges[#edges + 1] = curTriangle.e1
          edges[#edges + 1] = curTriangle.e2
          edges[#edges + 1] = curTriangle.e3
          remove(triangles, j)
        end
      end
  
      for j = #edges - 1, 1, -1 do
        for k = #edges, j + 1, -1 do
          if edges[j] and edges[k] and edges[j]:same(edges[k]) then
            remove(edges, j)
            remove(edges, k-1)
          end
        end
      end
  
      for j = 1, #edges do
        local n = #triangles
        assert(n <= trmax, "Generated more than needed triangles")
        triangles[n + 1] = Triangle(edges[j].p1, edges[j].p2, vertices[i])
      end
     
    end
  
    for i = #triangles, 1, -1 do
      local triangle = triangles[i]
      if (triangle.p1.id > nvertices or 
          triangle.p2.id > nvertices or 
          triangle.p3.id > nvertices) then
        remove(triangles, i)
      end
    end
  
    for _ = 1,3 do remove(vertices) end
  
    return triangles
  
  end

  return Delaunay