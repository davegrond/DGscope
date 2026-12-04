"""Build the app's original seven-segment digit font. Requires fonttools."""

from pathlib import Path

from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen


def horizontal(y, left=123, right=497):
    return [(left, y), (left+40, y+43), (right-40, y+43),
            (right, y), (right-40, y-43), (left+40, y-43)]


def vertical(x, bottom, top):
    return [(x, bottom), (x+43, bottom+40), (x+43, top-40),
            (x, top), (x-43, top-40), (x-43, bottom+40)]


segments = {
    "a": horizontal(751), "g": horizontal(418), "d": horizontal(85),
    "f": vertical(105, 443, 726), "b": vertical(515, 443, 726),
    "e": vertical(105, 110, 393), "c": vertical(515, 110, 393),
}
digits = ["abcdef", "bc", "abdeg", "abcdg", "bcfg",
          "acdfg", "acdefg", "abc", "abcdefg", "abcdfg"]


def glyph(*contours):
    pen = TTGlyphPen(None)
    for contour in contours:
        pen.moveTo(contour[0])
        for point in contour[1:]:
            pen.lineTo(point)
        pen.closePath()
    return pen.glyph()


period = [(52, 50), (103, 50), (126, 74), (126, 123),
          (103, 146), (52, 146), (29, 123), (29, 74)]
punctuation = {
    "space": (240, []),
    "period": (170, [period]),
    "comma": (170, [period, [(47, 42), (105, 42), (56, -28), (20, -28)]]),
    "minus": (540, [horizontal(418, 75, 465)]),
    "plus": (540, [horizontal(418, 75, 465), vertical(270, 245, 363), vertical(270, 473, 591)]),
    "emdash": (620, [horizontal(418, 60, 560)]),
}
cmap = {ord(ch): str(i) for i, ch in enumerate("0123456789")}
cmap.update({ord(" "): "space", ord("."): "period", ord(","): "comma", ord("-"): "minus",
             0x2212: "minus", ord("+"): "plus", 0x2013: "emdash", 0x2014: "emdash"})
glyphs = {".notdef": glyph()}
glyphs.update({str(i): glyph(*(segments[s] for s in shape)) for i, shape in enumerate(digits)})
glyphs.update({name: glyph(*contours) for name, (_, contours) in punctuation.items()})
font = FontBuilder(1000, isTTF=True)
font.setupGlyphOrder(list(glyphs))
font.setupCharacterMap(cmap)
font.setupGlyf(glyphs)
widths = {name: width for name, (width, _) in punctuation.items()}
metrics = {}
for name, outline in glyphs.items():
    xmin = min((x for x, _ in getattr(outline, "coordinates", [])), default=0)
    metrics[name] = (widths.get(name, 620), xmin)
font.setupHorizontalMetrics(metrics)
# Center the digit ink (y=42..794) in the font's 1000-unit line.
font.setupHorizontalHeader(ascent=918, descent=-82)
font.setupNameTable({"familyName": "Zoyi Segments", "styleName": "Regular",
                     "uniqueFontIdentifier": "Zoyi Segments Regular 1.0",
                     "fullName": "Zoyi Segments Regular", "psName": "ZoyiSegments-Regular",
                     "version": "Version 1.0"})
font.setupOS2(sTypoAscender=918, sTypoDescender=-82, usWinAscent=918,
              usWinDescent=82, sCapHeight=794, sxHeight=794)
font.setupPost()
font.font.recalcTimestamp = False
font.font["head"].created = font.font["head"].modified = 3660681600
font.save(Path(__file__).with_name("zoyi-segments.ttf"))
