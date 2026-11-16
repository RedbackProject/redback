"""Run the drained triaxial test of triaxial.i for several OCR.

Usage: python run.py [path to redback-opt]
"""
import subprocess
import sys

exe = sys.argv[1] if len(sys.argv) > 1 else "../../../../redback-opt"

for ocr in (1, 1.5, 2, 5):
    p0 = 200e3 / ocr
    subprocess.run(
        [exe, "-i", "triaxial.i", f"p0={p0}", f"Outputs/file_base=drained_ocr{ocr}"],
        check=True,
        stdout=subprocess.DEVNULL,
    )
    print(f"OCR = {ocr}: done")
