# check_style.py: checks a mod's player-facing text for the slips that reached releases. Exit code 1 if any is found.
# Usage: python tools/docs/check_style.py [<mod folder> ...]     (no folder: every tracked mod and the root README)
#
# Player-facing text is a mod's README.md, the release and Nexus pages of its current version (docs/releases/*v<version from mod.json>*.md) and the string
# literals in its src/ (menu titles and help; log lines and comments are left out). Rules (docs/MAINTAINING_DOCS.md, "Writing for players"):
#   pronoun   Spider-Man (or the player, the decoy) is named, never "he", "him", "his" or "himself". Aimed Webs 1.0.0 shipped "he sticks to the surface" in its
#             release notes and menu help (2026-12-21); Echoes of Time's notes were caught the same way (2026-11-21).
#   menu      settings are under MODS, so a menu path reads "MODS > <MOD NAME>", never "Settings > <MOD NAME>" (AGENTS.md rule 13).
# Code spans and fenced code in Markdown are skipped. A line can opt out with "style: ok" in it (an HTML comment in Markdown, a comment in C++).
import json, os, re, subprocess, sys

RULES = [
    ('pronoun', re.compile(r'\b(he|him|his|himself)\b', re.I)),
    ('menu', re.compile(r'\bSettings\s*>\s*[A-Z]')),
]
LITERAL = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
SKIP_LINE = re.compile(r'^\s*(//|#\s*include)|\bLOG\s*\(|\bLog\s*\(|printf\s*\(')

def markdown(path):
    text = open(path, encoding='utf8', errors='ignore').read()
    text = re.sub(r'(?s)```.*?```', lambda m: '\n' * m.group(0).count('\n'), text)
    for n, line in enumerate(text.split('\n'), 1):
        if 'style: ok' in line: continue
        yield n, re.sub(r'`[^`\n]*`', '', line)

def source(path):
    for n, line in enumerate(open(path, encoding='utf8', errors='ignore'), 1):
        if 'style: ok' in line or SKIP_LINE.search(line): continue
        for m in LITERAL.finditer(line): yield n, m.group(1)

def files(mod):
    out = []
    if os.path.isfile(os.path.join(mod, 'README.md')): out.append(os.path.join(mod, 'README.md'))
    # Release pages of the version in mod.json only: pages already published stay as they were (they were true when written).
    rel, version = os.path.join(mod, 'docs', 'releases'), ''
    try: version = json.load(open(os.path.join(mod, 'mod.json'), encoding='utf-8-sig')).get('version', '')
    except (OSError, ValueError): pass
    if os.path.isdir(rel) and version:
        out += [os.path.join(rel, f) for f in sorted(os.listdir(rel)) if f.endswith('.md') and re.search(r'v' + re.escape(version) + r'(?!\d|\.\d)', f)]
    src = os.path.join(mod, 'src')
    for root, _, names in os.walk(src):
        out += [os.path.join(root, f) for f in sorted(names) if f.endswith(('.cpp', '.h', '.inc'))]
    return out

def main(args):
    if args: mods = [a.rstrip('\\/.') or '.' for a in args]
    else:
        tracked = subprocess.check_output(['git', 'ls-files', '*/mod.json']).decode().split()
        mods = sorted({os.path.dirname(t) for t in tracked})
    paths = [p for m in mods for p in files(m)]
    if not args and os.path.isfile('README.md'): paths.insert(0, 'README.md')
    hits = []
    for p in paths:
        lines = markdown(p) if p.endswith('.md') else source(p)
        for n, text in lines:
            for name, rx in RULES:
                m = rx.search(text)
                if m: hits.append(f'{p}:{n}: {name}: "{m.group(0)}" in: {text.strip()[:140]}')
    for h in hits: print(h)
    print(len(hits), 'style slips in', len(paths), 'files')
    return 1 if hits else 0

if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
