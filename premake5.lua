workspace "cppcli"
    location "build"
    configurations { "Debug", "Release" }
    language "C++"
    cppdialect "C++23"
    targetdir "build/bin/%{cfg.buildcfg}"
    objdir "build/obj/%{prj.name}/%{cfg.buildcfg}"

    filter "configurations:Debug"
        symbols "On"
        runtime "Debug"

    filter "configurations:Release"
        optimize "On"
        runtime "Release"

    filter "system:linux or system:macosx"
        buildoptions { "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wsign-conversion" }

    filter "system:windows"
        warnings "Extra"

    filter {}

project "cppcli-core"
    kind "StaticLib"
    files { "core/src/**.cpp", "core/src/**.hpp", "core/include/**.hpp" }
    includedirs { "core/include" }

project "cppcli"
    kind "ConsoleApp"
    files { "cli/src/**.cpp" }
    includedirs { "core/include" }
    links { "cppcli-core", "yaml-cpp", "pugixml" }

project "cppcli-tests"
    kind "ConsoleApp"
    files { "tests/**.cpp" }
    includedirs { "core/include" }
    links { "cppcli-core", "yaml-cpp", "pugixml" }
