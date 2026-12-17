#!/usr/bin/env python3
"""Prepare DirectXMath from https://github.com/microsoft/DirectXMath.git for reference testing."""

from reference_checkout import prepare_reference


if __name__ == "__main__":
    raise SystemExit(prepare_reference(
        "DirectXMath",
        "https://github.com/microsoft/DirectXMath.git",
        "d9639569f69b0c3557ccfeeccca0c84f251555ab",
        (
            "Inc/DirectXMath.h",
            "Inc/DirectXMathVector.inl",
            "Inc/DirectXMathMatrix.inl",
            "Inc/DirectXMathMisc.inl",
            "Inc/DirectXMathConvert.inl",
        ),
    ))
