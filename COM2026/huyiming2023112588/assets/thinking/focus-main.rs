//! focus —— 终端专注计时器 + 学习台账
//!
//! 为同班同学做的工具，设计过程见 docs/design-thinking.md。
//! 只用 Rust 标准库，不联网、不装依赖、不弹广告。
//!
//! 用法：
//!   focus start            默认 25 分钟专注
//!   focus start 45 刷题     自定义时长 + 任务名
//!   focus stats            看最近 7 天的专注时长
//!   focus help             帮助

use std::collections::BTreeMap;
use std::env;
use std::fs::{self, OpenOptions};
use std::io::{self, Write};
use std::path::PathBuf;
use std::thread::sleep;
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

const DEFAULT_MINUTES: u64 = 25;
const BAR_WIDTH: usize = 24;

fn usage() {
    println!(
        r#"focus —— 终端专注计时器

用法:
  focus start [分钟] [任务名]   开始一次专注，默认 25 分钟
  focus stats                   查看最近 7 天专注记录
  focus where                   显示记录文件位置
  focus help                    显示本帮助

例子:
  focus start
  focus start 45 刷剑指Offer
  focus stats

说明:
  · 倒计时结束会自动记一笔到本地文件，不联网。
  · 中途按 Ctrl+C 退出，这次不计入记录（算你放弃）。
  · 记录文件是纯文本，可以直接用记事本打开或备份。"#
    );
}

fn main() {
    let args: Vec<String> = env::args().skip(1).collect();
    if args.is_empty() {
        usage();
        return;
    }

    match args[0].as_str() {
        "start" | "s" => {
            let minutes = args
                .get(1)
                .and_then(|v| v.parse::<u64>().ok())
                .unwrap_or(DEFAULT_MINUTES);
            let task = if args.len() > 2 {
                args[2..].join(" ")
            } else {
                "专注".to_string()
            };
            start(minutes, &task);
        }
        "stats" | "stat" | "st" => stats(),
        "where" => println!("{}", log_path().display()),
        "help" | "-h" | "--help" => usage(),
        other => {
            eprintln!("未知命令：{}\n", other);
            usage();
        }
    }
}

// ---------- 核心：倒计时 ----------
fn start(minutes: u64, task: &str) {
    if minutes == 0 || minutes > 240 {
        eprintln!("时长请填 1–240 分钟。");
        return;
    }
    let total = minutes * 60;
    let begin = Instant::now();

    println!("任务：{}　时长：{} 分钟　Ctrl+C 可中止", task, minutes);
    loop {
        let elapsed = begin.elapsed().as_secs();
        if elapsed >= total {
            break;
        }
        let left = total - elapsed;
        let done = elapsed as f64 / total as f64;
        print!(
            "\r[{}] 剩余 {:02}:{:02}",
            progress_bar(done),
            left / 60,
            left % 60
        );
        io::stdout().flush().ok();
        sleep(Duration::from_millis(200));
    }
    print!("\r[{}] 剩余 00:00\n", progress_bar(1.0));

    match append_record(minutes, task) {
        Ok(()) => {
            println!("完成一次 {} 分钟专注：{}", minutes, task);
            if let Some(total_today) = today_total() {
                println!("今天累计专注 {} 分钟。", total_today);
            }
        }
        Err(e) => eprintln!("记录写入失败：{}", e),
    }
}

fn progress_bar(ratio: f64) -> String {
    let filled = ((ratio.clamp(0.0, 1.0)) * BAR_WIDTH as f64).round() as usize;
    let mut s = String::with_capacity(BAR_WIDTH);
    for i in 0..BAR_WIDTH {
        s.push(if i < filled { '#' } else { '-' });
    }
    s
}

// ---------- 记录读写 ----------
fn log_path() -> PathBuf {
    let home = env::var("USERPROFILE")
        .or_else(|_| env::var("HOME"))
        .unwrap_or_else(|_| ".".to_string());
    PathBuf::from(home).join(".focus-log.tsv")
}

fn append_record(minutes: u64, task: &str) -> io::Result<()> {
    let path = log_path();
    let mut f = OpenOptions::new().create(true).append(true).open(path)?;
    writeln!(f, "{}\t{}\t{}", today_key(), minutes, task.replace('\t', " "))
}

/// 读取全部记录，返回 (日期, 总分钟数, 条目数)
fn read_records() -> Vec<(String, u64, u32)> {
    let path = log_path();
    let content = fs::read_to_string(path).unwrap_or_default();
    let mut map: BTreeMap<String, (u64, u32)> = BTreeMap::new();
    for line in content.lines() {
        let mut it = line.split('\t');
        let date = match it.next() {
            Some(d) if !d.is_empty() => d,
            _ => continue,
        };
        let minutes: u64 = match it.next().and_then(|v| v.parse().ok()) {
            Some(m) => m,
            None => continue,
        };
        let e = map.entry(date.to_string()).or_insert((0, 0));
        e.0 += minutes;
        e.1 += 1;
    }
    map.into_iter().map(|(d, (m, n))| (d, m, n)).collect()
}

fn today_total() -> Option<u64> {
    let today = today_key();
    read_records()
        .into_iter()
        .find(|(d, _, _)| *d == today)
        .map(|(_, m, _)| m)
}

// ---------- 统计 ----------
fn stats() {
    let records = read_records();
    if records.is_empty() {
        println!("还没有记录。先跑一次：focus start 25 看书");
        return;
    }
    println!("最近 7 天专注记录");
    println!("{:-<44}", "");
    let tail: Vec<_> = records.iter().rev().take(7).rev().collect();
    let max = tail.iter().map(|(_, m, _)| *m).max().unwrap_or(1).max(1);
    for (date, minutes, count) in tail {
        let w = (*minutes as f64 / max as f64 * 20.0).round() as usize;
        println!(
            "{}  {:>4} 分钟  {}次  {}",
            date,
            minutes,
            count,
            "#".repeat(w.max(1))
        );
    }
    println!("{:-<44}", "");
    let total: u64 = records.iter().map(|(_, m, _)| *m).sum();
    let days = records.len();
    let today = today_total().unwrap_or(0);
    println!("今天 {} 分钟　累计 {} 分钟　共 {} 天", today, total, days);
    println!(
        "平均每天 {} 分钟",
        if days > 0 { total / days as u64 } else { 0 }
    );
}

// ---------- 日期（不引第三方库，自己算） ----------
fn today_key() -> String {
    let secs = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0);
    // 东八区
    let days = (secs + 8 * 3600) / 86400;
    let (y, m, d) = civil_from_days(days);
    format!("{:04}-{:02}-{:02}", y, m, d)
}

/// 把「1970-01-01 起的天数」转成公历年月日（Howard Hinnant 算法）
fn civil_from_days(z: i64) -> (i64, u32, u32) {
    let z = z + 719_468;
    let era = if z >= 0 { z } else { z - 146_096 } / 146_097;
    let doe = z - era * 146_097; // [0, 146096]
    let yoe = (doe - doe / 1_460 + doe / 36_524 - doe / 146_096) / 365; // [0, 399]
    let y = yoe + era * 400;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100); // [0, 365]
    let mp = (5 * doy + 2) / 153; // [0, 11]
    let d = (doy - (153 * mp + 2) / 5 + 1) as u32;
    let m = if mp < 10 { mp + 3 } else { mp - 9 } as u32;
    (if m <= 2 { y + 1 } else { y }, m, d)
}
