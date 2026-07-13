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

    def text(self, xy, text, font, fill=BLACK, anchor=None, bold=False, stroke_width=1):
        # The bundled default font has no separate bold weight, so bold is
        # faked with a matching-color stroke around the glyph outline.
        if bold:
            self.draw.text(xy, text, font=font, fill=fill, anchor=anchor, stroke_width=stroke_width, stroke_fill=fill)
        else:
            self.draw.text(xy, text, font=font, fill=fill, anchor=anchor)

    def text_centered(self, rect, text, font, fill=BLACK, bold=False, stroke_width=1):
        cx = rect.x + rect.w / 2
        cy = rect.y + rect.h / 2
        self.text((cx, cy), text, font=font, fill=fill, anchor="mm", bold=bold, stroke_width=stroke_width)

    def text_width(self, text, font) -> float:
        return self.draw.textlength(text, font=font)

    def line(self, xy, fill=BLACK, width=1):
        self.draw.line(xy, fill=fill, width=width)

    def rectangle(self, xy, outline=BLACK, fill=None, width=1):
        self.draw.rectangle(xy, outline=outline, fill=fill, width=width)

    def rounded_rectangle(self, xy, radius, outline=BLACK, fill=None, width=1):
        self.draw.rounded_rectangle(xy, radius=radius, outline=outline, fill=fill, width=width)

    def ellipse(self, xy, outline=BLACK, fill=None, width=1):
        self.draw.ellipse(xy, outline=outline, fill=fill, width=width)

    def polygon(self, xy, outline=BLACK, fill=None):
        self.draw.polygon(xy, outline=outline, fill=fill)

    def arc(self, xy, start, end, fill=BLACK, width=1):
        self.draw.arc(xy, start, end, fill=fill, width=width)

    def bitmap(self, xy, image):
        """Pastes a black/white PIL image (e.g. a loaded icon PNG), treating
        black pixels as opaque foreground and white as transparent."""
        mask = image.convert("L").point(lambda p: 255 if p < 128 else 0)
        self.image.paste(BLACK, (round(xy[0]), round(xy[1])), mask=mask)

    def save(self, path):
        # Threshold (not dither) to pure black/white: crisp for text/UI, unlike
        # Floyd-Steinberg dithering which is meant for photographic content.
        mono = self.image.convert("1", dither=Image.NONE)
        mono.save(path)
