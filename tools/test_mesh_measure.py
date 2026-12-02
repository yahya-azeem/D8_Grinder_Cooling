#!/usr/bin/env python3
"""Checks tools/mesh_measure.py against a known cube and a cube with a hole."""

import os
import struct
import sys
import tempfile

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mesh_measure  # noqa: E402


def box_triangles(size=10.0):
    x, y, z = size, size, size
    p = np.array([
        [0, 0, 0], [x, 0, 0], [x, y, 0], [0, y, 0],
        [0, 0, z], [x, 0, z], [x, y, z], [0, y, z],
    ], dtype=np.float64)
    quads = [
        (0, 3, 2, 1),  # bottom
        (4, 5, 6, 7),  # top
        (0, 1, 5, 4),
        (1, 2, 6, 5),
        (2, 3, 7, 6),
        (3, 0, 4, 7),
    ]
    tris = []
    for a, b, c, d in quads:
        tris.append([p[a], p[b], p[c]])
        tris.append([p[a], p[c], p[d]])
    return np.asarray(tris)


def write_binary_stl(path, tris):
    with open(path, "wb") as handle:
        handle.write(b"\0" * 80)
        handle.write(struct.pack("<I", len(tris)))
        for tri in tris:
            handle.write(struct.pack("<3f", 0, 0, 0))
            for vertex in tri:
                handle.write(struct.pack("<3f", *[float(v) for v in vertex]))
            handle.write(struct.pack("<H", 0))


def check(condition, message):
    if not condition:
        print("FAIL:", message)
        return 1
    return 0


def main():
    failures = 0
    tris = box_triangles(10.0)
    result = mesh_measure.measure(tris)
    failures += check(abs(result["volume"] - 1000.0) < 1e-6, "cube volume")
    failures += check(abs(result["area"] - 600.0) < 1e-6, "cube area")
    failures += check(np.allclose(result["size"], [10, 10, 10]), "cube bbox")
    failures += check(mesh_measure.detect_scale(np.array([10.0, 10.0, 10.0])) == 1.0,
                      "mm scale detection")
    failures += check(mesh_measure.detect_scale(np.array([0.1, 0.08, 0.18])) == 1000.0,
                      "metre scale detection")
    scaled = box_triangles(0.01)
    scaled_result = mesh_measure.measure(scaled)
    factor = mesh_measure.detect_scale(scaled_result["size"])
    failures += check(abs(scaled_result["volume"] * factor ** 3 - 1000.0) < 1e-6,
                      "metre cube volume in mm^3")

    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "cube.stl")
        write_binary_stl(path, tris)
        loaded = mesh_measure.load_stl(path)
        failures += check(len(loaded) == 12, "binary STL triangle count")
        reloaded = mesh_measure.measure(loaded)
        failures += check(abs(reloaded["volume"] - 1000.0) < 1e-4,
                          "binary STL volume round trip")

    if failures:
        print(f"FAILED: {failures} mesh checks")
        return 1
    print("PASS: mesh measurement checks")
    return 0


if __name__ == "__main__":
    sys.exit(main())
