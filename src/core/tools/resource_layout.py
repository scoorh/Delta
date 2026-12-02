"""Read the C++ record layouts used by the resource package.

The loader reads these records as native structs. This module supports their
little-endian layout with naturally aligned members, explicitly aligned package
records, and anonymous struct alternatives in unions.
"""

import re
import struct
from collections import namedtuple


CPP_COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.DOTALL)
PACK_PRAGMA = re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+pack\b", re.MULTILINE)
PACKAGE_ALIGNMENT = re.compile(r"\bconstexpr\s+u32\s+resource_package_alignment\s*=\s*(\d+)\s*;")
FIELD = re.compile(r"([a-zA-Z_]\w*(?:::\w+)*)\s+(\w+)\s*;")
MEMBER = namedtuple("Member", "name type_name layout offset")

#
# add here any new base type
#
SCALAR_CODES = {
    "b8": "B", "u8": "B", "u16": "H", "u32": "I", "u64": "Q",
    "s8": "b", "s16": "h", "s32": "i", "s64": "q", "f32": "f", "f64": "d",
    "VkBufferUsageFlags": "I", "VkImageUsageFlags": "I", "VkImageAspectFlags": "I",
    "VkCullModeFlags": "I", "VkFormat": "I", "VkFilter": "I",
    "VkSamplerMipmapMode": "I", "VkSamplerAddressMode": "I", "VkPrimitiveTopology": "I",
    "VkPolygonMode": "I", "VkFrontFace": "I",
}


def align(offset, alignment):
    return (offset + alignment - 1) // alignment * alignment


def alignment(layout):
    return layout.size if isinstance(layout, struct.Struct) else layout.alignment


class Record:
    def __init__(self, fields, record_alignment=1):
        self.members = []
        self.alignment = record_alignment
        offset = 0
        for name, type_name, layout in fields:
            member_alignment = alignment(layout)
            offset = align(offset, member_alignment)
            self.members.append(MEMBER(name, type_name, layout, offset))
            self.alignment = max(self.alignment, member_alignment)
            offset += layout.size
        self.size = align(offset, self.alignment)

    def pack(self, value_for, union_member=None):
        output = bytearray(self.size)
        self.write(output, 0, value_for, union_member)
        return output

    def write(self, output, start, value_for, union_member):
        for name, type_name, layout, offset in self.members:
            position = start + offset
            if name is None:
                layout.write(output, position, value_for, union_member)
            elif name.startswith("_pad"):
                output[position:position + layout.size] = b"\xff" * layout.size
            elif isinstance(layout, struct.Struct):
                try:
                    layout.pack_into(output, position, value_for(name, type_name))
                except (OverflowError, struct.error) as error:
                    raise ValueError(f"field '{name}' ({type_name}): {error}") from error
            else:
                values = value_for(name, type_name)
                layout.write(output, position, lambda key, _: values[key], None)


class Union:
    def __init__(self, alternatives):
        self.alternatives = alternatives
        self.alignment = max(record.alignment for record in alternatives)
        self.size = align(max(record.size for record in alternatives), self.alignment)

    def write(self, output, start, value_for, union_member):
        for record in self.alternatives:
            if any(member.name == union_member for member in record.members):
                record.write(output, start, value_for, None)
                return
        raise ValueError(f"no union alternative contains '{union_member}'")


def split_block(source, start):
    """Return the text inside a brace pair and the text following it."""
    depth = 1
    for brace in re.finditer(r"[{}]", source[start:]):
        if brace.group() == "{":
            depth += 1
        else:
            depth -= 1
            if depth == 0:
                return source[start:start + brace.start()], source[start + brace.end():]
    raise ValueError("unclosed C++ declaration")


def named_blocks(source, keyword, name, specifier=""):
    declaration = rf"\b{keyword}\s+{specifier}{re.escape(name)}\s*\{{"
    for match in re.finditer(declaration, source):
        yield split_block(source, match.end())[0]


def named_block(source, keyword, name, specifier=""):
    blocks = list(named_blocks(source, keyword, name, specifier))
    if len(blocks) != 1:
        raise ValueError(f"expected one definition of '{keyword} {name}', found {len(blocks)}")
    return blocks[0]


def anonymous_block(source, keyword):
    match = re.match(keyword + r"\s*\{", source)
    if not match:
        raise ValueError(f"expected anonymous {keyword} near {source[:80]!r}")
    body, rest = split_block(source, match.end())
    rest = rest.lstrip()
    if not rest.startswith(";"):
        raise ValueError(f"expected ';' after anonymous {keyword}")
    return body, rest[1:].lstrip()


def parse_record(source, types, record_alignment=1):
    fields = []
    source = source.strip()
    while source:
        if re.match(r"union\s*\{", source):
            choices, source = anonymous_block(source, "union")
            alternatives = []
            choices = choices.strip()
            while choices:
                body, choices = anonymous_block(choices, "struct")
                alternatives.append(parse_record(body, types))
            if not alternatives:
                raise ValueError("expected at least one union alternative")
            fields.append((None, None, Union(alternatives)))
            continue

        field = FIELD.match(source)
        if not field:
            raise ValueError(f"unsupported member declaration near {source[:80]!r}")
        type_name, name = field.groups()
        if type_name not in types:
            raise ValueError(f"unsupported C++ type '{type_name}' for field '{name}'")
        fields.append((name, type_name, types[type_name]))
        source = source[field.end():].lstrip()
    return Record(fields, record_alignment)


def read_source(path):
    return CPP_COMMENT.sub(" ", path.read_text(encoding="utf-8"))


def read_layout_source(path):
    source = read_source(path)
    if PACK_PRAGMA.search(source.replace("\\\n", "")):
        raise ValueError(f"{path}: #pragma pack is incompatible with resource package layouts")
    return source


def parse_package_record(source, name, types, record_alignment, alignment_constant):
    specifier = rf"alignas\s*\(\s*{re.escape(alignment_constant)}\s*\)\s*"
    try:
        body = named_block(source, "struct", name, specifier)
    except ValueError as error:
        raise ValueError(f"struct {name} must use alignas({alignment_constant}): {error}") from error
    return parse_record(body, types, record_alignment)


def load_layouts(include_dir):
    types = {name: struct.Struct("<" + code) for name, code in SCALAR_CODES.items()}
    read_layout_source(include_dir / "core/types.h")
    math_source = read_layout_source(include_dir / "core/math.h")
    math = "\n".join(named_blocks(math_source, "namespace", "math"))
    types["math::linear_color_t"] = parse_record(named_block(math, "struct", "linear_color_t"), types)

    file_source = read_layout_source(include_dir / "core/file.h")
    match = PACKAGE_ALIGNMENT.search(file_source)
    if not match:
        raise ValueError("core/file.h: expected a decimal resource_package_alignment constant")
    record_alignment = int(match[1])
    if not record_alignment or record_alignment & (record_alignment - 1):
        raise ValueError("core/file.h: resource_package_alignment must be a positive power of two")
    package_source = named_block(file_source, "struct", "resource_package_t")
    header = parse_package_record(package_source, "header_t", types, record_alignment, "resource_package_alignment")

    graphics = read_layout_source(include_dir / "core/resource/graphics.h")
    resources = "\n".join(named_blocks(graphics, "namespace", "resource"))
    setups = {}
    for member in header.members:
        if not member.name or not member.name.endswith("_setup_offset"):
            continue
        name = member.name[:-len("_setup_offset")]
        try:
            namespace = named_block(resources, "namespace", name)
            setups[name] = parse_package_record(
                namespace, "setup_t", types, record_alignment, "file::resource_package_alignment",
            )
        except ValueError as error:
            raise ValueError(f"resource::{name}::setup_t: {error}") from error
    return header, setups
