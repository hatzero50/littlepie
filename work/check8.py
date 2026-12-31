"""Run the LVGL host tests and check the parser with synthetic queue records."""
from pathlib import Path
from subprocess import run
from results81 import summarize
import os

def test(name, src, *flags):
    exe = Path(name + (".exe" if os.name == "nt" else ".host")).resolve()
    run(["gcc", "-std=c99", "-Os", "work/" + src + ".c", *flags, "-o", str(exe)], check=True)
    return run([str(exe)], stdout=-1, check=True, text=True).stdout

def parser_test(log):
    # The UI mock has no producer. Supply artificial END records only for schema tests.
    sample = "STUDIO81 SUITE start" + log.rsplit("STUDIO81 SUITE start", 2)[1]
    records = ""
    for i in range(1,10):
        records += f"STUDIO81 BEGIN level={i} prio={19 if i==5 else 22} drain={8 if i==4 else 4}\n"
        records += f"STUDIO81 END level={i} prio={19 if i==5 else 22} ms=12000 attempted=100 failed=1 received=99 mean=10 max=20 holds=0 blocked={int(i>=8)}\n"
    # Insert all three cycles before the terminal marker.
    sample = sample.replace("STUDIO81 SUITE complete", records*3+"STUDIO81 SUITE complete")
    assert "自适应" in summarize(sample,host=True)
    for bad in [sample.replace("valid=1","valid=0",1), sample.replace("STUDIO81 END","missing",1),
                sample.replace("overflow=0","overflow=1",1), sample.replace("complete","cancel"), sample.replace("minute=13","minute=14"),
                sample.replace("minute=15","CAPTURE81 disconnected minute=15"),
                sample.replace("STUDIO81 WATER","missing",1),sample.replace("blocked=1","blocked=0",1)]:
        try:
            summarize(bad,host=True)
        except ValueError:
            continue
        raise RuntimeError("invalid suite accepted")

if __name__ == "__main__":
    for kb in (16,12):
        log = test("host"+str(kb), "test8", "-DSTUDIO_POOL_KB="+str(kb), "@work/eight.rsp")
        assert "STUDIO81 PASS" in log and "STUDIO9 DESKTOP PASS" in log
        print(kb, "KiB", *log.splitlines()[-3:])
        parser_test(log)
    print(test("panel81", "panel81", "-Iwork/mock81").splitlines()[-1])
    print(test("load8", "load8").splitlines()[-1])
    print(test("optimal8", "optimal8", "@work/eight.rsp"))
