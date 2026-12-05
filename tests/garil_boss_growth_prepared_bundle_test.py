"""Run against the supplied AzelLib decoder sources and extracted Disc 1 files.
Usage: python tests/garil_boss_growth_prepared_bundle_test.py AZEL_LIB DISC_DIR
"""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[1]
azel, disc = map(Path, sys.argv[1:])
model = (azel / "processModel.cpp").read_text()
anim = (azel / "kernel/animation.cpp").read_text()
anim_header = (azel / "kernel/animation.h").read_text()
bundle = (azel / "kernel/fileBundle.cpp").read_text()
bundle_header = (azel / "kernel/fileBundle.h").read_text()
with tempfile.TemporaryDirectory(prefix="lagi-growth-bundle-") as scratch:
    p = Path(scratch)
    (p / "animation_declarations.inc").write_text(anim_header[anim_header.index("struct sAnimationData"):anim_header.index("void copyPosePosition(")])
    (p / "bundle_declarations.inc").write_text(bundle_header[bundle_header.index("struct s_fileBundle"):])
    (p / "model_decoder.inc").write_text(model[model.index("sProcessed3dModel::sQuadExtra readExtraData"):model.index("void sProcessed3dModel::generateVertexBuffer()")])
    (p / "animation_decoder.inc").write_text(anim[anim.index("sAnimationData::sAnimationData("):anim.index("void copyPosePosition(")])
    # Supplied base-dragon geometry uses only mode1 textured distorted sprites;
    # upstream patchFilePointers and Lagi's mode-aware adaptation agree here.
    (p / "bundle_decoder.inc").write_text(bundle[bundle.index("s_fileBundle::s_fileBundle("):])
    exe = p / "test"
    subprocess.run(shlex.split(os.environ.get("CXX", "g++")) + [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Wno-sign-compare", "-O1", "-g",
        "-fsanitize=address,undefined", "-no-pie", "-I"+str(repo/"include"), "-I"+scratch,
        str(repo/"tests/garil_boss_growth_prepared_bundle_test.cpp"), "-o", str(exe)
    ], check=True)
    subprocess.run([str(exe), str(disc.resolve())], check=True)
