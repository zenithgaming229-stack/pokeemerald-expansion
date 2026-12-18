#!/usr/bin/env python3
"""Validate overworld player and professor sprite sheets against engine layouts."""

from __future__ import annotations

import argparse
import io
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path

try:
    from PIL import Image
except ImportError as error:
    raise SystemExit("This validator requires Pillow (python3 -m pip install Pillow).") from error


ROOT = Path(__file__).resolve().parents[2]
SPRITE_DIR = Path("graphics/object_events/pics/people")
PALETTE_DIR = Path("graphics/object_events/palettes")


@dataclass(frozen=True)
class SpriteSpec:
    path: str
    frame_width: int
    frames: int
    palette: str
    feet_on_baseline: bool = False


SPECS = [
    SpriteSpec(f"{gender}/{animation}.png", 16, 9, palette, True)
    for gender, palette in (("brendan", "ren.pal"), ("may", "hikari.pal"))
    for animation in ("walking", "running")
]
SPECS.extend(
    SpriteSpec(f"{gender}/mach_bike.png", 32, 9, f"{gender}.pal", True)
    for gender, palette in (("brendan", "ren.pal"), ("may", "hikari.pal"))
)
SPECS.extend(
    SpriteSpec(f"{gender}/acro_bike.png", 32, 27, f"{gender}.pal")
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/surfing.png", 32, 6, f"{gender}.pal")
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/underwater.png", 32, 4, f"{gender}.pal")
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/field_move.png", 32, 5, f"{gender}.pal", True)
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/fishing.png", 32, 12, f"{gender}.pal")
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/watering.png", 32, 6, f"{gender}.pal")
    for gender in ("brendan", "may")
)
SPECS.extend(
    SpriteSpec(f"{gender}/decorating.png", 16, 1, f"{gender}.pal", True)
    for gender in ("brendan", "may")
)
SPECS.append(SpriteSpec("prof_birch.png", 16, 9, "npc_3.pal", True))


def fail(message: str) -> None:
    raise ValueError(message)


def read_palette(path: Path) -> list[tuple[int, int, int]]:
    lines = path.read_text(encoding="ascii").splitlines()
    if len(lines) < 3 or lines[0] != "JASC-PAL" or lines[1] != "0100":
        fail(f"{path}: expected a JASC-PAL 0100 palette")
    count = int(lines[2])
    colors = [tuple(map(int, line.split())) for line in lines[3:] if line.strip()]
    if len(colors) != count or count != 16 or any(len(color) != 3 for color in colors):
        fail(f"{path}: expected exactly 16 RGB colors")
    return colors


def original_image(ref: str, relative_path: Path) -> Image.Image:
    result = subprocess.run(
        ["git", "show", f"{ref}:{relative_path.as_posix()}"],
        cwd=ROOT,
        check=False,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    if result.returncode:
        fail(f"cannot read {relative_path} from upstream ref {ref}: {result.stderr.decode().strip()}")
    return Image.open(io.BytesIO(result.stdout))


def visible_bounds(image: Image.Image, left: int, width: int) -> tuple[int, int, int, int] | None:
    points = [
        (x, y)
        for x in range(left, left + width)
        for y in range(image.height)
        if image.getpixel((x, y)) != 0
    ]
    if not points:
        return None
    xs, ys = zip(*points)
    return min(xs) - left, min(ys), max(xs) - left + 1, max(ys) + 1


def validate(spec: SpriteSpec, upstream_ref: str, strict_proportions: bool) -> list[str]:
    path = SPRITE_DIR / spec.path
    image = Image.open(ROOT / path)
    errors = []

    expected_size = (spec.frame_width * spec.frames, 32)
    if image.mode != "P":
        errors.append(f"{path}: expected indexed PNG mode P, got {image.mode}")
    if image.size != expected_size:
        errors.append(f"{path}: expected {expected_size}, got {image.size}")
    if image.info.get("transparency") != 0:
        errors.append(f"{path}: expected palette index 0 to be explicitly transparent")

    indices = [image.getpixel((x, y)) for y in range(image.height) for x in range(image.width)]
    if any(not isinstance(index, int) or index < 0 or index > 15 for index in indices):
        errors.append(f"{path}: pixel index outside the 4bpp range 0-15")
    used_indices = set(indices)
    if 0 not in used_indices:
        errors.append(f"{path}: no transparent index-0 pixels")

    palette_path = PALETTE_DIR / spec.palette
    expected_palette = read_palette(ROOT / palette_path)
    png_palette = image.getpalette()
    if png_palette is None or len(png_palette) < 48:
        errors.append(f"{path}: missing 16-color PNG palette")
    else:
        for index in range(1, 16):
            actual = tuple(png_palette[index * 3 : index * 3 + 3])
            if actual != expected_palette[index]:
                errors.append(
                    f"{path}: palette index {index} is {actual}, "
                    f"but {palette_path} defines {expected_palette[index]}"
                )

    try:
        upstream = original_image(upstream_ref, path)
    except ValueError as error:
        errors.append(str(error))
        upstream = None
    if upstream is not None and upstream.size != expected_size:
        errors.append(
            f"{path}: upstream {upstream_ref} dimensions {upstream.size} "
            f"do not match engine layout {expected_size}"
        )

    bounds = [
        visible_bounds(image, frame * spec.frame_width, spec.frame_width)
        for frame in range(spec.frames)
    ]
    if len(bounds) != spec.frames or any(bound is None for bound in bounds):
        errors.append(f"{path}: expected {spec.frames} non-empty frames")

    bottoms = [bound[3] for bound in bounds if bound is not None]
    heights = [bound[3] - bound[1] for bound in bounds if bound is not None]
    if spec.feet_on_baseline and any(bottom != 32 for bottom in bottoms):
        errors.append(f"{path}: grounded frames do not share the row-32 foot baseline")

    if upstream is not None and upstream.mode == "P" and upstream.size == image.size:
        original_heights = [
            bound[3] - bound[1]
            for frame in range(spec.frames)
            if (bound := visible_bounds(upstream, frame * spec.frame_width, spec.frame_width))
            is not None
        ]
        if original_heights and heights and max(heights) > max(original_heights) + 4:
            message = (
                f"{path}: visible artwork height reaches {max(heights)} px; "
                f"upstream reaches {max(original_heights)} px (review proportions)"
            )
            if strict_proportions:
                errors.append(message)
            else:
                print(f"WARN: {message}")

    if bounds and all(bound is not None for bound in bounds):
        widths = [bound[2] - bound[0] for bound in bounds if bound is not None]
        print(
            f"OK: {path}: {image.width}x{image.height}, {spec.frames} frames "
            f"of {spec.frame_width}x32; visible bounds "
            f"W{min(widths)}-{max(widths)} H{min(heights)}-{max(heights)}, "
            f"feet rows {min(bottoms)}-{max(bottoms)}"
        )
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--upstream-ref",
        default="HEAD",
        help="Git ref containing original Emerald sprite sheets (default: HEAD)",
    )
    parser.add_argument(
        "--strict-proportions",
        action="store_true",
        help="fail if visible character height exceeds upstream by more than 4 pixels",
    )
    args = parser.parse_args()

    errors = []
    for spec in SPECS:
        try:
            errors.extend(validate(spec, args.upstream_ref, args.strict_proportions))
        except (OSError, ValueError) as error:
            errors.append(str(error))

    for error in errors:
        print(f"ERROR: {error}", file=sys.stderr)
    print(f"Validated {len(SPECS)} character sprite sheets; {len(errors)} error(s).")
    return 1 if errors else 0


if __name__ == "__main__":
    raise SystemExit(main())
