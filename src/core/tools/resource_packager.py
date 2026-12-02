"""Build the binary resource packages consumed by the C++ resource loader."""

import argparse
import json
import re
import shutil
import struct
import tempfile
from pathlib import Path

from resource_layout import load_layouts, read_source


METADATA_NAMESPACE = "metadata::resource_package::"
METADATA_BLOCK = re.compile(r"\bnamespace\s+metadata::resource_package\s*\{([^{}]*)\}")
INTEGER_CONSTANT = re.compile(r"\bconstexpr\s+\w+\s+(\w+)\s*=\s*([0-9]+)\s*;")
MESH_SOURCE_HEADER = struct.Struct("<5I")
WHITE = (255, 255, 255, 255)
BLACK = (0, 0, 0, 255)

GRAPHICS_PIPELINE_DEFAULTS = {
    "primitive_restart_enabled": 0,
    "polygon_mode": 0,
    "front_face": 0,
    "depth_test_enabled": 0,
    "depth_write_enabled": 0,
}

FIELD_DEFAULTS = {
    "buffer": {"data_stride": 0},
    "material": {
        "color": WHITE,
        "shadow_tint": WHITE,
        "shadow_threshold": 0.5,
        "shadow_softness": 0.01,
        "outline_color": BLACK,
        "outline_depth_threshold": 0.01,
        "outline_depth_softness": 0.005,
        "outline_priority": 0,
        "outline_group": 0,
    },
    "pipeline": {"is_compute": 0, "subgroup_size": 0},
}


def load_metadata(include_dir):
    """Read decimal integer constants from the resource package namespace."""
    constants = {}
    definitions = {}
    for header in (include_dir / "core/metadata.h", include_dir / "game/metadata.h"):
        source = read_source(header)
        for block in METADATA_BLOCK.findall(source):
            for name, value in INTEGER_CONSTANT.findall(block):
                if name in constants:
                    raise ValueError(f"duplicate metadata tag '{name}' in {definitions[name]} and {header}")
                constants[name] = int(value)
                definitions[name] = header
    return constants


class ResourceFields:
    def __init__(self, values, metadata):
        self.values = values
        self.metadata = metadata

    def number(self, name, default=None):
        if name not in self.values:
            if default is None:
                raise ValueError(f"missing field '{name}'")
            return default

        value = self.values[name]
        if isinstance(value, (int, float)):
            return value
        if isinstance(value, str):
            tag = value[len(METADATA_NAMESPACE):] if value.startswith(METADATA_NAMESPACE) else value
            if tag in self.metadata:
                return self.metadata[tag]
            try:
                return int(value)
            except ValueError:
                pass
            try:
                return float(value)
            except ValueError:
                raise ValueError(f"field '{name}': unknown metadata tag or invalid number {value!r}") from None
        raise ValueError(f"field '{name}' must be a number or metadata tag")

    def color(self, name, default):
        channels = default
        if name in self.values:
            color = self.values[name]
            if not isinstance(color, dict):
                raise ValueError(f"field '{name}' must be a color object")
            fields = ResourceFields(color, self.metadata)
            try:
                channels = (fields.number("r"), fields.number("g"), fields.number("b"), fields.number("a", 255))
            except ValueError as error:
                raise ValueError(f"field '{name}': {error}") from error

        if channels is None:
            raise ValueError(f"missing field '{name}'")
        r, g, b, a = channels
        half_bits = struct.pack("<4e", srgb_to_linear(r), srgb_to_linear(g), srgb_to_linear(b), a / 255.0)
        return dict(zip("rgba", struct.unpack("<4H", half_bits)))

    def source_path(self, data_dir):
        path = self.values.get("src_file")
        if not isinstance(path, str) or not path:
            raise ValueError("field 'src_file' must be a non-empty path")
        # Manifest paths beginning with '/' are relative to the compiled data directory.
        return data_dir / path.lstrip("/\\")


def srgb_to_linear(value):
    channel = value / 255.0
    if channel <= 0.04045:
        return channel / 12.92
    return ((channel + 0.055) / 1.055) ** 2.4


class PackagePayloads:
    def __init__(self, data_dir):
        self.data_dir = data_dir
        self.next_offset = 0
        self.files = []

    def add(self, path, source_offset=0):
        size = path.stat().st_size - source_offset
        if size < 0:
            raise ValueError(f"truncated asset: {path}")
        package_offset = self.next_offset
        self.next_offset += size
        self.files.append((path, source_offset, size))
        return package_offset, size

    def read_mesh(self, fields):
        path = fields.source_path(self.data_dir)
        with path.open("rb") as source:
            header = source.read(MESH_SOURCE_HEADER.size)
        if len(header) != MESH_SOURCE_HEADER.size:
            raise ValueError(f"truncated mesh header: {path}")
        vertex_count, index_count, position_size, attribute_size, index_size = MESH_SOURCE_HEADER.unpack(header)
        package_offset, _ = self.add(path, MESH_SOURCE_HEADER.size)

        return {
            "position_vertex_size": position_size,
            "attribute_vertex_size": attribute_size,
            "index_size": index_size,
            "vertex_count": vertex_count,
            "index_count": index_count,
            "package_data_offset": package_offset,
        }

    def read_shader(self, fields):
        package_offset, size = self.add(fields.source_path(self.data_dir))
        return {"code_size": size, "package_data_offset": package_offset}

    def write(self, output):
        for path, source_offset, size in self.files:
            start = output.tell()
            with path.open("rb") as source:
                source.seek(source_offset)
                shutil.copyfileobj(source, output)
            if output.tell() - start != size:
                raise ValueError(f"asset size changed while packaging: {path}")


def encode_setup(section, layout, fields, payloads):
    if section == "image":
        raise ValueError("image packaging is not implemented")

    defaults = FIELD_DEFAULTS.get(section, {})
    derived = {}
    union_member = None

    if section == "mesh":
        derived = payloads.read_mesh(fields)
    elif section == "shader":
        derived = payloads.read_shader(fields)
    elif section == "pipeline":
        graphics_defaults = dict(GRAPHICS_PIPELINE_DEFAULTS)
        graphics_defaults.update(
            (member.name, 0)
            for member in layout.members
            if member.name and member.name.startswith("write_to_")
        )
        defaults = {**defaults, **graphics_defaults}
        is_compute = fields.number("is_compute", defaults["is_compute"])
        union_member = "compute_shader_id" if is_compute else "vertex_shader_id"
        derived["is_compute"] = is_compute
        if is_compute:
            derived.update(graphics_defaults, primitive_topology=0, cull_mode=0)

    def value_for(name, type_name):
        if name in derived:
            return derived[name]
        default = defaults.get(name)
        if type_name == "math::linear_color_t":
            return fields.color(name, default)
        return fields.number(name, default)

    return layout.pack(value_for, union_member)


def write_package(output, manifest, metadata, data_dir, header, setups):
    if not isinstance(manifest, dict):
        raise ValueError("manifest must be a JSON object")

    payloads = PackagePayloads(data_dir)
    sections = []
    header_values = {}
    offset = header.size

    # The header and all setups share the alignment declared in the C++ headers.
    # Their padded sizes keep every setup offset aligned.
    for name, setup in setups.items():
        entries = manifest.get(name, [])
        if not isinstance(entries, list):
            raise ValueError(f"section '{name}' must be an array")
        sections.append((name, setup, entries))
        header_values[f"{name}_count"] = len(entries)
        header_values[f"{name}_setup_offset"] = offset
        offset += len(entries) * setup.size

    def header_value(name, _):
        if name not in header_values:
            raise ValueError(f"no package header value for '{name}'")
        return header_values[name]

    payloads.next_offset = offset
    output.write(header.pack(header_value))
    for name, layout, entries in sections:
        for index, entry in enumerate(entries):
            if not isinstance(entry, dict):
                raise ValueError(f"{name}[{index}] must be an object")
            try:
                output.write(encode_setup(name, layout, ResourceFields(entry, metadata), payloads))
            except (OSError, ValueError, OverflowError, struct.error) as error:
                raise ValueError(f"{name}[{index}]: {error}") from error

    payloads.write(output)


def build_package(manifest_path, output_dir, data_dir, include_dir):
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    metadata = load_metadata(include_dir)
    header, setups = load_layouts(include_dir)
    metadata["package_header_size"] = header.size
    metadata.update({f"{name}_setup_size": setup.size for name, setup in setups.items()})
    stem = manifest_path.stem
    if stem.endswith("_package"):
        stem = stem[:-len("_package")]
    destination = output_dir / f"{stem}.package"

    # Replace the destination only after all setups and payloads have been written.
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=output_dir, mode="wb", delete=False) as output:
            temporary = Path(output.name)
            write_package(output, manifest, metadata, data_dir, header, setups)
        temporary.replace(destination)
        temporary = None
    finally:
        if temporary is not None:
            temporary.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("output_dir", type=Path)
    parser.add_argument("data_dir", type=Path, help="directory containing the compiled assets")
    parser.add_argument("include_dir", type=Path, help="directory containing the C++ layout and metadata headers")
    args = parser.parse_args()
    try:
        build_package(args.manifest, args.output_dir, args.data_dir, args.include_dir)
    except (OSError, ValueError, OverflowError, struct.error) as error:
        parser.exit(1, f"{args.manifest}: {error}\n")


if __name__ == "__main__":
    main()
