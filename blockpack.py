"""Build a personal MCCE 0.11 program with block PNGs from a local resource pack.

Install Python 3.10+, Pillow and CEdev 14.2. From an extracted MCCE source
folder, run python blockpack.py PATH_TO_PACK. Use an extracted directory or
ZIP. Pass --source PATH_TO_MCCE if running elsewhere. The program is written
to a new file in your home directory unless you specify --output.
"""
import argparse
import io
import shutil
import subprocess
import tempfile
import zipfile
from pathlib import Path

from PIL import Image

# Three directional pages, top then front and side. None means unused.
FACES = {
    "grass_block_top": (0, None, None),
    "grass_block_side": (None, 6, 12),
    "dirt": (1, 7, 13),
    "oak_log": (None, 8, 14),
    "oak_log_top": (2, None, 15),
    "oak_leaves": (3, 9, 16),
    "oak_planks": (4, 10, 17),
    "stone": (5, 11, 18),
    "crafting_table_top": (22, None, None),
    "crafting_table_front": (None, 23, None),
    "crafting_table_side": (None, None, 24),
}
RAMPS = [(119,181,61),(144,91,54),(107,66,36),(203,155,90),
         (60,133,52),(177,113,57),(137,144,151),(189,200,169)]
PALETTE = [tuple(c+t for c in rgb) for rgb in RAMPS for t in (-30,-15,0,15,30)]
LIMIT = 8 * 1024 * 1024

def read_pack(path):
    # Never extract archives or load code, models or configuration from a pack.
    roots = ["assets/minecraft/textures/block/", "textures/block/", "block/", ""]
    names = list(FACES) + ["grass_block_side_overlay"]
    found = {}
    if path.is_dir():
        for name in names:
            for prefix in roots:
                p = path / prefix / (name + ".png")
                if p.is_file() and p.resolve().is_relative_to(path.resolve()):
                    if p.stat().st_size > LIMIT:
                        raise ValueError(f"{name} is too large")
                    found[name] = p.read_bytes()
                    break
    else:
        with zipfile.ZipFile(path) as archive:
            files = {item.filename:item for item in archive.infolist()}
            for name in names:
                for prefix in roots:
                    item = files.get(prefix + name + ".png")
                    if item:
                        if item.file_size > LIMIT:
                            raise ValueError(f"{name} is too large")
                        found[name] = archive.read(item)
                        break
    return found

def pixels(data, green):
    with Image.open(io.BytesIO(data), formats=["PNG"]) as im:
        w,h = im.size
        if not 1 <= w <= 1024 or not w <= h <= 4096 or h % w:
            raise ValueError("Use square PNG tiles or vertical strips up to 1024 by 4096")
        frame = im.crop((0,0,w,w)).convert("RGBA").resize((16,16), Image.Resampling.BOX)
    if green:
        r,g,b,a = frame.split()
        from PIL import ImageChops
        if max(ImageChops.difference(r,c).getextrema()[1] for c in (g,b)) < 14:
            frame = Image.merge("RGBA", (r.point(lambda v:v*.54),g.point(lambda v:v*.83),b.point(lambda v:v*.32),a))
    return frame

def convert(pack):
    pngs = read_pack(pack)
    rows = []
    for name,pages in FACES.items():
        if name not in pngs:
            continue
        im = pixels(pngs[name], name in ("grass_block_top","oak_leaves"))
        if name == "grass_block_side" and "grass_block_side_overlay" in pngs:
            im.alpha_composite(pixels(pngs["grass_block_side_overlay"], True))
        colors = list(im.get_flattened_data()) if hasattr(im,"get_flattened_data") else list(im.getdata())
        def nearest(r,g,b,a):
            if a < 128:
                return 255  # Keep the original texel behind transparent pixels.
            return min(range(40),key=lambda j:sum((u-v)**2 for u,v in zip((r,g,b),PALETTE[j])))
        if all(c[3] < 128 for c in colors):
            continue
        rows.append(([255 if p is None else p for p in pages], [nearest(*c) for c in colors]))
        print("Using",name)
    if not rows:
        raise ValueError("No supported block PNGs found. Select the pack root or its block folder.")
    table = ",\n".join("{"+",".join(map(str,p+v))+"}" for p,v in rows)
    return """
    static const uint8_t custom[][259]={
""" + table + """
    };
    for(unsigned i=0;i<sizeof custom/sizeof custom[0];i++)
        for(int shade=0;shade<3;shade++){
            unsigned page=custom[i][shade];
            if(page==255)continue;
            for(int j=0;j<256;j++){
                unsigned tone=custom[i][3+j];
                if(tone!=255)tiles[page][j]=32+shade*40+tone;
            }
        }
"""

def main():
    args = argparse.ArgumentParser(description=__doc__)
    args.add_argument("pack",type=Path)
    args.add_argument("--source",type=Path,default=Path.cwd())
    args.add_argument("--output",type=Path,default=Path.home()/"MCCE-custom.8xp")
    opt = args.parse_args()
    source,out = opt.source.resolve(),opt.output.resolve()
    if out.suffix.lower() != ".8xp" or out.is_relative_to(source):
        args.error("Choose an .8xp outside the source folder")
    if out.exists():
        args.error("Output already exists. Choose another --output name")
    if not shutil.which("cedev-config") or not shutil.which("make"):
        args.error("Add CEdev to PATH first")
    code = convert(opt.pack)
    with tempfile.TemporaryDirectory() as tmp:
        build = Path(tmp)
        for file in ("makefile","icon.png"):
            shutil.copyfile(source/file,build/file)
        (build/"src").mkdir()
        for file in (source/"src").iterdir():
            if file.suffix in (".c",".h",".asm") and file.is_file():
                shutil.copyfile(file,build/"src"/file.name)
        p = build/"src/texture.c"
        body = p.read_text(encoding="utf8")
        anchor = "    for(int type=0;type<8;type++)for(int f=0;f<6;f++){"
        if body.count(anchor)!=1 or "shade_bank[25][256]" not in body:
            args.error("Expected the MCCE 0.11 source tree")
        p.write_text(body.replace(anchor,code+anchor),encoding="utf8")
        subprocess.run(["make","-j4"],cwd=build,check=True)
        data = (build/"bin/MCCE.8xp").read_bytes()
        if not data.startswith(b"**TI83F*") or data[60:64]!=b"MCCE":
            raise ValueError("Unexpected program format")
        with out.open("xb") as f:
            f.write(data)
    print(f"Created {out} ({len(data)} bytes). Internal program name is MCCE.")

if __name__=="__main__":
    try:
        main()
    except (OSError,ValueError,zipfile.BadZipFile,subprocess.CalledProcessError) as exc:
        raise SystemExit(str(exc))
