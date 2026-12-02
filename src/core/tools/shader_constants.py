"""Export scalar constants from shader.h as GLSL defines."""

import argparse
import re
from pathlib import Path

from resource_layout import named_block, read_source, split_block


DECLARATION = re.compile(
    r"\bnamespace\s+(?P<namespace>\w+)\s*\{"
    r"|\bconstexpr\s+(?P<type>\w+)\s+(?P<name>\w+)\s*=\s*(?P<value>[^;]+);"
    r"|(?P<block>\{)"
)
NUMBER = r"0[xX][0-9a-fA-F]+[uU]?|(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?[uUfF]?"
TOKEN = re.compile(rf"(?P<number>{NUMBER})|(?P<name>(?:::)?[A-Za-z_]\w*(?:::\w+)*)|[\s()+*/%<>=!&|^~?:-]")


def read_constants(source, scope):
    while match := DECLARATION.search(source):
        if match["namespace"]:
            body, source = split_block(source, match.end())
            yield from read_constants(body, (*scope, match["namespace"]))
        elif match["block"]:
            _, source = split_block(source, match.end())
        else:
            yield (*scope, match["name"]), (match["type"], match["value"].strip())
            source = source[match.end():]


def macro_name(path):
    if path[:2] == ("shader", "constants"):
        path = path[2:]
    return "_".join(path).lower()


def resolve_reference(name, scope, constants):
    parts = tuple(name.removeprefix("::").split("::"))
    if parts[0] == "resource":
        candidates = [parts[1:]]
    elif not name.startswith("::"):
        candidates = [(*scope[:depth], *parts) for depth in range(len(scope), -1, -1)]
    else:
        candidates = []
    for candidate in candidates:
        if candidate in constants:
            return macro_name(candidate)
        if candidate[:1] == ("shader",):
            inline_candidate = ("shader", "constants", *candidate[1:])
            if inline_candidate in constants:
                return macro_name(inline_candidate)
    raise ValueError(f"unknown shader constant {name!r}")


def glsl_value(type_name, value, scope, constants):
    if type_name not in {"u32", "s32", "f32", "b8"}:
        raise ValueError(f"unsupported shader constant type {type_name!r}")
    if re.fullmatch(r"(?:[0-9]+|0[xX][0-9a-fA-F]+)[uU]?", value):
        value = value.rstrip("uU")
        if type_name == "f32":
            return f"float({value})"
        if type_name == "b8":
            return f"bool({value})"
        return value + ("u" if type_name == "u32" else "")
    if re.fullmatch(NUMBER, value) or value in {"true", "false"}:
        return value

    tokens = list(TOKEN.finditer(value))
    if "".join(token[0] for token in tokens) != value:
        raise ValueError("expected a scalar literal or GLSL-compatible constant expression")
    translated = []
    for token in tokens:
        if token["name"] and token[0] not in {"true", "false"}:
            if value[token.end():].lstrip().startswith("("):
                raise ValueError("shader constant expressions cannot call C++ functions")
            translated.append(resolve_reference(token[0], scope, constants))
        else:
            translated.append(token[0])
    return f"({''.join(translated)})"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("header", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()

    resource = named_block(read_source(args.header), "namespace", "resource")
    shader = named_block(resource, "namespace", "shader")
    constants = dict(read_constants(named_block(shader, "namespace", "constants"), ("shader", "constants")))
    for group in ("descriptor_set_layout", "pipeline_layout"):
        constants.update(read_constants(named_block(resource, "namespace", group), (group,)))

    lines = ["// Generated from shader.h."]
    for path, (type_name, value) in constants.items():
        try:
            glsl = glsl_value(type_name, value, path[:-1], constants)
        except ValueError as error:
            parser.error(f"{'::'.join(path)}: {error}")
        lines.append(f"#define {macro_name(path)} {glsl}")

    args.output.write_text("\n".join(lines) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
