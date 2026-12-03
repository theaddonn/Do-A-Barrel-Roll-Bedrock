add_rules("mode.debug", "mode.release")
set_project("DoABarrelRoll")
set_languages("c++20")
set_allowedplats("windows", "android")
set_allowedarchs("windows|x64", "android|arm64-v8a")

-- The mod version of every build. A release is <mod_version>-mc<game version>; the game version is set per
-- platform in xmake/levilamina.lua and xmake/android.lua, because the two currently target different ones.
-- tooth.json and CHANGELOG.md carry the Windows version too, keep them in step.
mod_version = "0.2.0"

option("target_type")
    set_default("client")
    set_showmenu(true)
    set_values("client", "server")
option_end()

if is_plat("android") then
    includes("xmake/android.lua")
elseif is_plat("windows") then
    includes("xmake/levilamina.lua")
end
