set_xmakever("3.0.0")

includes("lib/commonlibsse-ng")

set_config("commonlib_ini", true)
-- pinned to the simpleini CommonLib builds REX with, since the plugin and the tests include SimpleIni.h too
add_requires("simpleini v4.25", "doctest 2.5.3")

set_project("DeathOfSkills")
set_version("1.0.0")
set_license("GPL-3.0-only")

set_languages("c++23")
set_warnings("allextra")

add_rules("mode.debug", "mode.releasedbg")
set_defaultmode("releasedbg")
add_rules("plugin.vsxmake.autoupdate")

target("DeathOfSkills")
    add_rules("commonlibsse-ng.plugin", {
        name = "DeathOfSkills",
        author = "Ultimersiv",
        description = "Death alternative that costs skill progress instead of your life."
    })

    add_files("src/**.cpp")
    add_headerfiles("src/**.h")
    add_includedirs("src")
    add_includedirs("lib/skse-menu-framework")
    add_packages("simpleini")
    set_pcxxheader("src/pch.h")

    add_installfiles("release/DeathOfSkills.ini", {prefixdir = "SKSE/Plugins"})
    add_installfiles("release/DeathOfSkills_KID.ini")
    add_installfiles("release/Interface/Translations/*.txt", {prefixdir = "Interface/Translations"})
    add_installfiles("release/DeathOfSkills_Lore_ENGLISH.txt", "release/DeathOfSkills_Quiz_ENGLISH.txt",
                     {prefixdir = "SKSE/Plugins/DeathOfSkills"})
    -- a LICENSE at the top of Data clashes with every other mod that ships one
    add_installfiles("LICENSE", {prefixdir = "SKSE/Plugins/DeathOfSkills"})

target("tests")
    set_kind("binary")
    set_default(false)
    add_files("tests/*.cpp")
    add_files("src/ini-overrides.cpp", "src/skill-loss.cpp", "src/skill-progress.cpp", "src/streak.cpp",
              "src/recovery-timeline.cpp", "src/health-math.cpp", "src/enemy-rules.cpp", "src/stress-math.cpp",
              "src/gold-loss.cpp", "src/fall-tracker.cpp", "src/notification-text.cpp", "src/translation.cpp",
              "src/dragon-souls.cpp", "src/lore.cpp", "src/death-story.cpp", "src/quiz.cpp")
    add_includedirs("src")
    add_defines("NOMINMAX", "WIN32_LEAN_AND_MEAN")
    add_packages("simpleini", "doctest")
    -- the translation test reads the shipped English file
    set_rundir("$(projectdir)")
    add_tests("default")
