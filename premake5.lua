workspace "cppcli"
    location "build"
    architecture "x86_64"
    configurations { "Debug", "Release" }
    language "C++"
    cppdialect "C++23"
    targetdir "build/bin/%{cfg.buildcfg}"
    objdir "build/obj/%{cfg.buildcfg}"

    filter "configurations:Debug"
        symbols "On"
        runtime "Debug"

    filter "configurations:Release"
        optimize "On"
        runtime "Release"

project "cppcli"
    kind "ConsoleApp"
    files { "src/**.cpp" }
    includedirs { "src" }

    filter "system:linux or system:macosx"
        buildoptions { "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wsign-conversion" }

    filter "system:windows"
        warnings "Extra"
