#!/usr/bin/env python3
"""Round L1B (fork issues #72, #88): convert_pack.py's resume rules, on stand-ins for the disc, the importer and the
compiler (no disc read, nothing built: a second or so).

    python3 -I tools/tracks/selftest.py          # prints one line per check; exit 0 when every check passes

convert_pack.py's own convert(), manifest and skip rules run; only cue_image, check_image, converter_version,
load_importer, build_course and the Runner are replaced. Each stand-in course writes three small files that name the
converter version that "built" them, so every check reads which version made each course in place. The checks:

1. a first add (V1): every course converted, the pack and every course V1's;
2. an update (V2) cancelled at its 4th course (exit 3): 3 courses V2's, 8 V1's, and the pack still names V1 (it reads
   "needs updating" in the game and the launcher);
3. the update again (the resume): only the 8 old courses converted, the 3 skipped; the pack V2's;
4. an update (V3) whose 5th course fails (exit 1): that course stays V2's and the pack names V2; the next run converts
   only it;
5. a manifest from a converter before round MB (no "converter" in its tracks): every course converted again;
6. a course's file changed on disk: only that course converted again;
7. a first add cancelled (exit 3): the courses done are the current version's, the rest listed as missing (the pack
   reads "some courses missing", not "needs updating");
8. --force converts every course;
9. round AK: a conversion BOARDS_KEPT lists carries "board" (the content hash whose online boards it keeps), the other
   courses none, check_pack accepts it and refuses a "board" the converter does not list;
9c. round RH1: a conversion REPLAYS_KEPT lists carries "replays" (the hashes whose races it re-runs identically,
   sorted, never its own), the other courses none; check_pack accepts it and refuses "replays" the converter does not
   list (one added, or a listed one dropped);
10. round MI2: the pack's songs ("music") are kept while their own converter version (music_version) built them,
   whatever the courses' converter; converted again by a new songs' converter, with no progress line of their own.
This file is not part of the converter (convert_pack.py's NOT_CONVERTER): adding or changing it never changes the
converter version, so players never convert again for it.
"""
import json
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import convert_pack as cp  # noqa: E402

PACK = "tricky"
COURSES = cp.PACKS[PACK]["courses"]
PREFIX = cp.PACKS[PACK]["prefix"]
state = {"version": "", "cancel_at": 0, "fail_at": 0, "built": 0}


class StandInImporter:
    WORLDS = {c: {"title": c.title()} for c in COURSES}


class StandInRunner:
    def __init__(self, log):
        self.log = log


def stand_in_build(r, pack, code, order, image, work):
    """A course 'built' by the current stand-in version: its JSON, its SSH and one world."""
    state["built"] += 1
    if state["cancel_at"] and state["built"] >= state["cancel_at"]:
        raise cp.Cancelled()
    if state["fail_at"] and state["built"] == state["fail_at"]:
        return "the stand-in compiler failed"
    worlds = os.path.join(work, "mount", "DATA", "WORLDS")
    os.makedirs(worlds, exist_ok=True)
    engine = PREFIX + code
    for name in ("%s.JSON" % engine, "%s.SSH" % engine, "%s_R.BIG" % engine):
        with open(os.path.join(worlds, name), "w", encoding="ascii") as f:
            if name.endswith(".JSON"):
                f.write(json.dumps({"title": code.title(), "modes": ["race"], "by": state["version"]}))
            else:
                f.write("%s %s" % (state["version"], name))
    return None


cp.cue_image = lambda image: image
cp.check_image = lambda pack, image: {"serial": cp.PACKS[pack]["serial"], "pack": pack, "sector": 2048}
cp.converter_version = lambda: state["version"]
cp.load_importer = lambda pack: StandInImporter
cp.build_course = stand_in_build
cp.Runner = StandInRunner


def stand_in_music(pack, image, out, work, version, log):
    """Round MI2: the songs' stand-in, two small files in DATA/AUDIO/<folder> naming the version that made them."""
    state["music_built"] = state.get("music_built", 0) + 1
    d = os.path.join(out, "DATA", "AUDIO", cp.PACKS[pack]["music"]["folder"])
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    for name in ("SONG.MPF", "MUSIC.INF"):
        with open(os.path.join(d, name), "w", encoding="ascii") as f:
            f.write("%s %s" % (version, name))
    files = cp.music_files(out, cp.PACKS[pack]["music"]["folder"])
    return {"songs": 1, "hash": cp.content_hash(files), "files": {n: cp.file_hash(f) for n, f in files.items()},
            "converter": version}


cp.convert_music = stand_in_music
cp.music_version = lambda: state.get("music_version", "M1")


def run(out, version, cancel_at=0, fail_at=0, force=False):
    """One convert() of the stand-in pack. @return (exit code, the progress lines)"""
    state.update(version=version, cancel_at=cancel_at, fail_at=fail_at, built=0)
    lines = []
    rc = cp.convert(PACK, "disc.iso", out, out + ".work", out + ".log", force=force, emit=lines.append)
    return rc, lines


def look(out):
    """(the manifest, {engine: the version that built the course in place, from its own JSON})"""
    with open(os.path.join(out, "manifest.json"), "rb") as f:
        m = json.loads(f.read().decode("ascii"))
    worlds = os.path.join(out, "DATA", "WORLDS")
    by = {}
    for engine in m["tracks"]:
        with open(os.path.join(worlds, engine + ".JSON"), "rb") as f:
            by[engine] = json.loads(f.read().decode("ascii"))["by"]
    return m, by


def count(lines, word):
    return sum(1 for x in lines if x.startswith(word + " "))


def main():
    results = []

    def check(name, ok, detail=""):
        results.append(ok)
        print("%s %s%s" % ("PASS" if ok else "FAIL", name, (": " + detail) if detail and not ok else ""))

    root = tempfile.mkdtemp(prefix="convert_pack_selftest_")
    out = os.path.join(root, "TrackPacks", PACK)
    try:
        n = len(COURSES)
        rc, lines = run(out, "V1")
        m, by = look(out)
        check("1 a first add converts every course", rc == 0 and count(lines, "done") == n
              and m["converter"] == "V1" and set(by.values()) == {"V1"} and not m["missing"]
              and all(t.get("converter") == "V1" for t in m["tracks"].values()), "rc %d %s" % (rc, lines[-1]))

        rc, lines = run(out, "V2", cancel_at=4)
        m, by = look(out)
        v1 = sorted(e for e, v in by.items() if v == "V1")
        check("2 a cancelled update leaves the pack needing an update", rc == 3 and len(v1) == n - 3
              and m["converter"] == "V1" and len(m["tracks"]) == n
              and all(m["tracks"][e].get("converter") == "V1" for e in v1),
              "rc %d, converter %s, %d courses V1's" % (rc, m["converter"], len(v1)))

        rc, lines = run(out, "V2")
        m, by = look(out)
        check("3 the resume converts only the old courses", rc == 0 and count(lines, "done") == n - 3
              and count(lines, "skip") == 3 and m["converter"] == "V2" and set(by.values()) == {"V2"},
              "rc %d, %d done, %d skipped, converter %s" % (rc, count(lines, "done"), count(lines, "skip"),
                                                            m["converter"]))

        rc, lines = run(out, "V3", fail_at=5)
        m, by = look(out)
        failed = [x.split()[3] for x in lines if x.startswith("failed ")]
        check("4 a course failing in an update stays old and the pack needs an update", rc == 1 and len(failed) == 1
              and by[failed[0]] == "V2" and m["tracks"][failed[0]].get("converter") == "V2" and m["converter"] == "V2"
              and sum(1 for v in by.values() if v == "V3") == n - 1,
              "rc %d, failed %s, converter %s" % (rc, failed, m["converter"]))
        rc, lines = run(out, "V3")
        m, by = look(out)
        done = [x.split()[3] for x in lines if x.startswith("done ")]
        check("4b the next run converts only the failed course", rc == 0 and done == failed
              and m["converter"] == "V3" and set(by.values()) == {"V3"}, "rc %d, done %s" % (rc, done))

        with open(os.path.join(out, "manifest.json"), "rb") as f:
            old = json.loads(f.read().decode("ascii"))
        for t in old["tracks"].values():
            t.pop("converter", None)    # as a converter before round MB wrote it
        cp.write_manifest(out, old)
        rc, lines = run(out, "V3")
        m, by = look(out)
        check("5 courses of a converter before round MB convert again", rc == 0 and count(lines, "done") == n
              and m["converter"] == "V3", "rc %d, %d done" % (rc, count(lines, "done")))

        engine = PREFIX + COURSES[2]
        with open(os.path.join(out, "DATA", "WORLDS", engine + "_R.BIG"), "a", encoding="ascii") as f:
            f.write("changed")
        rc, lines = run(out, "V3")
        done = [x.split()[3] for x in lines if x.startswith("done ")]
        check("6 a course whose file changed converts again", rc == 0 and done == [engine], "done %s" % done)

        shutil.rmtree(root)
        rc, lines = run(out, "V4", cancel_at=3)
        m, by = look(out)
        check("7 a cancelled first add: the courses done are current, the rest missing", rc == 3
              and m["converter"] == "V4" and len(m["tracks"]) == 2 and len(m["missing"]) == n - 2
              and set(by.values()) == {"V4"}, "rc %d, converter %s, %d missing" % (rc, m["converter"],
                                                                                    len(m["missing"])))
        rc, lines = run(out, "V4")
        rc, lines = run(out, "V4", force=True)
        check("8 --force converts every course", rc == 0 and count(lines, "done") == n)

        engine, kept = PREFIX + COURSES[1], "ab" * 32
        m, by = look(out)
        cp.BOARDS_KEPT = {PACK: {engine: {m["tracks"][engine]["hash"]: kept}}}
        rc, lines = run(out, "V4", force=True)
        m, by = look(out)
        boards = {e: t["board"] for e, t in m["tracks"].items() if "board" in t}
        check("9 a listed conversion keeps its boards", rc == 0 and boards == {engine: kept}
              and cp.check_pack(out, "V4") == [], "boards %s, check %s" % (boards, cp.check_pack(out, "V4")))
        m["tracks"][PREFIX + COURSES[2]]["board"] = kept
        cp.write_manifest(out, m)
        check("9b check_pack refuses a board the converter does not list",
              any("kept boards" in x for x in cp.check_pack(out, "V4")), str(cp.check_pack(out, "V4")))
        m, by = look(out)
        own = m["tracks"][engine]["hash"]
        cp.REPLAYS_KEPT = {PACK: {engine: {own: ["cd" * 32, own, "12" * 32]}}}
        rc, lines = run(out, "V4", force=True)
        m, by = look(out)
        replays = {e: t["replays"] for e, t in m["tracks"].items() if "replays" in t}
        check("9c a listed conversion plays the replays of the hashes listed (sorted, not its own)", rc == 0
              and replays == {engine: ["12" * 32, "cd" * 32]} and cp.check_pack(out, "V4") == [],
              "replays %s, check %s" % (replays, cp.check_pack(out, "V4")))
        m["tracks"][PREFIX + COURSES[2]]["replays"] = ["cd" * 32]
        cp.write_manifest(out, m)
        bad1 = cp.check_pack(out, "V4")
        m["tracks"][PREFIX + COURSES[2]].pop("replays")
        m["tracks"][engine]["replays"] = ["cd" * 32]
        cp.write_manifest(out, m)
        check("9d check_pack refuses replays the converter does not list (added; one dropped)",
              any("kept replays" in x for x in bad1) and any("kept replays" in x for x in cp.check_pack(out, "V4")),
              "%s; %s" % (bad1, cp.check_pack(out, "V4")))
        cp.REPLAYS_KEPT = {}
        rc, lines = run(out, "V4", force=True)
        state["music_built"] = 0
        rc, lines = run(out, "V4")
        m, by = look(out)
        check("10 round MI2: the songs are kept while their converter's (music_version) and intact",
              rc == 0 and state["music_built"] == 0 and m.get("music", {}).get("converter") == "M1",
              "built %d, music %s" % (state["music_built"], m.get("music")))
        rc, lines = run(out, "V5")
        m, by = look(out)
        check("10b a new course converter keeps them", rc == 0 and state["music_built"] == 0
              and m["music"]["converter"] == "M1", "built %d" % state["music_built"])
        state["music_version"] = "M2"
        rc, lines = run(out, "V5")
        m, by = look(out)
        check("10c a new songs' converter converts them again (no progress line of their own)",
              rc == 0 and state["music_built"] == 1 and m["music"]["converter"] == "M2"
              and not any(x.startswith("music") for x in lines))
    finally:
        shutil.rmtree(root, ignore_errors=True)
    print("%d of %d checks passed" % (sum(results), len(results)))
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
