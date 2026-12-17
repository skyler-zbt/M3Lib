#!/usr/bin/env python3
"""Prepare glm from https://github.com/g-truc/glm.git for reference testing."""

from reference_checkout import prepare_reference


if __name__ == "__main__":
    raise SystemExit(prepare_reference(
        "glm",
        "https://github.com/g-truc/glm.git",
        "6f14f4792a0cde5d0cf2c910506724d61cb95834",
        (
            "glm/glm.hpp",
            "glm/ext/matrix_integer.hpp",
            "glm/gtc/quaternion.hpp",
        ),
    ))
