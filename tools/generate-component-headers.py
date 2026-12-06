"""
 * Copyright (C) 2025 Jared Burton
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
"""

import argparse
from pathlib import Path

def get_components(dir: Path):
    excluded = {
        "Components.hpp",
        "ComponentType.hpp",
    }

    return sorted(
        p.stem
        for p in dir.glob("*.hpp")
        if p.name not in excluded
    )


def generate_components(dir: Path, template: Path):
    components = get_components(dir)

    generated = ""

    for component in components:
        generated += f'#include "components/{component}.hpp"\n'
        generated += (
            f"template <> struct ComponentTypeTraits"
            f"<ComponentType::{component}> {{\n"
        )
        generated += f"    using type = {component};\n"
        generated += "};\n\n"

    output = template.parent / "Components.hpp"

    t = template.read_text()
    output.write_text(
        t.replace("//GENERATE HERE//", generated)
    )


def generate_component_type(dir: Path, template: Path):
    components = get_components(dir)
    print("components:", components)

    generated = "".join(
        f"    X({component}) \\\n"
        for component in components
    )

    output = template.parent / "ComponentType.hpp"
    print(f'output = {output.resolve()}')

    t = template.read_text()
    output.write_text(
        t.replace("//GENERATE HERE//", generated.rstrip())
    )


def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("--components", type=Path, required=True)
    parser.add_argument("--template", type=Path, required=True)
    parser.add_argument("--target", choices=["components", "component_type"], required=True)

    args = parser.parse_args()

    if args.target == "components":
        generate_components(args.components, args.template)
    else:
        generate_component_type(args.components, args.template)


if __name__ == "__main__":
    main()
