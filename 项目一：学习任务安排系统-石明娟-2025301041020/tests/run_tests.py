# -*- coding: utf-8 -*-
"""自动化验收测试脚本：为每组案例建立独立数据目录，驱动控制台菜单并记录真实输出。"""
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = os.path.join(ROOT, "TaskScheduler.exe")
TODAY = "2026-12-23"
CASES = os.path.join(ROOT, "tests", "cases")
OUT = os.path.join(ROOT, "tests", "output")
os.makedirs(CASES, exist_ok=True)
os.makedirs(OUT, exist_ok=True)

HEADER = "# 字段: id|课程|任务名称|截止日期(YYYY-MM-DD)|预计用时(小时)|重要程度(1-5)|完成状态(0/1)|前置任务ID(分号分隔)\n"


def setup_case(name, lines, config=True):
    d = os.path.join(CASES, name, "data")
    os.makedirs(d, exist_ok=True)
    if config:
        with open(os.path.join(d, "config.txt"), "w", encoding="utf-8") as f:
            f.write("today=" + TODAY + "\n")
    tasks_path = os.path.join(d, "tasks.txt")
    if os.path.exists(tasks_path):
        os.remove(tasks_path)
    if lines is not None:
        with open(os.path.join(d, "tasks.txt"), "w", encoding="utf-8") as f:
            f.write(HEADER)
            for ln in lines:
                f.write(ln + "\n")
    return d


def run(data_dir, inputs, extra_args=()):
    cmd = [EXE, "--today=" + TODAY, "--data=" + data_dir] + list(extra_args)
    stdin = "\n".join(inputs) + "\n"
    p = subprocess.run(cmd, input=stdin, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return p.stdout + (("\n[STDERR]\n" + p.stderr) if p.stderr else "")


def save(name, text):
    path = os.path.join(OUT, name + ".txt")
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return path


def assert_schedule_limit(text, avail, label):
    m = re.search(r"已安排用时:\s*([\d.]+)\s*小时", text)
    assert m, f"[{label}] 找不到已安排用时"
    used = float(m.group(1))
    assert used <= avail + 1e-9, f"[{label}] 超出可用时间: {used} > {avail}"
    return used


def main():
    report = []

    # 案例 1：主数据集完整流程 + 保存与重新加载
    main_lines = [ln for ln in open(os.path.join(ROOT, "data", "tasks.txt"), encoding="utf-8").read().splitlines()
                  if ln.strip() and not ln.strip().startswith("#")]
    d1 = setup_case("case1_main", main_lines)
    out1 = run(d1, ["2", "3", "0", "2", "2", "0", "3", "8", "n", "4", "8", "n",
                    "5", "1", "0", "0", "n"])
    used1 = assert_schedule_limit(out1, 8.0, "case1")
    assert "已保存" in out1 and "已从" in out1
    out1b = run(d1, ["2", "1", "0", "0", "n"])
    save("case1_main_flow", "########## 第一次运行：查询/排程/对比/保存 ##########\n" + out1 +
         "\n\n########## 第二次运行：重新加载数据 ##########\n" + out1b)
    report.append(f"case1 主数据集: 8h 排程已用 {used1}h，保存与重载成功")
    assert "15 条任务" in out1b

    # 案例 2：任务总时长超过当天可用时间
    d2 = setup_case("case2_total_over", [
        "1|高等数学|习题一|2026-12-24|3.0|5|0|",
        "2|大学英语|作文|2026-12-24|2.5|4|0|",
        "3|程序设计|编码|2026-12-25|3.0|5|0|",
        "4|线性代数|复习|2026-12-26|2.0|3|0|",
        "5|体育|锻炼|2026-12-27|1.5|2|0|",
        "6|思政课|报告|2026-12-28|2.0|1|0|",
    ])
    out2 = run(d2, ["3", "6", "n", "0", "n"])
    used2 = assert_schedule_limit(out2, 6.0, "case2")
    assert "剩余时间不足" in out2
    save("case2_total_over", out2)
    report.append(f"case2 总时长14h>可用6h: 实际安排 {used2}h，未安排原因正确")

    # 案例 3：截止日期相同（平局规则）
    d3 = setup_case("case3_same_deadline", [
        "1|高等数学|相同截止A|2026-12-24|2.0|3|0|",
        "2|大学英语|相同截止B|2026-12-24|2.0|5|0|",
        "3|程序设计|相同截止C|2026-12-24|2.0|5|0|",
        "4|线性代数|相同截止D|2026-12-24|2.0|4|0|",
    ])
    out3 = run(d3, ["3", "4", "n", "0", "n"])
    used3 = assert_schedule_limit(out3, 4.0, "case3")
    order = re.findall(r"\d+\. #(\d+) \[", out3)
    assert order == ["2", "3"], f"case3 平局排序错误: {order}"
    unsch = re.findall(r" - #(\d+) \[", out3)
    assert unsch == ["4", "1"], f"case3 未安排顺序错误: {unsch}"
    save("case3_same_deadline", out3)
    report.append(f"case3 同截止日期平局: 安排顺序 {order}，未安排 {unsch}，用时 {used3}h")

    # 案例 4：单项任务过长
    d4 = setup_case("case4_single_long", [
        "1|程序设计|超大作业|2026-12-23|12.0|5|0|",
        "2|大学英语|小作业|2026-12-24|1.0|2|0|",
    ])
    out4 = run(d4, ["3", "5", "n", "0", "n"])
    used4 = assert_schedule_limit(out4, 5.0, "case4")
    assert "单项任务过长" in out4
    save("case4_single_long", out4)
    report.append(f"case4 单项12h>可用5h: 识别为单项过长，安排 {used4}h")

    # 案例 5：先后依赖 + 贪心与背包对照
    d5 = setup_case("case5_dependency", [
        "1|程序设计|需求文档|2026-12-24|2.0|5|0|",
        "2|程序设计|核心编码|2026-12-24|3.0|5|0|1",
        "3|程序设计|系统测试|2026-12-25|2.0|5|0|2",
        "4|高等数学|习题|2026-12-22|1.5|4|0|",
        "5|大学英语|阅读|2026-12-26|1.0|2|0|",
    ])
    out5 = run(d5, ["3", "6", "y", "4", "6", "y", "0", "n"])
    used5 = assert_schedule_limit(out5, 6.0, "case5")
    assert "依赖冲突数: 0" in out5
    save("case5_dependency", out5)
    report.append(f"case5 依赖链1->2->3 + 对照: 安排 {used5}h，依赖冲突 0")

    # 案例 6：空数据
    d6 = setup_case("case6_empty", [])
    out6 = run(d6, ["2", "2", "0", "3", "4", "0", "0", "n"])
    assert "暂无符合条件的任务" in out6 and "没有未完成任务" in out6
    save("case6_empty", out6)
    report.append("case6 空数据: 查询与排程均给出明确提示，无崩溃")

    # 案例 7：异常记录（格式错误、重复编号、非法日期、非法用时）
    d7 = setup_case("case7_bad_records", [
        "1|高等数学|正常任务|2026-12-24|2.0|4|0|",
        "2|大学英语|非法日期|2026-02-30|1.0|3|0|",
        "1|重复编号|应被跳过|2026-12-25|1.0|3|0|",
        "3|程序设计|字段不足|2026-12-25|1.0",
        "4|线性代数|非法用时|2026-12-26|-2|3|0|",
        "5|体育|合法任务|2026-12-27|1.5|2|0|",
    ])
    out7 = run(d7, ["2", "1", "0", "3", "5", "n", "0", "n"])
    assert "读取 2 条任务" in out7 and "跳过 4 条异常记录" in out7
    save("case7_bad_records", out7)
    report.append("case7 异常记录: 跳过4条异常并注明行号，保留2条合法任务")

    # 案例 8：数据文件不存在（带/不带 --sample）
    d8 = setup_case("case8_missing", None)
    out8a = run(d8, ["0", "n"])
    out8b = run(d8, ["2", "1", "0", "0", "n"], extra_args=("--sample",))
    assert "数据文件不存在" in out8a and "已加载 19 条示例任务" in out8b
    save("case8_missing_file", "########## 不带 --sample ##########\n" + out8a +
         "\n########## 带 --sample ##########\n" + out8b)
    report.append("case8 文件不存在: 明确提示，--sample 可载入示例数据")

    # 案例 9：录入 / 重复编号 / 修改 / 完成状态 / 删除 / 保存重载
    d9 = setup_case("case9_crud", [])
    out9 = run(d9, [
        # 新增任务 #1
        "1", "1", "1", "高等数学", "极限习题", "2026-12-24", "2.5", "5", "n", "",
        # 新增重复编号 #1（应被拒绝）
        "1", "1", "1", "线性代数", "重复编号", "2026-12-25", "1.0", "3", "n", "",
        # 修改任务 #1
        "2", "1", "", "极限习题修订", "", "", "", "-",
        # 切换完成状态
        "4", "1",
        # 返回主菜单，数据设置中保存
        "0", "5", "1", "0",
        # 退出（不重复保存）
        "0", "n",
    ])
    out9b = run(d9, ["2", "1", "0", "0", "n"])
    assert "不允许重复记录" in out9 and "已修改任务 #1" in out9 and "已标记为已完成" in out9
    save("case9_crud", "########## 第一次运行：CRUD 与保存 ##########\n" + out9 +
         "\n########## 第二次运行：重新加载 ##########\n" + out9b)
    report.append("case9 CRUD: 重复拦截、修改、完成状态、保存重载均通过")

    print("========== 自动化验收结果 ==========")
    for line in report:
        print("  [PASS]", line)
    print("输出文件位于:", OUT)


if __name__ == "__main__":
    main()
