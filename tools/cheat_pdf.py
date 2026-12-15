#!/usr/bin/env python3
"""docs/ABYSS-cheatsheet.pdf from docs/cheatsheet.html: the same page with a print style (light, A4 landscape, one
page). Needs Playwright with Chromium.   python3 tools/cheat_pdf.py [font size in pt, default 7.5]"""
import re
import sys
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
PT = sys.argv[1] if len(sys.argv) > 1 else "7.5"
CSS = """
@font-face{font-family:IT;src:url(../assets/fonts/InterTight.ttf)}
@font-face{font-family:RJ;src:url(../assets/fonts/rajdhani-latin-700-normal.woff)}
@page{size:A4 landscape;margin:0}
*{box-sizing:border-box}
html,body{background:#fff}
body{margin:0;font-family:IT,sans-serif;color:#16161c;font-size:%(pt)spt;line-height:1.2}
a{color:inherit;text-decoration:none}
.pg{width:297mm;height:210mm;padding:8mm 10mm 7mm;display:flex;flex-direction:column;overflow:hidden}
header{display:flex;align-items:center;gap:5mm;background:#101116;color:#f4f4f6;border-radius:3mm;padding:2.2mm 5mm;margin-bottom:3mm}
header img{width:22mm;height:22mm;border-radius:1.5mm}
header h1{margin:1mm 0 0;font-size:15pt;font-weight:700;font-family:RJ,IT,sans-serif}
header .sub{color:#a9a9b4;letter-spacing:1.5pt;font-size:8pt}
header .right{margin-left:auto;text-align:right;color:#a9a9b4;font-size:8pt;line-height:1.5}
.cols{display:grid;grid-template-columns:0.98fr 1.32fr 0.95fr;gap:5mm;flex:1}
.cols>div{min-width:0}
h2{font-family:RJ,IT,sans-serif;font-size:10pt;margin:0 0 1.2mm;text-transform:uppercase;letter-spacing:.8pt;color:#c0189e;border-bottom:.4mm solid #22c8d8;padding-bottom:.6mm}
section{margin-bottom:2.6mm}
table{border-collapse:collapse;width:100%%}
td,th{padding:.45mm 1.2mm;vertical-align:top;text-align:left}
tr:nth-child(even) td{background:#f6f0f8}
th{font-size:7.2pt;color:#77778a;font-weight:600;text-transform:uppercase;letter-spacing:.4pt}
td.k{font-weight:700;white-space:nowrap;color:#101116}
.pages td{font-size:7.6pt;white-space:nowrap}
.pages td.n{color:#9a9aa8;width:5mm}
.btn{display:inline-block;font-weight:700;font-size:7.2pt;border:.3mm solid #101116;border-radius:1mm;padding:0 1mm;line-height:1.35}
.note{color:#55556a;font-size:7.8pt;margin:1mm 0 0}
.note b{color:#16161c}
.pre{columns:2;column-gap:4mm;margin:0;padding-left:5mm}
.pre li{margin:.15mm 0}
.tag{color:#c0189e;font-size:7.2pt}
.box{background:#101116;color:#f4f4f6;border-radius:2mm;padding:2.2mm 3mm}
.box b{color:#22c8d8}
footer{color:#9a9aa8;font-size:7.2pt;display:flex;justify-content:space-between;margin-top:1mm}
""" % {"pt": PT}


def main():
    src = (ROOT / "docs" / "cheatsheet.html").read_text()
    html = re.sub(r"<style>.*?</style>", "<style>" + CSS + "</style>", src, count=1, flags=re.S)
    html = html.replace(' · <a href="ABYSS-cheatsheet.pdf">PDF to print</a>', "")
    tmp = ROOT / "docs" / ".cheat_print.html"
    tmp.write_text(html)
    out = ROOT / "docs" / "ABYSS-cheatsheet.pdf"
    try:
        with sync_playwright() as p:
            b = p.chromium.launch()
            pg = b.new_page()
            pg.goto(tmp.as_uri())
            pg.wait_for_timeout(400)
            pg.pdf(path=str(out), format="A4", landscape=True, print_background=True, prefer_css_page_size=True)
            b.close()
    finally:
        tmp.unlink()
    print(out)


if __name__ == "__main__":
    main()
