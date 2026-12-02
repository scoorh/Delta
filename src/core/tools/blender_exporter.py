"""Export .mesh assets from Blender's text editor or background mode."""

import argparse
import struct
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

import bmesh
import bpy


HEADER = struct.Struct("<5I")
POSITION = struct.Struct("<3f")
ATTRIBUTES = struct.Struct("<4h")  # Octahedral normal XY, then UV, both SNORM16.
INDEX = struct.Struct("<H")


def to_engine_space(vector):
    # Blender +Z up and -Y forward become engine +Y up and -Z forward.
    x, y, z = vector
    return -x, z, y


def encode_octahedral_normal(normal):
    x, y, z = normal
    scale = abs(x) + abs(y) + abs(z)
    if scale == 0.0:
        return 0.0, 0.0
    x /= scale
    y /= scale
    if z < 0.0:
        return (
            (1.0 - abs(y)) * (1.0 if x >= 0.0 else -1.0),
            (1.0 - abs(x)) * (1.0 if y >= 0.0 else -1.0),
        )
    return x, y


def quantize_snorm16(value):
    return round(max(-1.0, min(value, 1.0)) * 32767)


def pack_attributes(normal, uv):
    x, y = encode_octahedral_normal(normal)
    u, v = uv
    return ATTRIBUTES.pack(quantize_snorm16(x), quantize_snorm16(y), quantize_snorm16(u), quantize_snorm16(v))


def collect_geometry(mesh):
    # Keep the original triangulation without editing the object's mesh datablock.
    bm = bmesh.new()
    try:
        bm.from_mesh(mesh)
        bmesh.ops.triangulate(bm, faces=bm.faces[:])
        bm.to_mesh(mesh)
    finally:
        bm.free()
    mesh.calc_loop_triangles()

    vertices = []
    indices = []
    vertex_map = {}
    uv_layer = mesh.uv_layers.active

    for triangle in mesh.loop_triangles:
        for loop_index in triangle.loops:
            loop = mesh.loops[loop_index]
            position = tuple(mesh.vertices[loop.vertex_index].co)
            normal = tuple(loop.normal)
            uv = tuple(uv_layer.data[loop_index].uv) if uv_layer else (0.0, 0.0)
            key = (position, normal, uv)

            if key not in vertex_map:
                vertex_map[key] = len(vertices)
                vertices.append(key)

            indices.append(vertex_map[key])

    return vertices, indices


def write_mesh(obj, destination):
    mesh = obj.data.copy()
    try:
        vertices, indices = collect_geometry(mesh)
    finally:
        bpy.data.meshes.remove(mesh)

    if len(vertices) > 65536:
        raise ValueError(f"{obj.name!r} has {len(vertices)} exported vertices, exceeding the 16-bit index limit")

    with destination.open("wb") as output:
        output.write(HEADER.pack(len(vertices), len(indices), POSITION.size, ATTRIBUTES.size, INDEX.size))
        output.write(b"".join(POSITION.pack(*to_engine_space(position)) for position, _, _ in vertices))
        output.write(b"".join(pack_attributes(to_engine_space(normal), uv) for _, normal, uv in vertices))
        output.write(b"".join(INDEX.pack(index) for index in indices))


def export_objects(objects, output_dir, exported, source):
    print(f"-- {source.as_posix()}", flush=True)

    rig_shapes = {
        bone.custom_shape
        for obj in objects if obj.type == "ARMATURE"
        for bone in obj.pose.bones
    }

    for obj in objects:
        if obj.type != "MESH" or obj in rig_shapes:
            continue

        filename = f"{obj.name}.mesh"
        if "/" in filename or "\\" in filename:
            raise ValueError(f"{source}: object {obj.name!r} cannot be used as a mesh filename")

        key = filename.casefold()
        if key in exported:
            raise ValueError(f"{source}: mesh output {filename!r} also comes from {exported[key]}")
        exported[key] = source

        write_mesh(obj, output_dir / filename)
        print(f"---- Exporting mesh: {obj.name}", flush=True)


def export_files(blend_files, output_dir, sync):
    output_dir.mkdir(parents=True, exist_ok=True)
    exported = {}
    with TemporaryDirectory(dir=output_dir) as temporary_dir:
        staging_dir = Path(temporary_dir)
        for blend_file in blend_files:
            blend_file = blend_file.resolve()
            result = bpy.ops.wm.open_mainfile(filepath=str(blend_file), load_ui=False, use_scripts=False)
            if result != {"FINISHED"}:
                raise RuntimeError(f"Could not open {blend_file}")

            objects = dict.fromkeys(obj for scene in bpy.data.scenes for obj in scene.objects)
            export_objects(objects, staging_dir, exported, blend_file)

        meshes = list(staging_dir.iterdir())
        if sync:
            filenames = {path.name for path in meshes}
            for path in output_dir.glob("*.mesh"):
                if path.is_file() and path.name not in filenames:
                    path.unlink()
        for path in meshes:
            path.replace(output_dir / path.name)


def main():
    if not bpy.app.background:
        if not bpy.data.filepath:
            raise ValueError("Save the Blender file before exporting meshes")
        source = Path(bpy.data.filepath)
        export_objects(bpy.context.scene.objects, source.parent, {}, source)
        return

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sync", action="store_true", help="remove stale .mesh files from a build output directory")
    parser.add_argument("output_dir", type=Path)
    parser.add_argument("blend_files", type=Path, nargs="*")
    script_args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    args = parser.parse_args(script_args)
    export_files(args.blend_files, args.output_dir, args.sync)


if __name__ == "__main__":
    main()
