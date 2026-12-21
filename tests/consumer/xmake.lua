-- Build as a separate project so only M3Lib's public settings reach the app.
add_rules("mode.debug", "mode.release")
includes("../../m3")

target("m3_consumer")
    set_kind("binary")
    add_deps("M3Lib")
    -- Xmake's module rule checks local languages before applying dependencies.
    -- Use the public requirement here so it won't insert a conflicting C++20.
    after_load(function (target)
        local languages = target:dep("M3Lib"):get("languages", {interface = true})
        assert(table.contains(table.wrap(languages), "c++26"), "M3Lib must export C++26")
        target:set("languages", languages)
    end)
    add_files("main.cpp")
    add_tests("readme", {trim_output = true, plain = true, pass_outputs = "14"})
