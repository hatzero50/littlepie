"""Summarize the last Studio 8.1 suite. Python 3.8+, no dependencies."""
import re
import sys
from pathlib import Path
from statistics import mean, median, stdev


def require(ok, message):
    if not ok:
        raise ValueError(message)


def summarize(log, *, host=False):
    _, start, block = log.rpartition("STUDIO81 SUITE start")
    end = re.search(r"STUDIO81 SUITE (\w+) pass=(\d+)", block)
    require(start and end and end.groups() == ("complete", "3"), "最后一次实验未完整结束")
    block = block[:end.start()]
    soak, water, begins = [], [], []
    require("CAPTURE81 disconnected" not in block and "BearPi STUDIO81" not in block,
            "实验期间串口断开或重启，请重新采集")
    rows, loads, stacks, snaps = [], [], [], []
    for line in block.splitlines():
        for tag, dest in (("BENCH", rows), ("END", loads), ("STACK", stacks), ("SNAP", snaps),
                          ("SOAK", soak), ("WATER", water), ("BEGIN", begins)):
            if "STUDIO81 " + tag + " " in line:
                dest.append({k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", line)})
    require(len(rows) == 144 and len(loads) == 27, "缺少或重复 BENCH / END 数据")
    require([d["pass"] for d in snaps] == [1, 1, 2, 3], "内存快照不完整")
    require([d["id"] for d in stacks] == list(range(4))*4, "任务记录不完整")
    require(all(d["overflow"] == 0 and 0 < d["peak"] <= d["size"] for d in stacks),
            "任务栈不可用、溢出或峰值异常")
    require("STUDIO81 recovered " in block.partition("STUDIO81 INJECT once")[2], "缺少故障恢复记录")
    require(len({d["run"] for d in rows}) == 9, "实验编号重复")
    for i in range(9):
        batch = rows[i*16:(i+1)*16]
        require(len({d["run"] for d in batch}) == 1 and
                {(d["round"],d["mode"]) for d in batch} == {(r,m) for r in range(1,5) for m in range(4)}
                and all(d["profile"] == i%3 and d["valid"] == 1 and d["frames"] == 12
                        and d["us"] > 0 for d in batch), "无效刷新批次")
    for i, d in enumerate(loads):
        require(d["level"] == i%9+1 and d["prio"] == (19 if d["level"] == 5 else 22)
                and 11500 <= d["ms"] <= 13000 and d["attempted"] > 0
                and 0 <= d["attempted"]-d["failed"]-d["received"] <= 8, "压测档位、计时或计数异常")

    require([d["minute"] for d in soak] == list(range(31)), "长测分钟序列不完整")
    require([d["id"] for d in water] == list(range(4))*31, "长测栈快照不完整")
    require(all(d["ok"] == 1 and d["errors"] == snaps[0]["errors"]+1 and
                d["minute"]*60000 <= d["ms"] < d["minute"]*60000+1000 and
                0 < d["largest"] <= d["free"] <= snaps[0]["pool"] and 0 <= d["frag"] <= 100
                for d in soak), "长测状态、计时、错误计数或内存异常")
    require(all(b["frames"] > a["frames"] for a,b in zip(soak,soak[1:])), "长测期间屏幕未推进")
    require(all(d["overflow"] == 0 and 0 < d["peak"] < d["size"] for d in water), "长测栈异常")
    require(all(d["errors"] == snaps[0]["errors"] and d["resets"] == snaps[0]["resets"]
                for d in snaps), "注入前存在异常恢复")
    require(len(begins)==27 and all(b["level"]==d["level"] and b["prio"]==d["prio"]
                and b["drain"]==(8 if d["level"]==4 else 4) for b,d in zip(begins,loads)), "档位启动不完整")
    require(all(d["blocked"]>0 if d["level"]>=8 else d["blocked"]==0 for d in loads), "消费暂停未按预期触发")
    require(all(d["holds"]==0 for d in loads if d["level"] not in (7,9)), "固定策略异常等待")
    require(block.count("STUDIO81 INJECT once")==1 and block.count("STUDIO81 recovered ")==1,
            "故障注入或恢复次数异常")
    issues = []
    if not host:
        if snaps[0]["errors"] or snaps[0]["resets"]:
            issues.append("启动后已有写屏错误或重初始化，请核对并从复位重新测试")
        if not re.search(r"STUDIO81 recovered resets=0 errors=1 elapsed_ms=\d+",block):
            issues.append("单次故障恢复不符合预期")
        if not block.startswith(" hz=400000 packet=32") or any(d["hz"]!=400000 for d in soak):
            issues.append("高速配置未保持")
        if any(d["pool"]!=12288 for d in snaps):
            issues.append("内存池配置不符合目标")
        if any(d["size"] != (6144 if d["id"]==0 else 2048) or
               d["peak"]*100 > d["size"]*80 for d in stacks+water):
            issues.append("任务栈配置或余量不符合目标")
        if any(d["failed"]*100 >= d["attempted"] for d in loads if d["level"] in (7,9)):
            issues.append("自适应发送失败率未低于 1%")
        if any(not a["holds"] or f["failed"]*a["attempted"] <= a["failed"]*f["attempted"]
               for f,a in zip(loads[7::9],loads[8::9])):
            issues.append("受控暂停未验证反馈等待优势")
        if min(d["free"] for d in soak)<1024 or soak[-1]["free"]+256<soak[1]["free"]:
            issues.append("内存余量或趋势需复核")

    def stats(v):
        return " | ".join(f"{x:.3f}" for x in (mean(v), median(v), stdev(v)))

    out = ["# Studio 8.1 三轮统计", "", "刷新取每轮四次测量的中位数，再对三轮计算统计量。", "",
           "| 指标 | 均值 | 中位数 | 样本标准差 |", "|---|---:|---:|---:|"]
    for p, label in enumerate(["进度", "双点", "波形"]):
        for m, mode in enumerate(["全屏", "单段", "分段", "自动"]):
            v = [median(d["us"]/12000 for d in rows[i:i+16] if d["mode"] == m)
                 for i in range(p*16, 144, 48)]
            if not host and m==3 and p in (1,2) and max(v) > (4.4 if p==1 else 35):
                issues.append(label+"耗时超过目标")
            out.append(f"| {label} {mode} ms/帧 | {stats(v)} |")
    for i, label in enumerate(["轻载","中载","重载","队8","优19","分批","自适应","暂停时固定分批","暂停时自适应"]):
        group = loads[i::9]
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
        group = (stacks+water)[i::4]
        out.append(f"- {name} 栈峰值 {max(d['peak'] for d in group)} / {group[0]['size']} B")
    out.extend(["", "## 持续运行", "",
                f"共 {soak[-1]['ms']/1000:.2f} 秒，刷新 {soak[-1]['frames']} 帧。按分钟采样，最低空闲 {min(d['free'] for d in soak)} B，最高碎片率 {max(d['frag'] for d in soak)}%。",
                f"第 1 至 30 分钟空闲变化 {soak[-1]['free']-soak[1]['free']:+d} B。"])
    if host:
        out.insert(0, "主机模拟，不能作为实板验收数据。")
    if issues:
        raise ValueError("；".join(issues))
    return "\n".join(out)


if __name__ == "__main__":
    try:
        print(summarize(Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace")))
    except (ValueError, KeyError, IndexError) as exc:
        sys.exit(f"无法统计，请检查串口日志: {exc}")
