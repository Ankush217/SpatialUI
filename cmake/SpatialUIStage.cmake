# Two app targets can share one output folder in a parallel build.
file(MAKE_DIRECTORY "${destination}")
file(LOCK "${destination}/.spatialui-assets.lock" GUARD PROCESS TIMEOUT 60)
file(COPY "${source}/" DESTINATION "${destination}")
