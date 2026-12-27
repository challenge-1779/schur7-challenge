#!/usr/bin/env python3
"""1779チャレンジ 参加用プログラム / 1779 Challenge client

  python challenge.py demo                   まず試す（1分ほど） / quick self-test
  python challenge.py run 101-110            101〜110番を計算 / compute problems 101-110
  python challenge.py run 101-110 -j 2 --hours 7
  python challenge.py report 101-110         掲示板に貼る文章をもう一度出す / reprint the report
  python challenge.py verify FILE            塗り方を検算 / verify a colouring

止めるときは Ctrl+C。同じ命令でもう一度始めると、続きから計算します。
Ctrl+C stops; the same command resumes. このプログラムはAIを呼びません。通信もしません。
This program never calls an AI and never uses the network.
"""
import argparse
import ctypes
import locale
import multiprocessing as mp
import os
import queue
import subprocess
import sys
import time
import zlib

import solve as S

HERE = os.path.dirname(os.path.abspath(__file__))
RESULTS = os.path.join(HERE, "results")
LETTER = {"found": "F", "none": "N", "timeout": "T"}


def lang():
    v = os.environ.get("LANG", "") + str(locale.getlocale()[0])
    return "ja" if "ja" in v.lower() else "en"


L = lang()


def say(ja, en):
    print(ja if L == "ja" else en, flush=True)


def load_problems():
    out = {}
    with open(os.path.join(HERE, "problems.tsv"), encoding="utf-8") as f:
        for line in f:
            if line.strip() and not line.startswith("#") and not line.startswith("id\t"):
                no, strategy, seconds, params = line.rstrip("\n").split("\t")
                p = dict(a.split("=", 1) for a in params.split())
                out[int(no)] = (strategy, int(seconds), p)
    return out


def parse_range(text, problems):
    ids = []
    for part in text.replace("〜", "-").replace("～", "-").split(","):
        a, _, b = part.partition("-")
        ids += range(int(a), int(b or a) + 1)
    ids = sorted(set(ids))
    missing = [i for i in ids if i not in problems]
    if missing:
        raise SystemExit(("その番号はありません：" if L == "ja" else "No such problem: ") + ", ".join(map(str, missing[:10])))
    return ids


def result_file(no):
    return os.path.join(RESULTS, "%05d.txt" % no)


def read_result(no):
    """保存した結果。問題の条件が変わっていたら使わない。"""
    try:
        with open(result_file(no), encoding="ascii") as f:
            state, secs, key = f.read().split()
        return state if state in LETTER else None, float(secs), key
    except (OSError, ValueError):
        return None, 0.0, ""


def key_of(problem):
    return "%08x" % zlib.crc32(repr((problem[0], problem[1], sorted(problem[2].items()))).encode())


def save_result(no, state, secs, key):
    tmp = result_file(no) + ".tmp"
    with open(tmp, "w", encoding="ascii") as f:
        f.write("%s %.1f %s\n" % (state, secs, key))
    os.replace(tmp, result_file(no))


def child(no, p, q):
    import signal
    signal.signal(signal.SIGINT, signal.SIG_IGN)
    try:                                   # ほかの作業の邪魔をしない / low priority
        if os.name == "nt":
            k = ctypes.windll.kernel32
            k.GetCurrentProcess.restype = ctypes.c_void_p
            k.SetPriorityClass(ctypes.c_void_p(k.GetCurrentProcess()), 0x4000)
        else:
            os.nice(10)
    except OSError:
        pass
    try:
        state, s = S.solve(p)
    except Exception as e:
        state, s = "error", repr(e)
    q.put((no, state, s))


def keep_awake():
    """計算中はパソコンを眠らせない / prevent sleep while computing."""
    try:
        if sys.platform == "darwin":
            subprocess.Popen(["caffeinate", "-i", "-w", str(os.getpid())])
        elif os.name == "nt":
            ctypes.windll.kernel32.SetThreadExecutionState(0x80000001)
    except OSError:
        pass


def found(no, s, n):
    bad = S.violations(s)
    if bad or S.violations2(s) or len(s) != n:
        say("%d番：プログラムの誤りの可能性があります。違反 %s" % (no, bad), "No. %d: internal error, violations %s" % (no, bad))
        return False
    path = os.path.join(RESULTS, "FOUND_%d_no%d.txt" % (len(s), no))
    with open(path, "w", encoding="ascii") as f:
        f.write(s + "\n")
    say("\n🎉🎉🎉 %d番で、1から%dまで塗れました！ 2つの方法で検算して違反0です。\n保存先：%s\nこのファイルを消さないで、掲示板で知らせてください。\n" % (no, len(s), path),
        "\n🎉🎉🎉 No. %d gives a valid colouring of 1..%d (0 violations, checked two ways).\nSaved: %s\nKeep this file and report it!\n" % (no, len(s), path))
    return True


def run(ids, problems, jobs, hours):
    import pysat  # noqa: F401  準備ができているかを先に確かめる
    os.makedirs(RESULTS, exist_ok=True)
    todo = [i for i in ids if not (read_result(i)[0] and read_result(i)[2] == key_of(problems[i]))]
    end = time.monotonic() + hours * 3600 if hours else None
    say("%d件のうち%d件を計算します。同時に%d件。止めるときは Ctrl+C。" % (len(ids), len(todo), jobs),
        "%d of %d problems to compute, %d at a time. Ctrl+C to stop." % (len(todo), len(ids), jobs))
    keep_awake()
    ctx = mp.get_context("spawn")
    q, live, done = ctx.Queue(), {}, len(ids) - len(todo)
    mark = {"found": ("🎉 見つかった", "🎉 FOUND"), "none": ("❌ ここには無かった", "❌ not here"), "timeout": ("⏰ 時間内にわからなかった", "⏰ undecided in time")}

    def finish(no, state, s):
        nonlocal done
        proc, t0 = live.pop(no)
        secs = time.monotonic() - t0
        if proc.is_alive():
            proc.terminate()
        proc.join()
        if state == "found" and not found(no, s, int(problems[no][2].get("N", 1779))):
            state = "error"
        if state not in LETTER:
            say("%d番：エラー %s" % (no, s), "No. %d: error %s" % (no, s))
            return
        save_result(no, state, secs, key_of(problems[no]))
        done += 1
        say("[%d/%d] %d番 %s（%d秒）" % (done, len(ids), no, mark[state][0], secs),
            "[%d/%d] No. %d %s (%d s)" % (done, len(ids), no, mark[state][1], secs))

    try:
        while todo or live:
            if end and time.monotonic() >= end:
                say("予定の時間になったので止めます。", "Time is up; stopping.")
                break
            while todo and len(live) < jobs:
                no = todo.pop(0)
                proc = ctx.Process(target=child, args=(no, problems[no][2], q), daemon=True)
                proc.start()
                live[no] = (proc, time.monotonic())
            try:
                no, state, s = q.get(timeout=1)
                if no in live:
                    finish(no, state, s)
            except queue.Empty:
                for no, (proc, t0) in list(live.items()):
                    if time.monotonic() - t0 > problems[no][1]:
                        finish(no, "timeout", None)
                    elif not proc.is_alive() and time.monotonic() - t0 > 5 and q.empty():
                        finish(no, "error", "stopped")
    except KeyboardInterrupt:
        say("\n止めました。計算の途中だった番号は、次に最初からやり直します。", "\nStopped. Unfinished problems will restart next time.")
    finally:
        for proc, _ in live.values():
            proc.terminate()
    report(ids, problems)


def code(ids, states):
    body = "%d-%d %s" % (ids[0], ids[-1], "".join(LETTER.get(s, "-") for s in states))
    return "S7 %s %04x" % (body, zlib.crc32(body.encode()) & 0xFFFF)


def report(ids, problems):
    if ids != list(range(ids[0], ids[-1] + 1)):
        for i in ids:                      # とびとびの番号は1つずつ
            report([i], problems)
        return
    got = [read_result(i) for i in ids]
    st = [s if k == key_of(problems[i]) else None for i, (s, _, k) in zip(ids, got)]
    f, n, t = (st.count(x) for x in ("found", "none", "timeout"))
    rest = len(ids) - f - n - t
    hours = sum(r[1] for r, s in zip(got, st) if s) / 3600
    tl = [str(i) for i, s in zip(ids, st) if s == "timeout"]
    fl = [str(i) for i, s in zip(ids, st) if s == "found"]
    span = "%d" % ids[0] if len(ids) == 1 else "%d-%d" % (ids[0], ids[-1])
    print("\n" + "-" * 40)
    if L == "ja":
        print("【1779チャレンジ】計算の結果\n担当：%s番（%dか所）\n" % (span.replace("-", "〜"), len(ids)))
        print("🎉 見つかった：%dか所%s" % (f, "（%s番）" % "、".join(fl) if fl else ""))
        print("❌ ここには無かった：%dか所" % n)
        print("⏰ 時間内にわからなかった：%dか所%s" % (t, "（%s番）" % "、".join(tl) if tl else ""))
        if rest:
            print("・まだ計算していない：%dか所" % rest)
        print("\n計算した時間：のべ%.1f時間\n記録用：%s" % (hours, code(ids, st)))
    else:
        print("[1779 Challenge] Results\nProblems: %s (%d)\n" % (span, len(ids)))
        print("🎉 Found: %d%s\n❌ Not here: %d\n⏰ Undecided in time: %d%s" % (f, " (%s)" % ", ".join(fl) if fl else "", n, t, " (%s)" % ", ".join(tl) if tl else ""))
        if rest:
            print("Not computed yet: %d" % rest)
        print("\nComputing time: %.1f h in total\nRecord: %s" % (hours, code(ids, st)))
    print("-" * 40)


DEMO = [
    ("1から160までを5色で塗る", "colour 1..160 with 5 colours", "N=160 k=5 sym=1 clock=3:3:44,4:16:44", "found"),
    ("時計の歩幅を1つ変えると、塗り方がないとわかる", "change one step: no colouring", "N=160 k=5 sym=1 clock=3:3:44,4:17:44", "none"),
    ("1から1778までを7色で塗る（いまの世界記録と同じ長さ）", "colour 1..1778 with 7 colours (ties the record)", "N=1778 sym=1 clock=0:861:356,1:265:85,2:868:153,3:653:110,4:699:171,5:7:398,6:1:510", "found"),
]


def demo():
    ok = True
    for ja, en, text, want in DEMO:
        t0 = time.monotonic()
        state, s = S.solve(dict(a.split("=", 1) for a in text.split()))
        good = state == want and (s is None or not S.violations(s) and not S.violations2(s))
        ok &= good
        say("%s %s（%.1f秒）" % ("✅" if good else "⚠️ 予想と違います：", ja, time.monotonic() - t0),
            "%s %s (%.1f s)" % ("✅" if good else "⚠️ unexpected:", en, time.monotonic() - t0))
    say("準備ができました。" if ok else "うまくいきませんでした。この画面を掲示板か主催者に見せてください。", "Ready." if ok else "Something is wrong; please report this output.")
    return 0 if ok else 1


def verify(path):
    s = S.read_colouring(path)
    bad, n = S.violations(s), S.violations2(s)
    if bool(bad) != bool(n):
        raise SystemExit("2つの検算が一致しません / the two checks disagree")
    if bad:
        say("長さ%d、%d色。違反は%d組。例：%s" % (len(s), len(set(s)), n, bad[:3]), "Length %d, %d colours, %d violations, e.g. %s" % (len(s), len(set(s)), n, bad[:3]))
        return 1
    say("長さ%d、%d色。違反0。正しい塗り方です。" % (len(s), len(set(s))), "Length %d, %d colours, 0 violations. Valid." % (len(s), len(set(s))))
    return 0


def main():
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except (AttributeError, ValueError):
            pass
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument("command", choices=["demo", "run", "report", "verify"])
    a.add_argument("target", nargs="?", help="番号（例 101-110）かファイル / numbers or file")
    a.add_argument("-j", "--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2), help="同時に計算する数（標準はCPUの半分） / parallel jobs")
    a.add_argument("--hours", type=float, help="この時間がたったら止める / stop after this many hours")
    v = a.parse_args()
    try:
        if v.command == "demo":
            return demo()
        if not v.target:
            a.error("番号かファイルを書いてください / a target is required")
        if v.command == "verify":
            return verify(v.target)
        problems = load_problems()
        try:
            ids = parse_range(v.target, problems)
        except ValueError:
            a.error("番号は 101-110 のように書いてください / use e.g. 101-110")
        if v.command == "report":
            report(ids, problems)
        else:
            run(ids, problems, max(1, v.jobs), v.hours)
    except ModuleNotFoundError as e:
        if e.name != "pysat":
            raise
        raise SystemExit("先に「pip install -r requirements.txt」で準備してください / run: pip install -r requirements.txt")
    return 0


if __name__ == "__main__":
    sys.exit(main())
