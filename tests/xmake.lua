-- C++26 and toolchain-specific link libraries are inherited from M3Lib.
set_policy("build.c++.modules", true)
set_policy("build.c++.modules.std", true)
set_policy("build.c++.modules.reuse", true)
-- Contracts are paused pending the final ISO specification.
-- add_cxflags("-fcontracts", "-fcontract-evaluation-semantic=enforce")

local reference_includes = {
    glm = "third_party/glm",
    directxmath = "third_party/DirectXMath/Inc"
}

local function add_test_support(...)
    add_deps("M3Lib")
    add_files("support/reference_checks.cppm")
    for _, reference in ipairs({...}) do
        add_files("support/" .. reference .. "_reference.cppm")
        add_includedirs(reference_includes[reference])
    end
end

-- Reference suites run in either debug or release.
target("test_reference_checks")
    set_kind("binary")
    set_default(false)
    add_test_support()
    add_files("test_reference_checks.cpp")
    add_tests("reference_checks")

target("test_directxmath")
    set_kind("binary")
    set_default(false)
    add_test_support("directxmath")
    add_files("test_directxmath.cpp")
    add_tests("directxmath")

target("test_matrix")
    set_kind("binary")
    set_default(false)
    add_test_support("glm")
    add_files("test_matrix.cpp")
    add_tests("matrix")

target("test_quaternion")
    set_kind("binary")
    set_default(false)
    add_test_support("glm", "directxmath")
    add_files("test_quaternion.cpp")
    add_tests("quaternion")

for _, name in ipairs({"arithmetic", "common_math", "geometry", "transcendental", "division_output", "inverse"}) do
    target("test_" .. name)
        set_kind("binary")
        set_default(false)
        add_test_support("glm")
        add_files("test_" .. name .. ".cpp")
        add_tests(name)
        if name == "arithmetic" then
            add_tests("matrix-negate-min", {runargs = {"--matrix-negate-min"}})
        elseif name == "common_math" then
            for _, policy in ipairs({"scalar-clamp-reversed", "vector-clamp-reversed", "scalar-abs-min", "vector-abs-min"}) do
                add_tests(policy, {runargs = {"--" .. policy}})
            end
        elseif name == "division_output" then
            for _, policy in ipairs({"vector-bounds", "matrix-column-bounds", "matrix-row-bounds", "vector-negate-min"}) do
                add_tests("policy-" .. policy, {runargs = {"--policy", policy}})
            end
        end
end

-- Performance runs are explicit and serial, separate from parallel correctness tests.
if is_mode("release") then
    target("benchmark_threeway")
        set_kind("binary")
        set_default(false)
        add_test_support("glm", "directxmath")
        add_files("benchmark_threeway.cpp", "support/benchmark_platform.cpp")

    target("benchmark_glm")
        set_kind("binary")
        set_default(false)
        add_test_support("glm")
        add_files("benchmark_glm.cpp", "support/benchmark_platform.cpp")
end
