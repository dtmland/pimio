"""Research probe for dtmland/pimio#126.

Compares QtCore's QTimeZone (as shipped in a PySide6 wheel) with an IANA
reference (Python zoneinfo forced onto the PyPI "tzdata" package) for a fixed
list of local times. Prints one row per vector and flags disagreements.
"""
import datetime as dt
import importlib.metadata
import os
import platform
import sys
import zoneinfo

import PySide6
from PySide6.QtCore import QByteArray, QDate, QDateTime, QTime, QTimeZone, qVersion

# (label, zone, local time, note). "pre-1970" marks vectors outside tzdb's intended scope.
VECTORS = [
    ("NY winter 2023", "America/New_York", "2023-01-15 12:00", ""),
    ("NY summer 2023", "America/New_York", "2023-07-15 12:00", ""),
    ("NY fold 2023", "America/New_York", "2023-11-05 01:30", ""),
    ("NY gap 2023", "America/New_York", "2023-03-12 02:30", ""),
    ("NY leap day 2024", "America/New_York", "2024-02-29 12:00", ""),
    ("Kathmandu 2023", "Asia/Kathmandu", "2023-06-01 12:00", ""),
    ("Kathmandu 1985", "Asia/Kathmandu", "1985-06-01 12:00", ""),
    ("Kolkata 2023", "Asia/Kolkata", "2023-06-01 12:00", ""),
    ("Lord Howe summer", "Australia/Lord_Howe", "2023-01-15 12:00", ""),
    ("Lord Howe fold", "Australia/Lord_Howe", "2023-04-02 01:45", ""),
    ("Chatham summer", "Pacific/Chatham", "2023-01-15 12:00", ""),
    ("St Johns winter", "America/St_Johns", "2023-01-15 12:00", ""),
    ("Caracas 2010", "America/Caracas", "2010-01-15 12:00", ""),
    ("NY Mar 2000", "America/New_York", "2000-03-20 12:00", ""),
    ("NY Apr 1980", "America/New_York", "1980-04-15 12:00", ""),
    ("NY Jan 1974", "America/New_York", "1974-01-15 12:00", ""),
    ("London Jan 1970", "Europe/London", "1970-01-15 12:00", ""),
    ("Berlin Jul 1975", "Europe/Berlin", "1975-07-01 12:00", ""),
    ("Paris Jul 1975", "Europe/Paris", "1975-07-01 12:00", ""),
    ("Sydney Jan 1971", "Australia/Sydney", "1971-01-15 12:00", ""),
    ("Apia skipped day", "Pacific/Apia", "2011-12-30 12:00", ""),
    ("Moscow Jan 2012", "Europe/Moscow", "2012-01-15 12:00", ""),
    ("Moscow Jan 2015", "Europe/Moscow", "2015-01-15 12:00", ""),
    ("Cairo Jul 2012", "Africa/Cairo", "2012-07-01 12:00", ""),
    ("Sao Paulo Dec 2018", "America/Sao_Paulo", "2018-12-15 12:00", ""),
    ("Istanbul Jan 2015", "Europe/Istanbul", "2015-01-15 12:00", ""),
    ("Beulah Jun 2010", "America/North_Dakota/Beulah", "2010-06-01 12:00", ""),
    ("Beulah Jun 2011", "America/North_Dakota/Beulah", "2011-06-01 12:00", ""),
    ("Indianapolis Jul 2000", "America/Indiana/Indianapolis", "2000-07-01 12:00", ""),
    ("Pyongyang 2016", "Asia/Pyongyang", "2016-06-01 12:00", ""),
    ("Oslo Jun 1959", "Europe/Oslo", "1959-06-01 12:00", "pre-1970"),
    ("Tokyo Jul 1950", "Asia/Tokyo", "1950-07-01 12:00", "pre-1970"),
    ("NY 1880 (LMT)", "America/New_York", "1880-06-01 12:00", "pre-1970"),
    ("Unknown zone", "Mars/Olympus_Mons", "2023-01-15 12:00", ""),
]

ID_CHECKS = [
    "America/New_York", "America/North_Dakota/Beulah", "America/Indiana/Knox", "Asia/Kathmandu",
    "Asia/Katmandu", "Europe/Kyiv", "Europe/Kiev", "America/Ciudad_Juarez", "Australia/Lord_Howe",
    "Pacific/Chatham", "Etc/GMT+5", "UTC", "Mars/Olympus_Mons",
]

WINDOWS_KEYS = [
    "Eastern Standard Time", "GMT Standard Time", "W. Europe Standard Time", "Romance Standard Time",
    "Nepal Standard Time", "AUS Eastern Standard Time", "Samoa Standard Time", "Russian Standard Time",
    "Central Standard Time", "Venezuela Standard Time", "Egypt Standard Time",
]


def id_report():
    print("id availability (isTimeZoneIdAvailable / QTimeZone(id).isValid / hasTransitions):")
    for zone in ID_CHECKS:
        zid = QByteArray(zone.encode())
        tz = QTimeZone(zid)
        print(f"  {zone:30s} {str(QTimeZone.isTimeZoneIdAvailable(zid)):5s} {str(tz.isValid()):5s} "
              f"{str(tz.hasTransitions()) if tz.isValid() else '-'}")


def system_data_report():
    for path in ("/usr/share/zoneinfo/+VERSION", "/usr/share/zoneinfo/tzdata.zi"):
        try:
            with open(path, "r", encoding="utf-8", errors="replace") as handle:
                print(f"system tz data: {path}: {handle.readline().strip()}")
        except OSError:
            print(f"system tz data: {path}: not present")
    if platform.system() != "Windows":
        return
    import winreg
    base = r"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Time Zones"
    with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, base) as root:
        try:
            print("Windows TzVersion:", hex(winreg.QueryValueEx(root, "TzVersion")[0]))
        except OSError:
            print("Windows TzVersion: not present")
    print("Windows registry 'Dynamic DST' year range per zone key:")
    for key in WINDOWS_KEYS:
        try:
            with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, base + "\\" + key + "\\Dynamic DST") as dyn:
                first = winreg.QueryValueEx(dyn, "FirstEntry")[0]
                last = winreg.QueryValueEx(dyn, "LastEntry")[0]
                print(f"  {key:28s} FirstEntry={first} LastEntry={last}")
        except OSError:
            print(f"  {key:28s} no Dynamic DST key (one fixed rule for all years)")


TR = QDateTime.TransitionResolution


def fmt(seconds):
    sign = "-" if seconds < 0 else "+"
    s = abs(int(seconds))
    h, r = divmod(s, 3600)
    m, sec = divmod(r, 60)
    return f"{sign}{h:02d}:{m:02d}" + (f":{sec:02d}" if sec else "")


def parse(local):
    d, t = local.split(" ")
    y, mo, da = map(int, d.split("-"))
    h, mi = map(int, t.split(":"))
    return y, mo, da, h, mi


def iana(zone, local):
    """Reference classification from zoneinfo: (kind, sorted offsets)."""
    try:
        tz = zoneinfo.ZoneInfo(zone)
    except Exception:
        return "invalid", []
    naive = dt.datetime(*parse(local))
    res = []
    for fold in (0, 1):
        aware = naive.replace(tzinfo=tz, fold=fold)
        back = aware.astimezone(dt.timezone.utc).astimezone(tz).replace(tzinfo=None)
        res.append((int(aware.utcoffset().total_seconds()), back == naive))
    (o0, ok0), (o1, ok1) = res
    if ok0 and ok1 and o0 == o1:
        return "unique", [o0]
    return ("fold" if ok0 and ok1 else "gap"), sorted({o0, o1})


def qt(zone, local):
    """Qt classification using TransitionResolution: (kind, sorted offsets)."""
    zid = QByteArray(zone.encode())
    tz = QTimeZone(zid)
    if not tz.isValid() or not QTimeZone.isTimeZoneIdAvailable(zid):
        return "invalid", []
    y, mo, da, h, mi = parse(local)
    date, time = QDate(y, mo, da), QTime(h, mi)
    strict = QDateTime(date, time, tz, TR.Reject)
    if strict.isValid():
        return "unique", [strict.offsetFromUtc()]
    before = QDateTime(date, time, tz, TR.PreferBefore)
    after = QDateTime(date, time, tz, TR.PreferAfter)
    kept = [x.date() == date and x.time() == time for x in (before, after)]
    kind = "fold" if all(kept) else "gap"
    return kind, sorted({before.offsetFromUtc(), after.offsetFromUtc()})


def show(kind, offsets):
    return kind if kind == "invalid" else f"{kind} {'|'.join(fmt(o) for o in offsets)}"


def main():
    zoneinfo.reset_tzpath(to=[])  # force the PyPI tzdata package as the reference on every OS
    qt_dir = os.path.dirname(PySide6.__file__)
    icu = sorted(f for _, _, fs in os.walk(qt_dir) for f in fs if "icu" in f.lower())[:6]
    print(f"platform: {platform.platform()} | python {sys.version.split()[0]}")
    print(f"Qt {qVersion()} (PySide6 {PySide6.__version__}) | "
          f"reference: tzdata {importlib.metadata.version('tzdata')}")
    print(f"Qt system zone: {bytes(QTimeZone.systemTimeZoneId()).decode()} | "
          f"Qt available ids: {len(QTimeZone.availableTimeZoneIds())} | ICU files in wheel: {icu or 'none'}")
    system_data_report()
    id_report()
    mismatches = 0
    print(f"{'vector':22s} {'zone':29s} {'local time':17s} {'IANA reference':22s} {'Qt':22s} verdict")
    for label, zone, local, note in VECTORS:
        ref, got = iana(zone, local), qt(zone, local)
        same = ref == got
        mismatches += 0 if same else 1
        verdict = "same" if same else "DIFFERENT"
        if note:
            verdict += f" ({note})"
        win = bytes(QTimeZone.ianaIdToWindowsId(QByteArray(zone.encode()))).decode()
        extra = f" [Windows id: {win or 'none'}]" if platform.system() == "Windows" else ""
        print(f"{label:22s} {zone:29s} {local:17s} {show(*ref):22s} {show(*got):22s} {verdict}{extra}")
    print(f"summary: {len(VECTORS) - mismatches} of {len(VECTORS)} vectors agree with the reference; {mismatches} differ")


if __name__ == "__main__":
    main()
