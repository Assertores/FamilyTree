"""Renders the wireframes of SPK 0003 into out/.

Salt: sent to the public PlantUML server, saved as PNG and SVG.
Wireloom: written into an HTML page that loads Wireloom from jsDelivr; open it in a browser.
"""
import html
import pathlib
import string
import sys
import urllib.request
import zlib

HERE = pathlib.Path(__file__).parent
OUT = HERE / "out"
SERVER = "https://www.plantuml.com/plantuml"
WIRELOOM_VERSION = "0.7.0"

# PlantUML's own base64 alphabet.
_PLANTUML_ALPHABET = string.digits + string.ascii_uppercase + string.ascii_lowercase + "-_"


def plantuml_encode(text: str) -> str:
    compressor = zlib.compressobj(9, zlib.DEFLATED, -15)
    data = compressor.compress(text.encode("utf-8")) + compressor.flush()
    result = []
    for i in range(0, len(data), 3):
        chunk = data[i:i + 3] + b"\0" * (3 - len(data[i:i + 3]))
        b1, b2, b3 = chunk
        for value in (b1 >> 2, ((b1 & 0x3) << 4) | (b2 >> 4), ((b2 & 0xF) << 2) | (b3 >> 6), b3 & 0x3F):
            result.append(_PLANTUML_ALPHABET[value])
    return "".join(result)


def render_salt(source: pathlib.Path) -> None:
    encoded = plantuml_encode(source.read_text(encoding="utf-8"))
    for kind in ("png", "svg"):
        request = urllib.request.Request(f"{SERVER}/{kind}/{encoded}", headers={"User-Agent": "spike-render"})
        with urllib.request.urlopen(request) as response:
            (OUT / f"{source.stem}.{kind}").write_bytes(response.read())
    print(f"{source.name}: {OUT / source.stem}.png and .svg")


def render_wireloom(source: pathlib.Path) -> None:
    text = source.read_text(encoding="utf-8")
    page = f"""<!doctype html>
<meta charset="utf-8">
<title>{html.escape(source.name)}</title>
<style>
  body {{ font-family: sans-serif; margin: 1rem; display: grid; grid-template-columns: 1fr 1fr; gap: 1rem; }}
  textarea {{ width: 100%; height: 90vh; font-family: monospace; }}
  #error {{ color: #b00; white-space: pre-wrap; }}
</style>
<div><textarea id="source" spellcheck="false">{html.escape(text)}</textarea></div>
<div><div id="error"></div><div id="view"></div></div>
<script type="module">
  import wireloom from "https://cdn.jsdelivr.net/npm/wireloom@{WIRELOOM_VERSION}/+esm";
  wireloom.initialize({{ theme: "default" }});
  const source = document.getElementById("source");
  async function draw() {{
    try {{
      const {{ svg }} = await wireloom.render("w", source.value);
      document.getElementById("view").innerHTML = svg;
      document.getElementById("error").textContent = "";
    }} catch (e) {{
      document.getElementById("error").textContent = e.line ? `line ${{e.line}}, column ${{e.column}}: ${{e.message}}` : String(e);
    }}
  }}
  source.addEventListener("input", draw);
  draw();
</script>
"""
    target = OUT / f"{source.stem}.html"
    target.write_text(page, encoding="utf-8")
    print(f"{source.name}: {target}")


def main() -> int:
    OUT.mkdir(exist_ok=True)
    for source in sorted(HERE.glob("*.puml")):
        render_salt(source)
    for source in sorted(HERE.glob("*.wireloom")):
        render_wireloom(source)
    return 0


if __name__ == "__main__":
    sys.exit(main())
