#!/usr/bin/env python3
"""Generate the AHCAL sim cellID -> chip/channel cellID mapping."""

from __future__ import annotations

import csv
from pathlib import Path


CHANNEL = [
    [0, 1, 2, 11, 12, 15],
    [3, 4, 5, 10, 13, 16],
    [6, 7, 8, 9, 14, 17],
    [29, 28, 27, 26, 21, 18],
    [32, 31, 30, 25, 22, 19],
    [35, 34, 33, 24, 23, 20],
]


def cellid_conversion(sim_cellid: int) -> tuple[int, int, int, int, int, int, int, int]:
    id_x = sim_cellid % 100 - 1
    id_y = (sim_cellid % 10000) // 100 - 1
    id_z = sim_cellid // 10000 - 1

    chip_id = id_x // 6 + id_y // 6 * 3
    x_in_chip = 5 - id_x % 6
    y_in_chip = id_y % 6
    channel_id = CHANNEL[y_in_chip][x_in_chip]

    if chip_id % 3 != 0:
        if channel_id == 2:
            channel_id = 0
        elif channel_id == 0:
            channel_id = 2
        if channel_id == 33:
            channel_id = 35
        elif channel_id == 35:
            channel_id = 33

    new_cellid = id_z * 100000 + chip_id * 10000 + channel_id
    return id_x, id_y, id_z, chip_id, x_in_chip, y_in_chip, channel_id, new_cellid


def sim_cellid(x: int, y: int, z: int) -> int:
    """Build the sim cellID from zero-based x/y/z indices."""
    return (z + 1) * 10000 + (y + 1) * 100 + (x + 1)


def write_xy_mapping(path: Path) -> None:
    with path.open("w", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(
            [
                "sim_x",
                "sim_y",
                "sim_cellid_z0",
                "chip",
                "x_in_chip",
                "y_in_chip",
                "channel",
                "new_cellid_z0",
            ]
        )
        for y in range(18):
            for x in range(18):
                sim_id = sim_cellid(x, y, 0)
                id_x, id_y, id_z, chip, x_in_chip, y_in_chip, channel, new_id = cellid_conversion(sim_id)
                writer.writerow([id_x, id_y, sim_id, chip, x_in_chip, y_in_chip, channel, new_id])


def write_all_layer_mapping(path: Path, layers: int = 40) -> None:
    with path.open("w", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(
            [
                "sim_x",
                "sim_y",
                "sim_z",
                "sim_cellid",
                "chip",
                "channel",
                "new_cellid",
            ]
        )
        for z in range(layers):
            for y in range(18):
                for x in range(18):
                    sim_id = sim_cellid(x, y, z)
                    id_x, id_y, id_z, chip, _, _, channel, new_id = cellid_conversion(sim_id)
                    writer.writerow([id_x, id_y, id_z, sim_id, chip, channel, new_id])


def write_xy_svg(path: Path) -> None:
    cell = 42
    label = 46
    width = label + 18 * cell + 18
    height = label + 18 * cell + 54
    chip_colors = [
        "#e8f4f8",
        "#f9e6a8",
        "#ffd1b8",
        "#cbe8c5",
        "#d8d2f0",
        "#f3c4d5",
        "#bfe3e0",
        "#ead7ba",
        "#d7e8b0",
    ]

    lines = [
        '<?xml version="1.0" encoding="UTF-8"?>',
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="#ffffff"/>',
        '<style>',
        'text{font-family:Arial,Helvetica,sans-serif;fill:#1f2933}',
        '.axis{font-size:13px;font-weight:700}',
        '.small{font-size:9px}',
        '.chan{font-size:12px;font-weight:700}',
        '.chip{font-size:9px;fill:#52606d}',
        '</style>',
        f'<text x="{width / 2}" y="22" text-anchor="middle" class="axis">AHCAL sim XY to chip/channel mapping (z=0)</text>',
    ]

    for x in range(18):
        xpos = label + x * cell + cell / 2
        lines.append(f'<text x="{xpos}" y="42" text-anchor="middle" class="axis">X{x}</text>')

    for y in range(18):
        ypos = label + y * cell + cell / 2 + 5
        lines.append(f'<text x="26" y="{ypos}" text-anchor="middle" class="axis">Y{y}</text>')
        for x in range(18):
            sim_id = sim_cellid(x, y, 0)
            _, _, _, chip, _, _, channel, _ = cellid_conversion(sim_id)
            xpos = label + x * cell
            ypos = label + y * cell
            fill = chip_colors[chip]
            stroke_width = 2.0 if x % 6 == 0 or y % 6 == 0 else 0.8
            lines.extend(
                [
                    f'<rect x="{xpos}" y="{ypos}" width="{cell}" height="{cell}" fill="{fill}" stroke="#344054" stroke-width="{stroke_width}"/>',
                    f'<text x="{xpos + cell / 2}" y="{ypos + 17}" text-anchor="middle" class="chan">{channel:02d}</text>',
                    f'<text x="{xpos + cell / 2}" y="{ypos + 31}" text-anchor="middle" class="chip">chip {chip}</text>',
                ]
            )

    for chip_y in range(3):
        for chip_x in range(3):
            chip = chip_x + chip_y * 3
            xpos = label + chip_x * 6 * cell + 3 * cell
            ypos = label + chip_y * 6 * cell + 6 * cell - 7
            lines.append(f'<text x="{xpos}" y="{ypos}" text-anchor="middle" class="small">chip {chip}</text>')

    lines.extend(
        [
            f'<text x="{label + 9 * cell}" y="{height - 18}" text-anchor="middle" class="axis">sim X</text>',
            f'<text x="16" y="{label + 9 * cell}" text-anchor="middle" class="axis" transform="rotate(-90 16 {label + 9 * cell})">sim Y</text>',
            "</svg>",
        ]
    )
    path.write_text("\n".join(lines) + "\n")


def main() -> None:
    output_dir = Path(__file__).resolve().parent
    write_xy_mapping(output_dir / "cellid_mapping_xy.csv")
    write_all_layer_mapping(output_dir / "cellid_mapping_all_layers.csv")
    write_xy_svg(output_dir / "cellid_mapping_xy.svg")


if __name__ == "__main__":
    main()
