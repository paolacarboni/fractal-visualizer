"""
Genera l'animazione e le immagini del README usando il simulatore.

Ogni fotogramma è una chiamata a `./sim --snapshot file.bmp famiglia tasti`:
il simulatore parte dalla vista iniziale, "preme" i tasti indicati e salva
quello che si vedrebbe sul display del Pico (240x240, con il valore di c in
sovrimpressione). Qui si calcola soltanto quali tasti premere per arrivare
in un certo punto, e si montano i fotogrammi.

Uso, dalla cartella del progetto:
    make sim
    python3 docs/make_animation.py

Richiede Pillow (pip install pillow).
"""
import cmath
import math
import os
import subprocess
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SIM = os.path.join(ROOT, "sim")
DOCS = os.path.join(ROOT, "docs")

SCALE = 2  # ogni pixel del display diventa 2x2 nell'immagine
CAPTION_H = 34
FAMILY_NAMES = ["Mandelbrot", "Burning Ship", "Tricorn", "Multibrot 3",
                "Multibrot 4", "Cuore", "Bufalo", "Inverso"]
# Vista iniziale del catalogo del Mandelbrot (src/fractal.c, FAMILIES).
START_RE, START_IM, START_W = -0.75, 0.0, 3.0


def keys_to(target_re, target_im, zooms):
    """Tasti per centrare la vista vicino a (target_re, target_im) dopo
    `zooms` ingrandimenti. Ripete gli stessi conti del simulatore: ogni
    freccia sposta del 10% della larghezza, ogni A divide per 1,5."""
    re, im, w = START_RE, START_IM, START_W
    keys = []
    for step in range(zooms + 1):
        pan = w * 0.1
        while target_re - re > pan / 2:
            re += pan
            keys.append("R")
        while re - target_re > pan / 2:
            re -= pan
            keys.append("L")
        while target_im - im > pan / 2:
            im += pan
            keys.append("U")
        while im - target_im > pan / 2:
            im -= pan
            keys.append("D")
        if step < zooms:
            w /= 1.5
            keys.append("a")
    return "".join(keys), w


def snapshot(family, keys, workdir, name):
    path = os.path.join(workdir, name + ".bmp")
    subprocess.run([SIM, "--snapshot", path, str(family), keys], check=True)
    img = Image.open(path).convert("RGB")
    return img.resize((img.width * SCALE, img.height * SCALE), Image.NEAREST)


def font(size):
    for candidate in ("/System/Library/Fonts/Helvetica.ttc",
                      "/System/Library/Fonts/Supplemental/Arial.ttf",
                      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        if os.path.exists(candidate):
            return ImageFont.truetype(candidate, size)
    return ImageFont.load_default()


FONT = font(17)


def with_caption(img, text):
    """Aggiunge sotto l'immagine una striscia con una didascalia."""
    out = Image.new("RGB", (img.width, img.height + CAPTION_H), (24, 24, 28))
    out.paste(img, (0, 0))
    draw = ImageDraw.Draw(out)
    draw.text((10, img.height + 8), text, fill=(235, 235, 235), font=FONT)
    return out


def main():
    if not os.path.exists(SIM):
        sys.exit("Manca ./sim: lanciare prima `make sim`.")

    frames = []     # (immagine, durata in ms)
    with tempfile.TemporaryDirectory() as work:
        n = 0

        def shot(family, keys):
            nonlocal n
            n += 1
            return snapshot(family, keys, work, "f%03d" % n)

        # 1. Zoom nella "valle dei cavallucci marini" del Mandelbrot.
        target = (-0.743643887, 0.131825904)
        zoom_steps = 24
        for k in range(zoom_steps + 1):
            keys, w = keys_to(*target, k)
            caption = "Catalogo del Mandelbrot · zoom %s×" % format_zoom(START_W / w)
            frames.append((with_caption(shot(0, keys), caption),
                           1400 if k in (0, zoom_steps) else 260))

        # 2. Y: dal catalogo si entra nella figura (la Julia) di quel punto.
        keys, _ = keys_to(*target, zoom_steps)
        frames.append((with_caption(shot(0, keys + "y"),
                                    "Tasto Y: la figura (Julia) della c sotto il mirino"), 2600))

        # 3. La c che si sposta: una Julia diversa per ogni c.
        steps = 48
        for i in range(steps):
            c = 0.7885 * cmath.exp(1j * (2 * math.pi * i / steps))
            keys, _ = keys_to(c.real, c.imag, 9)
            frames.append((with_caption(shot(0, keys + "y"),
                                        "Figura: c fissata, z di partenza = pixel"), 140))

        # 4. Le altre famiglie, ognuna nel suo catalogo.
        for family in range(1, len(FAMILY_NAMES)):
            frames.append((with_caption(shot(family, ""),
                                        "Catalogo: %s" % FAMILY_NAMES[family]), 1300))

        # Immagini fisse per il README.
        keys, _ = keys_to(-0.75, 0.11, 5)
        shot(0, keys).save(os.path.join(DOCS, "catalogo.png"))
        shot(0, keys + "y").save(os.path.join(DOCS, "figura.png"))
        shot(0, "").save(os.path.join(DOCS, "mandelbrot.png"))

    images = [f for f, _ in frames]
    durations = [d for _, d in frames]
    out = os.path.join(DOCS, "visualizer.gif")
    images[0].save(out, save_all=True, append_images=images[1:],
                   duration=durations, loop=0, optimize=True)
    print("Scritti %s (%d fotogrammi) e le immagini fisse in docs/" % (out, len(images)))


def format_zoom(z):
    if z < 1000:
        return "%.0f" % z
    return "%.1e" % z


if __name__ == "__main__":
    main()
