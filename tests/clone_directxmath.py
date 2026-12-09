#!/usr/bin/env python3
"""Prepare DirectXMath from https://github.com/microsoft/DirectXMath.git for reference testing."""

from reference_checkout import prepare_reference


if __name__ == "__main__":
    raise SystemExit(prepare_reference("DirectXMath", "https://github.com/microsoft/DirectXMath.git", "main"))

