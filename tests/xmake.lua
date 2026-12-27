-- Match M3Lib's language mode explicitly. Otherwise Xmake can prepend a
-- C++20 default to the inherited C++26 flag and rebuild every module per test.
set_languages("c++26")
set_policy("build.c++.modules", true)
set_policy("build.c++.modules.std", true)
set_policy("build.c++.modules.reuse", true)

local reference_includes = {
    glm = "third_party/glm",
    directxmath = "third_party/DirectXMath/Inc"
}

local function add_test_support(...)
    add_deps("M3Lib")
    -- MinGW GCC 16 emits duplicate std::format symbols from separate -O0
    -- importers. Keep debug info and limit optimization to the test adapters.
    if is_mode("debug") and is_plat("windows", "mingw") then
        on_config(function (target)
            if target:has_tool("cxx", "gcc", "gxx") then
                for _, file in ipairs(target:sourcefiles()) do
                    if path.extension(file) == ".cppm" then
                        target:fileconfig_add(file, {cxxflags = "-O1"})
                    end
                end
            end
        end)
    end
    add_files("support/reference_checks.cppm")
    for _, reference in ipairs({...}) do
        add_files("support/" .. reference .. "_reference.cppm")
        add_includedirs(reference_includes[reference])
    end
end

-- Compile each public entry point without the root module or test adapters.
for _, name in ipairs({"vector", "matrix", "quaternion", "math"}) do
    target("test_import_" .. name)
        set_kind("binary")
        set_default(false)
        add_deps("M3Lib")
        add_files("imports/test_import_" .. name .. ".cpp")
        add_tests("import_" .. name, {group = "regular"})
end

-- Reference suites run in either debug or release.
local function regression(name, ...)
    target("test_" .. name)
        set_kind("binary")
        set_default(false)
        add_test_support(...)
        add_files("regression/test_" .. name .. ".cpp")
        add_tests(name, {group = "regular"})
end

regression("reference_checks")
regression("directxmath", "directxmath")
regression("quaternion", "glm", "directxmath")
for _, name in ipairs({"matrix", "geometry", "transcendental", "inverse"}) do
    regression(name, "glm")
end

regression("arithmetic", "glm")
    add_tests("matrix-negate-min", {group = "guards", runargs = {"--matrix-negate-min"}})

regression("common_math", "glm")
    for _, policy in ipairs({"scalar-clamp-reversed", "vector-clamp-reversed", "scalar-abs-min", "vector-abs-min"}) do
        add_tests(policy, {group = "guards", runargs = {"--" .. policy}})
    end

regression("division_output", "glm")
    for _, policy in ipairs({"vector-null", "matrix-null", "vector-bounds", "matrix-column-bounds", "matrix-row-bounds", "vector-negate-min"}) do
        add_tests("policy-" .. policy, {group = "guards", runargs = {"--policy", policy}})
    end

-- Performance runs are explicit and serial, separate from parallel correctness tests.
local function benchmark(name, ...)
    target("benchmark_" .. name)
        set_kind("binary")
        set_default(false)
        add_test_support(...)
        if is_plat("windows", "mingw") then
            add_defines("M3_BENCH_WINDOWS")
        elseif is_plat("linux") then
            add_defines("M3_BENCH_LINUX")
        end
        add_files("benchmarks/benchmark_" .. name .. ".cpp", "benchmarks/benchmark_platform.cpp")
end

if is_mode("release") then
    benchmark("glm", "glm")
    benchmark("threeway", "glm", "directxmath")
end
