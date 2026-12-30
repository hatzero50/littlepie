"""Summarize the last Studio 8 suite. Python 3.8+, no dependencies."""
import re
import sys
from pathlib import Path
from statistics import mean, median, stdev


def require(ok, message):
    if not ok:
        raise ValueError(message)


def summarize(log):
    _, start, block = log.rpartition("STUDIO8 SUITE start")
    end = re.search(r"STUDIO8 SUITE (\w+) pass=(\d+)", block)
    require(start and end and end.groups() == ("complete", "3"), "最后一次实验未完整结束")
    block = block[:end.start()]
    rows, loads, stacks, snaps = [], [], [], []
    for line in block.splitlines():
        for tag, dest in (("BENCH", rows), ("END", loads), ("STACK", stacks), ("SNAP", snaps)):
            if "STUDIO8 " + tag + " " in line:
                dest.append({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
    require(len(rows) == 144 and len(loads) == 21, "缺少或重复 BENCH / END 数据")
    require([d["pass"] for d in snaps] == [1, 1, 2, 3], "内存快照不完整")
    require([d["id"] for d in stacks] == list(range(4))*4, "任务记录不完整")
    require(all(d["overflow"] == 0 and 0 < d["peak"] <= d["size"] for d in stacks),
            "任务栈不可用、溢出或峰值异常")
    require("STUDIO8 recovered " in block.partition("STUDIO8 INJECT once")[2], "缺少故障恢复记录")
    require(len({d["run"] for d in rows}) == 9, "实验编号重复")
    for i in range(9):
        batch = rows[i*16:(i+1)*16]
        require(len({d["run"] for d in batch}) == 1 and
                {(d["round"],d["mode"]) for d in batch} == {(r,m) for r in range(1,5) for m in range(4)}
                and all(d["profile"] == i%3 and d["valid"] == 1 and d["frames"] == 12
                        and d["us"] > 0 for d in batch), "无效刷新批次")
    for i, d in enumerate(loads):
        require(d["level"] == i%7+1 and d["prio"] == (19 if d["level"] == 5 else 22)
                and 11500 <= d["ms"] <= 13000 and d["attempted"] > 0
                and 0 <= d["attempted"]-d["failed"]-d["received"] <= 8, "压测档位、计时或计数异常")

    def stats(v):
        return " | ".join(f"{x:.3f}" for x in (mean(v), median(v), stdev(v)))

    out = ["# Studio 8 三轮统计", "", "刷新取每轮四次测量的中位数，再对三轮计算统计量。", "",
           "| 指标 | 均值 | 中位数 | 样本标准差 |", "|---|---:|---:|---:|"]
    for p, label in enumerate(["进度", "双点", "波形"]):
        for m, mode in enumerate(["全屏", "单段", "分段", "自动"]):
            v = [median(d["us"]/12000 for d in rows[i:i+16] if d["mode"] == m)
                 for i in range(p*16, 144, 48)]
            out.append(f"| {label} {mode} ms/帧 | {stats(v)} |")
    for i, label in enumerate(["轻载","中载","重载","队8","优19","分批","自适应"]):
        group = loads[i::7]
        for key, values in [
            ("发送失败率 %", [100*d["failed"]/d["attempted"] for d in group]),
            ("尝试/秒", [1000*d["attempted"]/d["ms"] for d in group]),
            ("接收/秒", [1000*d["received"]/d["ms"] for d in group]),
            ("平均延迟 ms", [d["mean"] for d in group]),
            ("最大延迟 ms", [d["max"] for d in group]),
            ("额外等待次数", [d["holds"] for d in group])]:
            out.append(f"| {label} {key} | {stats(values)} |")
    out.extend(["", f"四次快照中最低空闲 {min(d['free'] for d in snaps)} B，最大连续空闲块最低为 {min(d['largest'] for d in snaps)} B。"])
    for i, name in enumerate(["GUI","F2","F1","生产任务"]):
        group = stacks[i::4]
        out.append(f"- {name} 栈峰值 {max(d['peak'] for d in group)} / {group[0]['size']} B")
    return "\n".join(out)


if __name__ == "__main__":
    try:
        print(summarize(Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace")))
    except (ValueError, KeyError, IndexError) as exc:
        sys.exit(f"无法统计，请检查串口日志: {exc}")
