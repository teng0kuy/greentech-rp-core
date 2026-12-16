#!/usr/bin/env python3
"""Проверка Telegram-канала для samp-stealer.

Пример:
  python3 tools/send_test.py --token 123456:AA... --chat_id 123456789
  python3 tools/send_test.py            # возьмёт token/chat_id из samp_stealer.ini в cwd
"""
import argparse
import json
import os
import sys
import urllib.parse
import urllib.request


def load_ini(path):
    cfg = {}
    if not os.path.exists(path):
        return cfg
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith(("#", ";", "[")) or "=" not in line:
                continue
            k, v = line.split("=", 1)
            cfg[k.strip().lower()] = v.strip()
    return cfg


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--token")
    ap.add_argument("--chat_id", "--chat")
    ap.add_argument("--ini", default="samp_stealer.ini")
    ap.add_argument("--text", default="[GTA SA-MP STEALER] test message: Telegram channel works")
    args = ap.parse_args()

    ini = load_ini(args.ini)
    token = args.token or ini.get("token") or os.environ.get("TG_BOT_TOKEN")
    chat_id = args.chat_id or ini.get("chat_id") or ini.get("chat") or os.environ.get("TG_CHAT_ID")
    if not token or not chat_id or "AAExampleTokenReplaceMe" in token:
        print("Нужны реальные token и chat_id (аргументы или samp_stealer.ini)", file=sys.stderr)
        return 2

    data = urllib.parse.urlencode({"chat_id": chat_id, "text": args.text}).encode()
    url = f"https://api.telegram.org/bot{token}/sendMessage"
    req = urllib.request.Request(url, data=data, method="POST")
    try:
        with urllib.request.urlopen(req, timeout=15) as r:
            body = r.read().decode("utf-8", errors="replace")
            print(r.status, body)
            try:
                j = json.loads(body)
                return 0 if j.get("ok") else 1
            except Exception:
                return 0 if r.status == 200 else 1
    except Exception as e:
        print("ERROR:", e, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
