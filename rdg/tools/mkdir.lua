local mkdir = function(dir)
    local dirsep = string.sub(package.config, 1, 1)

    dir = string.gsub(dir, "/", dirsep)
    dir = string.gsub(dir, "\\", dirsep)

    if dirsep == "/" then
        os.execute("mkdir -p " .. dir)
    else
        os.execute("mkdir " .. dir)
    end
end

return mkdir