#!/usr/bin/env python3
"""Sestaví dokumentace.pdf z obsah.html, styl.css a ../../shared/protocol.asn1.

Použití: python3 build.py [cesta/k/chromiu]
Potřebuje prohlížeč na bázi Chromia (tisk do PDF) a pdfinfo z balíku poppler.
"""
import html, pathlib, re, shutil, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).resolve().parent
GOLD = "#bb8d0a"

# ---- Obrázky (SVG) ----

def box(x, y, w, h, text, sub="", fill="#fff"):
    cy = y + h / 2 + (4 if not sub else -2)
    out = (f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="{fill}" stroke="#222"/>'
           f'<text x="{x + w / 2}" y="{cy}" text-anchor="middle" font-weight="600">{text}</text>')
    if sub:
        out += f'<text x="{x + w / 2}" y="{cy + 14}" text-anchor="middle" class="s">{sub}</text>'
    return out

def arrow(d, lines=(), x=0, y=0, anchor="middle", dash=False):
    out = (f'<path d="{d}" fill="none" stroke="#222" marker-end="url(#a)"'
           + (' stroke-dasharray="4 3"' if dash else "") + "/>")
    for i, t in enumerate(lines):
        out += f'<text x="{x}" y="{y + 12 * i}" text-anchor="{anchor}" class="l">{t}</text>'
    return out

def svg(w, h, *parts):
    return (f'<svg viewBox="0 0 {w} {h}" style="width:{w * 0.75:.0f}pt"><defs><marker id="a" viewBox="0 0 8 8" '
            'refX="7" refY="4" markerWidth="8" markerHeight="8" orient="auto">'
            '<path d="M0 0L8 4L0 8z" fill="#222"/></marker></defs>' + "".join(parts) + "</svg>")

def fig_states():
    return svg(560, 440,
        arrow("M280 5V34", ["TCP spojení"], 290, 20, "start"),
        box(205, 36, 150, 38, "připojeno"),
        arrow("M280 74V124", ["HELLO / WELCOME lobby"], 290, 102, "start"),
        box(205, 126, 150, 38, "lobby"),
        arrow("M250 164V218", ["CREATE /", "JOINED id 0"], 243, 186, "end"),
        box(205, 220, 150, 38, "místnost", ),
        arrow("M280 258V312", ["OPPONENT_JOINED"], 290, 288, "start"),
        box(205, 314, 150, 50, "hra", "výběr, kolo, mezikolo"),
        arrow("M310 220V166", ["LEAVE / LEFT"], 317, 196, "start"),
        arrow("M355 340C500 340 500 145 357 145", ["MATCH_ENDED", "nebo LEAVE"], 470, 240, "start"),
        arrow("M205 145C75 145 75 332 203 332", ["JOIN /", "JOINED id 1"], 116, 234, "start"),
        arrow("M205 55C-15 55 -15 352 203 352", ["HELLO /", "WELCOME game"], 85, 66, "end"),
        arrow("M280 364V412", ["QUIT / BYE QUIT"], 290, 392, "start"),
        '<text x="280" y="430" text-anchor="middle" class="s">konec spojení</text>')

def fig_link():
    return svg(600, 215,
        box(10, 80, 120, 44, "odpojeno"), box(235, 10, 130, 44, "připojování"),
        box(460, 80, 130, 44, "připojeno"), box(235, 155, 130, 44, "obnovování"),
        arrow("M70 80C80 35 160 30 233 30", ["adresa, port, nick"], 125, 30),
        arrow("M365 30C450 30 520 40 525 78", ["WELCOME"], 482, 30, "start"),
        arrow("M525 124C520 175 440 180 367 180", ["15 s ticha, pád,", "BYE TIMEOUT"], 505, 172, "start"),
        arrow("M330 155C340 115 400 100 458 100", ["WELCOME"], 385, 128, "start"),
        arrow("M235 180C160 180 80 175 70 126", ["70 s bez", "úspěchu"], 82, 178, "end"),
        arrow("M285 54C270 85 200 96 132 96", ["FAIL, chyba"], 222, 78, "end"),
        arrow("M270 155C265 128 310 128 305 153", ["každé 2 s"], 280, 122, "middle"))

def fig_server():
    return svg(600, 270,
        box(20, 10, 110, 40, "main", "signály"), box(20, 90, 110, 40, "config"), box(20, 170, 110, 40, "log"),
        box(220, 10, 170, 50, "net::Server", "poll(), časovače"),
        box(450, 10, 140, 50, "net::Connection", "in, out, prohřešky"),
        box(220, 105, 170, 50, "lobby::Lobby", "hráči, místnosti, limity"),
        box(450, 105, 140, 50, "session::Player", "nick, spojení"),
        box(220, 200, 170, 50, "lobby::Room", "verze v, pauza"),
        box(450, 200, 140, 50, "rules::Match", "pravidla, bez soketů"),
        arrow("M130 30H218"), arrow("M390 35H448"),
        arrow("M305 60V103", ["onLine()"], 312, 86, "start"),
        arrow("M390 130H448"), arrow("M305 155V198", ["act()"], 312, 181, "start"),
        arrow("M390 225H448", ["apply()"], 419, 217),
        arrow("M520 105V62", ["send()"], 527, 88, "start"))

def fig_client():
    return svg(600, 150,
        box(10, 15, 130, 44, "vlákno čtení", "Socket.Receive"), box(10, 95, 130, 44, "vlákno zápisu", "Socket.Send"),
        box(215, 15, 150, 44, "ConcurrentQueue", "NetEvent"), box(215, 95, 150, 44, "BlockingCollection", "řádky k odeslání"),
        box(445, 50, 145, 54, "hlavní vlákno", "Session, GameModel, UI"),
        arrow("M140 37H213"), arrow("M365 37C410 37 420 60 443 66", ["Poll()"], 425, 40, "start"),
        arrow("M445 90C420 96 410 117 367 117", ["Send()"], 425, 118, "start"), arrow("M215 117H142"))

def fig_board():
    R, r, out = 2, 30, []
    for q in range(-R, R + 1):
        for s in range(-R, R + 1):
            if abs(q + s) > R: continue
            cx, cy = 160 + r * 3 ** .5 * (q + s / 2), 135 + r * 1.5 * s
            pts = " ".join(f"{cx + a * r:.1f},{cy + b * r:.1f}" for a, b in
                           ((0, -1), (.866, -.5), (.866, .5), (0, 1), (-.866, .5), (-.866, -.5)))
            fill = "#f3e3b0" if q == s == 0 else "#fff"
            out.append(f'<polygon points="{pts}" fill="{fill}" stroke="#777"/>'
                       f'<text x="{cx:.1f}" y="{cy + 4:.1f}" text-anchor="middle" class="l">{q},{s}</text>')
    return svg(320, 270, *out)

# ---- Titulní strana ----

def cover_digits():
    def run(x, y, size, gap, text):
        out = ""
        for ch in text:
            w = size * .62
            if ch == "0":
                t = size * .16
                out += (f'<rect x="{x + t / 2}" y="{y + t / 2}" width="{w - t}" height="{size - t}" rx="{(w - t) / 2}"'
                        f' fill="none" stroke="#ededed" stroke-width="{t}"/>')
                x += w + gap
            else:
                out += f'<rect x="{x}" y="{y}" width="{size * .16}" height="{size}" rx="{size * .08}" fill="#ededed"/>'
                x += size * .16 + gap
        return out
    top = run(230, 205, 20, 6, "1101001") + run(38, 232, 28, 7, "1010110001110010") + run(330, 200, 60, 14, "110001")
    top += run(38, 268, 44, 9, "10101") + run(178, 268, 64, 12, "10101") + run(368, 268, 190, 26, "10")
    bottom = run(38, 582, 20, 6, "110100111011010") + run(38, 610, 42, 10, "0110001") + run(265, 572, 80, 14, "101")
    bottom += run(38, 664, 70, 14, "11100101") + run(398, 582, 150, 24, "01")
    return ('<svg class="digits" viewBox="0 0 595 842">' + top + bottom + "</svg>")

# ---- ASN.1 ----

KEYWORDS = ("DEFINITIONS|AUTOMATIC|TAGS|BEGIN|END|SEQUENCE|CHOICE|ENUMERATED|INTEGER|BOOLEAN|NULL|OPTIONAL|"
            "VisibleString|SIZE|FROM|OF")

def asn1(text):
    out = []
    for line in text.rstrip("\n").split("\n"):
        code, sep, comment = line.partition("--")
        code = re.sub(rf"\b({KEYWORDS})\b", r"<b>\1</b>", html.escape(code, quote=False))
        if not code.strip() and comment.startswith((" =====", " -----")):
            out.append(f'<div class="sec">{html.escape(sep + comment)}</div>')
        else:
            tail = f"<i>{html.escape(sep + comment, quote=False)}</i>" if sep else ""
            out.append(f"<div>{code}{tail}</div>" if line else "<div>&nbsp;</div>")
    return '<div class="code asn">' + "".join(out) + "</div>"

# ---- Sestavení ----

def prepare():
    body = (HERE / "obsah.html").read_text()
    module = (HERE / "../../shared/protocol.asn1").read_text()
    # Úvodní komentář s pravidly zápisu je v textu kapitoly, do výpisu jde jen modul
    module = module[module.index("Agon-Protocol DEFINITIONS"):]
    figs = {"states": fig_states, "link": fig_link, "server": fig_server, "client": fig_client, "board": fig_board}
    body = re.sub(r"\{\{fig:(\w+)\}\}", lambda m: figs[m[1]](), body)
    body = body.replace("{{cover}}", cover_digits()).replace("{{asn1}}", asn1(module))

    toc, pages_css, chapter, section = [], [], 0, 0
    def heading(m):
        nonlocal chapter, section
        level, title = m[1], m[2]
        if level == "1":
            chapter, section = chapter + 1, 0
            toc.append((1, f"c{chapter}", str(chapter), title))
            pages_css.append(f'@page ch{chapter} {{ @top-right {{ content: "{chapter}\\2002 {title}"; }} }}')
            opening = "</section>" if chapter > 1 else ""
            return (f'{opening}<section style="page:ch{chapter}"><header class="chap" id="c{chapter}">'
                    f"<h1>{title}</h1><span class=rule></span><span class=num>{chapter}</span></header>")
        section += 1
        ref = f"{chapter}.{section}"
        toc.append((2, f"s{chapter}-{section}", ref, title))
        return f'<h2 id="s{chapter}-{section}"><span>{ref}</span>{title}</h2>'
    body = re.sub(r"<h([12])>(.*?)</h\1>", heading, body) + "</section>"
    return body, toc, "\n".join(pages_css)

def render(browser, body, toc, css, numbers, pdf, tmp):
    rows = "".join(f'<a class="t{lv}" href="#{ref}"><span class=n>{no}</span><span>{title}</span>'
                   f'<span class=dots></span><span>{numbers.get(ref, "")}</span></a>' for lv, ref, no, title in toc)
    page = (f'<!doctype html><html lang="cs"><meta charset="utf-8"><title>Agon – dokumentace</title><style>'
            f'{(HERE / "styl.css").read_text()}{css}</style>{body.replace("{{toc}}", rows)}</html>')
    src = tmp / "doc.html"
    src.write_text(page)
    subprocess.run([browser, "--headless", "--no-first-run", f"--user-data-dir={tmp / 'profile'}", "--no-pdf-header-footer",
                    f"--print-to-pdf={pdf}", src.as_uri()], check=True, capture_output=True, timeout=60)

def main():
    names = ["chromium", "google-chrome-stable", "google-chrome", "brave", "/opt/ecosia/chrome"]
    browser = sys.argv[1] if len(sys.argv) > 1 else next((b for b in map(shutil.which, names) if b), None)
    if not browser:
        sys.exit("nenalezen prohlížeč na bázi Chromia, zadejte cestu jako argument")
    body, toc, css = prepare()
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
        tmp = pathlib.Path(d)
        # Některé prohlížeče s čerstvým profilem otevřou místo stránky uvítání, proto běh naprázdno
        render(browser, body, toc, css, {}, tmp / "0.pdf", tmp)
        # Dva průchody: z prvního se zjistí čísla stran pro obsah
        render(browser, body, toc, css, {}, tmp / "1.pdf", tmp)
        dests = subprocess.run(["pdfinfo", "-dests", tmp / "1.pdf"], check=True, capture_output=True, text=True).stdout
        numbers = {m[2]: int(m[1]) - 1 for m in re.finditer(r'^\s*(\d+)\s+\[.*?\]\s+"(.*?)"', dests, re.M)}
        missing = [ref for _, ref, _, _ in toc if ref not in numbers]
        if missing:
            sys.exit(f"v PDF chybí cíle {missing}")
        render(browser, body, toc, css, numbers, HERE / "dokumentace.pdf", tmp)
    print(HERE / "dokumentace.pdf")

if __name__ == "__main__":
    main()
