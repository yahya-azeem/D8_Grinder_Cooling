#!/usr/bin/env python3
"""Measure an exported mesh (STL or OBJ) and print the numbers the cooling
model needs.

OnShape export: right-click the part -> Export -> STL (units: mm).

Usage:
    python3 tools/mesh_measure.py path/to/part.stl
"""

import struct
import sys

import numpy as np


def load_stl(path):
    with open(path, "rb") as handle:
        data = handle.read()

    # Binary STL: 80-byte header, uint32 triangle count, 50 bytes per triangle.
    if len(data) >= 84:
        count = struct.unpack_from("<I", data, 80)[0]
        if 84 + count * 50 == len(data):
            tris = np.frombuffer(data, dtype=np.uint8, offset=84)
            tris = tris.reshape(count, 50)[:, 12:48].copy()
            tris = tris.view("<f4").reshape(count, 3, 3)
            return tris.astype(np.float64)

    # ASCII STL
    text = data.decode("ascii", errors="ignore")
    coords = []
    for line in text.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[0].lower() == "vertex":
            coords.append([float(parts[1]), float(parts[2]), float(parts[3])])
    if not coords or len(coords) % 3 != 0:
        raise ValueError("not a valid STL file")
    return np.asarray(coords, dtype=np.float64).reshape(-1, 3, 3)


def load_obj(path):
    vertices = []
    faces = []
    with open(path, "r", errors="ignore") as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "v" and len(parts) >= 4:
                vertices.append([float(parts[1]), float(parts[2]), float(parts[3])])
            elif parts[0] == "f" and len(parts) >= 4:
                indices = []
                for token in parts[1:]:
                    index = int(token.split("/")[0])
                    indices.append(index - 1 if index > 0 else index)
                # Fan-triangulate polygons.
                for i in range(1, len(indices) - 1):
                    faces.append([indices[0], indices[i], indices[i + 1]])
    if not vertices or not faces:
        raise ValueError("not a valid OBJ file")
    verts = np.asarray(vertices, dtype=np.float64)
    return verts[np.asarray(faces)]


def load_mesh(path):
    if path.lower().endswith(".obj"):
        return load_obj(path)
    return load_stl(path)


def measure(tris):
    """Returns dict with bbox, volume and surface area (mesh units)."""
    flat = tris.reshape(-1, 3)
    lo = flat.min(axis=0)
    hi = flat.max(axis=0)

    v0, v1, v2 = tris[:, 0], tris[:, 1], tris[:, 2]
    volume = float(np.sum(np.einsum("ij,ij->i", v0, np.cross(v1, v2))) / 6.0)
    area = float(np.sum(np.linalg.norm(np.cross(v1 - v0, v2 - v0), axis=1)) / 2.0)

    return {
        "triangles": int(len(tris)),
        "bbox_min": lo,
        "bbox_max": hi,
        "size": hi - lo,
        "volume": abs(volume),
        "area": area,
    }


def detect_scale(size):
    """OnShape sometimes exports metres. Returns mm-per-unit."""
    longest = float(np.max(size))
    if longest <= 2.0:      # a 2 m part would be unusual; treat as metres
        return 1000.0
    return 1.0              # assume millimetres


def main(argv):
    if len(argv) != 2:
        print(__doc__.strip())
        return 1

    tris = load_mesh(argv[1])
    result = measure(tris)
    scale = detect_scale(result["size"])
    size = result["size"] * scale
    volume_mm3 = result["volume"] * scale ** 3
    area_mm2 = result["area"] * scale ** 2

    print(f"File        : {argv[1]}")
    print(f"Triangles   : {result['triangles']}")
    if scale != 1.0:
        print("Units       : metres (converted to mm)")
    print("Bounding box: "
          f"{size[0]:.2f} x {size[1]:.2f} x {size[2]:.2f} mm")
    print(f"Solid volume: {volume_mm3:.1f} mm^3 "
          f"({volume_mm3 / 1000.0:.2f} cm^3)")
    print(f"Surface area: {area_mm2:.1f} mm^2 "
          f"({area_mm2 / 100.0:.2f} cm^2)")

    box_volume = float(np.prod(size))
    if box_volume > 0:
        print(f"Bounding-box volume: {box_volume:.1f} mm^3 "
              f"({box_volume / 1000.0:.2f} cm^3)")
        print("If the part is a closed shell, internal air volume is roughly "
              f"bbox - solid = {(box_volume - volume_mm3) / 1000.0:.1f} cm^3")
    print("\nNext: enter the internal air volume and the total vent area "
          "(OnShape Measure, select all openings) into TestCases.h,")
    print("or try: ./build/simulate --volume <cm3> --vents <cm2> --fan <lpm>")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
