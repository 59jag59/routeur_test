Import("env")
import os, re

# jag : nom du .bin pris dans src/main.cpp (#define VERSION_JAG "V1.00-beta.29/59jag")
# -> RMS_S3_F1ATB_V1.00-beta.29-59jag.bin et ..._merged.bin
# Changer de version ne demande plus de modifier custom_prog_version dans platformio.ini,
# donc pas de recompilation complete : seul le nom du fichier final change.
# Si VERSION_JAG est introuvable, on garde l'ancien comportement (custom_prog_version).
def _version_jag():
    try:
        with open(os.path.join(env.subst("$PROJECT_DIR"), "src", "main.cpp"), encoding="utf-8", errors="ignore") as f:
            m = re.search(r'#define\s+VERSION_JAG\s+"([^"]+)"', f.read())
        if m:
            return re.sub(r'[^A-Za-z0-9._-]', '-', m.group(1))
    except Exception:
        pass
    return env.GetProjectOption("custom_prog_version")

env.Replace(PROGNAME="RMS_S3_F1ATB_%s" % _version_jag())
