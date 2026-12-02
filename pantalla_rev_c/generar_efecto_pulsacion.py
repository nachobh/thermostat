"""Genera la pagina 01 usada por Pic_On para probar las teclas + y -.

El fondo 00 permanece intacto. DGUS solo muestra la zona del boton pulsado
de esta pagina, por lo que ambos botones pueden compartir la misma imagen.
"""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


BASE = Path(__file__).parent
SOURCE = BASE / "00_fondo.png"
DESTINATION = BASE / "01_fondo.png"
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"


def main() -> None:
    canvas = Image.open(SOURCE).convert("RGB")
    scale = 4
    for left, symbol in ((28, "−"), (370, "+")):
        # Renderizar a mayor resolucion conserva bordes suaves al reducir.
        tile = Image.new("RGB", (82 * scale, 75 * scale), "#182a3a")
        draw = ImageDraw.Draw(tile)
        draw.rounded_rectangle(
            (0, 0, 82 * scale - 1, 75 * scale - 1),
            radius=18 * scale,
            fill="#9cc94d",
            outline="#d9ef91",
            width=2 * scale,
        )
        font = ImageFont.truetype(FONT, 42 * scale)
        bbox = draw.textbbox((0, 0), symbol, font=font)
        center_x = (82 * scale - (bbox[2] - bbox[0])) / 2 - bbox[0]
        center_y = (75 * scale - (bbox[3] - bbox[1])) / 2 - bbox[1]
        draw.text((center_x, center_y), symbol, font=font, fill="#10202c")
        canvas.paste(tile.resize((82, 75), Image.Resampling.LANCZOS), (left, 253))

    canvas.save(DESTINATION, optimize=True)
    print(DESTINATION)


if __name__ == "__main__":
    main()
