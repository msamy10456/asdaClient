# -*- coding: utf-8 -*-
"""
translate_ar_ai.py — AI-powered batch translator for Asda Reborn (AstoryClient) L10N overlays.

Reads all exported English DataTable CSVs from:
    RawAssets/Text/L10N/_en_export/DT_Loc_<Table>_en.csv
Translates unique strings to natural, accurate MMORPG Arabic using Gemini or OpenAI-compatible APIs,
preserves all formatting tags (<FC=...>, </F>, %d, %s, [ssN], [sdN], {0}, \\n),
caches every translated string in RawAssets/Text/L10N/ar/_ar_translation_cache.json (safe resume!),
and writes:
    RawAssets/Text/L10N/ar/DT_Loc_<Table>_ar.csv

Usage:
  1) With Gemini API (recommended):
       set GEMINI_API_KEY=YOUR_KEY
       python Tools/translate_ar_ai.py

  2) With OpenAI-compatible API:
       set OPENAI_API_KEY=YOUR_KEY
       python Tools/translate_ar_ai.py --provider openai

  3) Translate specific tables first (fast test):
       python Tools/translate_ar_ai.py --only MapTable,jobtype,WarRank,ExtraMenu,GameText

  4) After translation finishes, import all Arabic DataTables into Unreal:
       set ASDA_LANG=ar
       "C:\\Program Files\\Epic Games\\UE_5.8\\Engine\\Binaries\\Win64\\UnrealEditor-Cmd.exe" ^
         "D:\\game\\Newfolder2\\AstoryClient\\AsdaReborn.uproject" ^
         -ExecutePythonScript="D:\\game\\Newfolder2\\AstoryClient\\Tools\\import_text_lang.py" ^
         -NullRHI -unattended -nop4 -nosplash
"""
import argparse
import csv
import glob
import json
import os
import re
import sys
import time
import urllib.error
import urllib.request

csv.field_size_limit(10 ** 9)

TOOLS_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(TOOLS_DIR)
EN_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Text", "L10N", "_en_export")
AR_DIR = os.path.join(PROJECT_DIR, "RawAssets", "Text", "L10N", "ar")
CACHE_PATH = os.path.join(AR_DIR, "_ar_translation_cache.json")

# Tags and printf placeholders that MUST remain intact in the Arabic output.
TOKEN_RE = re.compile(
    r"(<[^>]+>|%\d*\.?\d*[sdifuxX]|%%|\[[a-zA-Z]{1,4}\d+\]|\{\d+\}|\\n)"
)

SYSTEM_PROMPT = """You are a professional Arabic MMORPG localization translator for the game Asda Story / Asda 2 (Asda Reborn).
Translate each English string in the input JSON array into clear, natural, accurate Modern Standard Arabic suited for an MMORPG UI, items, skills, monsters, NPCs, maps, and quests.

STRICT RULES:
1. Preserve ALL formatting tags, color tags, placeholders, and escape sequences EXACTLY as they appear (e.g., <FC=...>, </F>, %d, %s, %.1f, %%, [ss1], [sd1], {0}, \\n).
2. Keep proper fantasy/technical terms natural in Arabic (e.g. HP -> نقاط الحياة or HP, MP -> نقاط السحر or MP, PK -> PK, NPC names transliterated cleanly in Arabic, item/skill names descriptive and clear).
3. Do NOT translate pure numbers, symbols, or empty strings.
4. Return ONLY a valid JSON array of strings of the EXACT same length and order as the input JSON array, with no markdown fences or extra commentary."""


def extract_tokens(text: str) -> list[str]:
    return TOKEN_RE.findall(text)


def protect_tokens(text: str) -> tuple[str, list[str]]:
    tokens = []

    def _repl(m):
        idx = len(tokens)
        tokens.append(m.group(0))
        return f"__T{idx}__"

    return TOKEN_RE.sub(_repl, text), tokens


def restore_tokens(text: str, tokens: list[str]) -> str | None:
    for idx, tok in enumerate(tokens):
        placeholder = f"__T{idx}__"
        if placeholder not in text:
            return None
        text = text.replace(placeholder, tok, 1)
    return text


def call_gemini(batch: list[str], api_key: str, model: str) -> list[str]:
    url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
    payload = {
        "systemInstruction": {"parts": [{"text": SYSTEM_PROMPT}]},
        "contents": [{"parts": [{"text": json.dumps(batch, ensure_ascii=False)}]}],
        "generationConfig": {
            "temperature": 0.1,
            "responseMimeType": "application/json",
        },
    }
    req = urllib.request.Request(
        url,
        data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=90) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    raw = data["candidates"][0]["content"]["parts"][0]["text"]
    return json.loads(raw)


def call_openai(batch: list[str], api_key: str, model: str, base_url: str) -> list[str]:
    url = base_url.rstrip("/") + "/chat/completions"
    payload = {
        "model": model,
        "temperature": 0.1,
        "messages": [
            {"role": "system", "content": SYSTEM_PROMPT},
            {"role": "user", "content": json.dumps(batch, ensure_ascii=False)},
        ],
    }
    req = urllib.request.Request(
        url,
        data=json.dumps(payload).encode("utf-8"),
        headers={
            "Content-Type": "application/json",
            "Authorization": f"Bearer {api_key}",
        },
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=90) as resp:
        data = json.loads(resp.read().decode("utf-8"))
    raw = data["choices"][0]["message"]["content"].strip()
    if raw.startswith("```"):
        raw = re.sub(r"^```[a-zA-Z]*\n|\n```$", "", raw)
    return json.loads(raw)


def translate_batch(batch: list[str], args) -> list[str]:
    protected = [protect_tokens(s) for s in batch]
    masked_inputs = [p[0] for p in protected]

    for attempt in range(4):
        try:
            if args.provider == "gemini":
                out = call_gemini(masked_inputs, args.api_key, args.model)
            else:
                out = call_openai(masked_inputs, args.api_key, args.model, args.openai_base_url)

            if not isinstance(out, list) or len(out) != len(batch):
                raise ValueError(f"Expected {len(batch)} items, got {type(out)} len={len(out) if isinstance(out, list) else 'N/A'}")

            restored = []
            for orig, (_, tokens), tr in zip(batch, protected, out):
                res = restore_tokens(str(tr), tokens)
                restored.append(res if res is not None else orig)
            return restored
        except (urllib.error.HTTPError, urllib.error.URLError, ValueError, json.JSONDecodeError) as e:
            wait = 2 ** (attempt + 1)
            print(f"  [retry {attempt+1}/4] {e} — waiting {wait}s", file=sys.stderr)
            time.sleep(wait)

    raise RuntimeError("Batch translation failed after retries")


def load_cache() -> dict[str, str]:
    if os.path.exists(CACHE_PATH):
        with open(CACHE_PATH, "r", encoding="utf-8") as f:
            return json.load(f)
    return {}


def save_cache(cache: dict[str, str]) -> None:
    os.makedirs(AR_DIR, exist_ok=True)
    tmp = CACHE_PATH + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(cache, f, ensure_ascii=False, indent=1)
    os.replace(tmp, CACHE_PATH)


def read_en_csv(path: str) -> list[tuple[str, str]]:
    rows = []
    with open(path, "r", encoding="utf-8-sig", newline="") as f:
        r = csv.reader(f)
        header = next(r, None)
        for row in r:
            if len(row) >= 2:
                rows.append((row[0], row[1]))
    return rows


def write_ar_csv(path: str, rows: list[tuple[str, str]], cache: dict[str, str]) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f, lineterminator="\r\n")
        w.writerow(["Name", "Text"])
        for key, en_text in rows:
            ar_text = cache.get(en_text, en_text) if en_text.strip() else en_text
            w.writerow([key, ar_text])


def main() -> int:
    parser = argparse.ArgumentParser(description="AI Arabic batch translator for Asda Reborn CSVs")
    parser.add_argument("--provider", choices=["gemini", "openai"], default="gemini")
    parser.add_argument("--model", default="")
    parser.add_argument("--api-key", default="")
    parser.add_argument("--openai-base-url", default=os.environ.get("OPENAI_BASE_URL", "https://api.openai.com/v1"))
    parser.add_argument("--batch-size", type=int, default=40)
    parser.add_argument("--only", default="", help="Comma-separated table names without DT_Loc_/_en")
    parser.add_argument("--write-only", action="store_true", help="Write CSVs from cache without calling API")
    args = parser.parse_args()

    if not args.model:
        args.model = "gemini-2.5-flash" if args.provider == "gemini" else "gpt-4o-mini"
    if not args.api_key:
        args.api_key = os.environ.get("GEMINI_API_KEY" if args.provider == "gemini" else "OPENAI_API_KEY", "")

    if not args.write_only and not args.api_key:
        env_name = "GEMINI_API_KEY" if args.provider == "gemini" else "OPENAI_API_KEY"
        print(f"ERROR: Set {env_name} environment variable (or pass --api-key).", file=sys.stderr)
        return 1

    only_set = {x.strip() for x in args.only.split(",") if x.strip()} if args.only else None

    en_files = sorted(glob.glob(os.path.join(EN_DIR, "DT_Loc_*_en.csv")))
    selected = []
    for f in en_files:
        base = os.path.basename(f)
        if base == "DT_Loc_UiLiteralSrc_en.csv":
            continue
        table = base[len("DT_Loc_"):-len("_en.csv")]
        if only_set and table not in only_set:
            continue
        selected.append((table, f))

    if not selected:
        print("No matching tables found in", EN_DIR)
        return 1

    cache = load_cache()
    # Keep our verified language selection rows intact if present.
    cache.setdefault("Choose your language / Выберите язык", "Choose your language / Выберите язык / اختر لغتك")
    cache.setdefault("Language", "اللغة")
    cache.setdefault("The language will change after the game restarts.", "سيتم تغيير اللغة بعد إعادة تشغيل اللعبة.")
    cache.setdefault("The language will be applied after the game restarts. Restart now?", "سيتم تطبيق اللغة بعد إعادة تشغيل اللعبة. هل تريد إعادة التشغيل الآن؟")

    tables_data = [(table, read_en_csv(path)) for table, path in selected]
    todo = []
    seen = set()
    for _, rows in tables_data:
        for _, txt in rows:
            s = txt.strip()
            if not s or txt in cache or txt in seen:
                continue
            # Skip pure numbers/punctuation
            if not re.search(r"[A-Za-z\u0400-\u04FF]", s):
                cache[txt] = txt
                continue
            seen.add(txt)
            todo.append(txt)

    print(f"Tables: {len(tables_data)} | Cached: {len(cache)} | Remaining to translate: {len(todo)}")

    if not args.write_only and todo:
        total_batches = (len(todo) + args.batch_size - 1) // args.batch_size
        for b_idx in range(total_batches):
            chunk = todo[b_idx * args.batch_size : (b_idx + 1) * args.batch_size]
            print(f"[{b_idx + 1}/{total_batches}] Translating {len(chunk)} strings...")
            translated = translate_batch(chunk, args)
            for src, dst in zip(chunk, translated):
                cache[src] = dst
            if (b_idx + 1) % 5 == 0 or (b_idx + 1) == total_batches:
                save_cache(cache)

    save_cache(cache)
    for table, rows in tables_data:
        out_csv = os.path.join(AR_DIR, f"DT_Loc_{table}_ar.csv")
        write_ar_csv(out_csv, rows, cache)
    print(f"Done! Wrote {len(tables_data)} Arabic CSV files to {AR_DIR}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
