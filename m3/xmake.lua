-- Keep the library's requirements on its target. Public settings are inherited
-- by targets that depend on M3Lib; host architecture and toolchain stay external.
target("M3Lib")
    set_kind("static")
    set_languages("c++26", {public = true})

    -- MinGW libstdc++ needs stdc++exp for std::println, including with Clang.
    -- Let the toolchain select the C++ standard library itself.
    on_config(function (target)
        local clang_mingw_stdcxx = target:is_plat("mingw")
            and target:has_tool("cxx", "clang", "clangxx")
            and target:has_runtime("stdc++_shared", "stdc++_static")
        if target:has_tool("cxx", "gcc", "gxx") or clang_mingw_stdcxx then
            target:add("links", "stdc++exp", {public = true})
        end
    end)

    -- Enable module support for M3Lib's C++ module interface sources.
    set_policy("build.c++.modules", true)
    set_policy("build.c++.modules.std", true)
    set_policy("build.c++.modules.reuse", true)

    add_files("**.cppm", {public = true})
