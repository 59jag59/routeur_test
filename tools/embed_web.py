# ******************************************************************************
# Génère src/generated/WebFiles.h à partir du dossier web/ (avant chaque build)
# Toutes les pages HTML / JS / CSS sont COMPRESSÉES EN GZIP et servies avec
# "Content-Encoding: gzip" : moins de flash, moins de RAM, pages plus rapides.
# Chaque ressource est une structure WebGz { data, len } du même nom qu'avant
# (pageHtmlHome, JS_Commun, CommunCSS...) : les appels de Server.cpp ne changent pas.
# ******************************************************************************
import gzip
from pathlib import Path

Import("env")
ROOT = Path(env["PROJECT_DIR"])
WEB_DIR = ROOT / "web"
OUT = ROOT / "src" / "generated" / "WebFiles.h"

# Ressources obligatoires
FILES = {
    "pageHtmlActions": "pageHtmlActions.html",
    "pageHtmlBrute": "pageHtmlBrute.html",
    "pageHtmlWifi": "pageHtmlWifi.html",
    "pageHtmlExport": "pageHtmlExport.html",
    "pageHtmlHeure": "pageHtmlHeure.html",
    "pageHtmlHome": "pageHtmlHome.html",
    "pageHtmlOTA": "pageHtmlOTA.html",
    "pageHtmlTerminal": "pageHtmlTerminal.html",
    "pageHtmlPara": "pageHtmlPara.html",
    "pageHtmlCleAcces": "pageHtmlCleAcces.html",
    "pageHtmlG_Sheet": "pageHtmlG_Sheet.html",
    "CommunCSS": "CommunCSS.css",
    "HomeCSS": "HomeCSS.css",
    "Favicon": "favicon.ico",
    "JS_Para": "JS_Para.js",
    "JS_Brute": "JS_Brute.js",
    "JS_Commun": "JS_Commun.js",
    "JS_Home": "JS_Home/JS_Home.js",
    "JS_Action": "JS_Actions/JS_Action.js",
    "JS_boolean": "JS_Actions/JS_boolean.js",
    "JS_paraBloc": "JS_Actions/JS_paraBloc.js",
    "JS_carteGraphEnergie": "JS_Home/JS_carteGraphEnergie.js",
    "JS_carteGraphEnsoleillement": "JS_Home/JS_carteGraphEnsoleillement.js",
    "JS_carteGraphHistorique": "JS_Home/JS_carteGraphHistorique.js",
    "JS_carteJauge": "JS_Home/JS_carteJauge.js",
    "JS_carteTableauOuvertures": "JS_Home/JS_carteTableauOuvertures.js",
    "JS_carteTableauPuissance": "JS_Home/JS_carteTableauPuissance.js",
}

# Ressources facultatives : absentes -> len = 0
OPTIONAL = {
    "Dashboard": "dashboard.html",   # dashboard builder servi sur "/" (DashboardCompat.h)
}


def byte_array(symbol, data):
    lines = [",".join(str(b) for b in data[i:i + 32]) for i in range(0, len(data), 32)]
    body = ",\n".join(lines) if lines else "0"
    return (
        f"static const uint8_t {symbol}_gz[] PROGMEM = {{\n{body}\n}};\n"
        f"static const WebGz {symbol} = {{ {symbol}_gz, {len(data)} }};\n\n"
    )


# Vérifie tout d'un coup et affiche clairement ce qui manque
manquants = [f for f in FILES.values() if not (WEB_DIR / f).is_file()]
if manquants:
    print("\n" + "=" * 70)
    print(f"ERREUR embed_web.py : {len(manquants)} fichier(s) manquant(s) dans {WEB_DIR}")
    for f in manquants:
        print(f"   MANQUANT : web/{f}")
    print("Contenu actuel du dossier web :")
    for f in sorted(WEB_DIR.rglob("*")):
        if f.is_file():
            print(f"   {f.relative_to(WEB_DIR)}")
    print("=" * 70 + "\n")
    raise FileNotFoundError("Fichier(s) manquant(s) : " + ", ".join(manquants))

parts = [
    "// Fichier généré automatiquement par tools/embed_web.py. Ne pas modifier.\n",
    "#pragma once\n",
    "#include <Arduino.h>\n\n",
    "// Ressource web compressée en gzip (len = 0 si fichier facultatif absent)\n",
    "struct WebGz {\n  const uint8_t *data;\n  size_t len;\n};\n\n",
]

total_src = total_gz = 0
for symbol, filename in list(FILES.items()) + list(OPTIONAL.items()):
    path = WEB_DIR / filename
    if path.is_file():
        src = path.read_bytes()
        data = gzip.compress(src, compresslevel=9, mtime=0)
        total_src += len(src)
        total_gz += len(data)
    else:
        data = b""
        print(f"{filename} absent : {symbol} vide")
    parts.append(byte_array(symbol, data))

OUT.parent.mkdir(parents=True, exist_ok=True)
nouveau = "".join(parts)
# N'écrit que si le contenu change : évite de recompiler Server.cpp pour rien
if not OUT.is_file() or OUT.read_text(encoding="utf-8") != nouveau:
    OUT.write_text(nouveau, encoding="utf-8", newline="\n")
    print(f"Ressources web intégrées (gzip) : {total_src} o -> {total_gz} o : {OUT}")
else:
    print(f"Ressources web inchangées ({total_gz} o gzip)")
