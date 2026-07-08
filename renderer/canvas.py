"""Drawing surface for the dashboard. Wraps Pillow so widgets never touch PIL directly."""

from PIL import Image, ImageDraw

BLACK = 0
WHITE = 255


class Canvas:
    def __init__(self, width: int, height: int):
        self.width = width
        self.height = height
        self.image = Image.new("L", (width, height), color=WHITE)
        self.draw = ImageDraw.Draw(self.image)

    def text(self, xy, text, font, fill=BLACK, anchor=None):
        self.draw.text(xy, text, font=font, fill=fill, anchor=anchor)

    def line(self, xy, fill=BLACK, width=1):
        self.draw.line(xy, fill=fill, width=width)

    def rectangle(self, xy, outline=BLACK, fill=None, width=1):
        self.draw.rectangle(xy, outline=outline, fill=fill, width=width)

    def save(self, path):
        # Threshold (not dither) to pure black/white: crisp for text/UI, unlike
        # Floyd-Steinberg dithering which is meant for photographic content.
        mono = self.image.convert("1", dither=Image.NONE)
        mono.save(path)
