#!/usr/bin/env python3
"""Build BenchLd.ZDL from source with the bundled BENCH cover."""
import json
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = Path(r"C:\zoom\senty3kat")
sys.path[:0] = [str(ROOT), str(ROOT / "toolchain" / "zdl")]

from paths import TI_ROOT, ZDL_OUT  # noqa: E402
from linker import LinkerConfig, link, params_from_manifest  # noqa: E402
from manifest_params import write_param_header  # noqa: E402
from screen_image import Canvas, encode_zoom_rle  # noqa: E402

CL6X = TI_ROOT / "bin" / "cl6x"
CFLAGS = [
    "--c99", "--opt_level=2", "-mv6740", "--abi=eabi",
    "--mem_model:data=far", f"--include_path={TI_ROOT}/include",
]

SRC = HERE / "src"
DIST = HERE / "dist"
DIST.mkdir(exist_ok=True)


def cover_bytes():
    data = json.loads((HERE / "bench_cover.json").read_text(encoding="utf-8"))
    rows = data["grid"]
    c = Canvas()
    for y, row in enumerate(rows[:Canvas.H]):
        for x, bit in enumerate(row[:Canvas.W]):
            if bit:
                c.px(x, y)
    return encode_zoom_rle(c)


def main():
    manifest = json.loads((SRC / "manifest_pedal.json").read_text(encoding="utf-8"))
    name = manifest["effect_name"]
    audio = manifest["audio_func_name"]
    header = SRC / (name.lower() + "_params.h")
    write_param_header(manifest, header, name.upper())

    obj = SRC / (name.lower() + ".obj")
    subprocess.run(
        [str(CL6X), *CFLAGS, f"--define={name.upper()}_AUDIO_FUNC={audio}",
         "-c", str(SRC / "benchld.c"), f"--output_file={obj}"],
        check=True, cwd=SRC,
    )
    for junk in ("compiler.opt", "linker.cmd"):
        p = SRC / junk
        if p.exists():
            p.unlink()

    out = DIST / (name + ".ZDL")
    cfg = LinkerConfig(
        materialize_init=True,
        effect_name=name,
        screen_image=cover_bytes(),
        audio_func_name=audio,
        gid=manifest["gid"],
        fxid=manifest["fxid"],
        params=params_from_manifest(manifest["params"]),
        obj_path=obj,
        output_path=out,
        fxid_version=manifest.get("fxid_version", "1.00").encode("ascii"),
        flags_byte=manifest.get("flags_byte", 0x01),
        audio_nop=manifest.get("audio_nop", False),
        dsp_cost=manifest.get("dsp_cost", 20.0),
        knob_positions=[(2, 24, 46), (3, 72, 46)],
        allow_fewer_knob_boxes=True,
        use_object_edit_handlers=False,
        synthesize_linesel_edit_handlers=True,
        synth_edit_start_index=2,
        knob3_blob_path="/tmp/__nonexistent__",
    )
    link(cfg)

    ZDL_OUT.mkdir(exist_ok=True)
    target = ZDL_OUT / (name + ".ZDL")
    shutil.copy2(out, target)
    preview = HERE / (name + ".png")
    if preview.exists():
        shutil.copy2(preview, ZDL_OUT / (name + ".png"))
    print(f"{out} -> {target}")


if __name__ == "__main__":
    main()
