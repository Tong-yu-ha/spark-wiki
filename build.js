/* 构建脚本：从 courses-src 读取 19 门课扩写后的完整正文，生成 data.js
   运行：node build.js
*/
const fs = require("fs");
const path = require("path");

const SRC = __dirname + "/courses-src";
const OUT_DIR = __dirname;
// 正文样式已随仓库提供（content.css），无需再从外部项目提取
const STYLE_SRC = null;

const COURSES = [
  ["01-工程力学.html", "01", "工程力学", "basic"],
  ["02-电路分析.html", "02", "电路分析", "basic"],
  ["03-模拟电子技术.html", "03", "模拟电子技术", "basic"],
  ["04-数字电子技术.html", "04", "数字电子技术", "basic"],
  ["05-机械制图与CAD.html", "05", "机械制图与 CAD", "mech"],
  ["06-机械设计基础.html", "06", "机械设计基础", "mech"],
  ["07-机械制造技术.html", "07", "机械制造技术", "mech"],
  ["08-机械精度设计.html", "08", "机械精度设计", "mech"],
  ["09-电机与拖动.html", "09", "电机与拖动", "elec"],
  ["10-传感器与检测.html", "10", "传感器与检测", "elec"],
  ["11-液压气压传动.html", "11", "液压气压传动", "elec"],
  ["12-PLC应用技术.html", "12", "PLC 应用技术", "ctrl"],
  ["13-电气控制技术.html", "13", "电气控制技术", "ctrl"],
  ["14-机电一体化系统.html", "14", "机电一体化系统", "ctrl"],
  ["15-数控技术.html", "15", "数控技术", "ctrl"],
  ["16-机器人技术.html", "16", "机器人技术", "ctrl"],
  ["17-C语言与单片机.html", "17", "C 语言与单片机", "basic"],
  ["18-机器视觉.html", "18", "机器视觉", "proj"],
  ["19-组态与HMI.html", "19", "组态与 HMI", "proj"],
];

const CATEGORIES = [
  { id: "basic", name: "基础", icon: "📐", desc: "工程力学、电路、模拟/数字电子、C 语言与单片机——机电的底层地基", color: "#2563eb" },
  { id: "mech", name: "机械", icon: "⚙️", desc: "机械制图、设计基础、制造技术、精度设计——机构与零件的工程语言", color: "#059669" },
  { id: "elec", name: "驱动检测", icon: "🔋", desc: "电机与拖动、传感器与检测、液压气压传动——动力与感知的入口", color: "#db2777" },
  { id: "ctrl", name: "控制", icon: "🎛️", desc: "PLC、电气控制、机电一体化、数控、机器人——系统的指挥中枢", color: "#d97706" },
  { id: "proj", name: "综合", icon: "🤖", desc: "机器视觉、组态与 HMI——把各门知识汇成完整项目的集成层", color: "#7c3aed" },
];

const TAG_MAP = { basic: "基础", mech: "机械", elec: "驱动", ctrl: "控制", proj: "综合" };

function extractMain(html) {
  const m = html.match(/<main[^>]*>([\s\S]*?)<\/main>/i);
  return m ? m[1].trim() : "";
}

function clean(html) {
  return html.replace(/\n{3,}/g, "\n\n").trim();
}

const docs = {};
let idx = 0;
for (const [file, num, title, cat] of COURSES) {
  idx++;
  const id = "d" + idx;
  const raw = fs.readFileSync(path.join(SRC, file), "utf8");
  let main = extractMain(raw);
  if (!main) main = raw;
  main = clean(main);

  const tb = main.match(/<div class="textbook">([\s\S]*?)<\/div>/i);
  const textbook = tb ? ((tb[1].match(/<b>([^<]+)<\/b>/) || [, "完整教科书级解析"])[1]) : "完整教科书级解析";
  const dp = main.match(/<span class="depth">([^<]*)<\/span>/i);
  const depth = dp ? dp[1].trim() : "";
  const sub = `${textbook} · ${depth || "完整解析"}`;

  docs[id] = { cat, num, title, tag: TAG_MAP[cat], sub, html: main };
  console.log(`[${idx}/19] ${id} ${num} ${title} -> ${main.length} 字符`);
}

const dataJs =
  "/* 机电知识库 · 教科书级数据（由 build.js 从 courses-src 生成，19 门课完整正文） */\n" +
  "const CATEGORIES = " + JSON.stringify(CATEGORIES, null, 2) + ";\n\n" +
  "const DOCS = " + JSON.stringify(docs, null, 2) + ";\n";

fs.writeFileSync(path.join(OUT_DIR, "data.js"), dataJs, "utf8");
console.log("\ndata.js 已生成，字节:", Buffer.byteLength(dataJs, "utf8"));

// 生成 content.css（如不存在且有外部样式源则提取）
const contentCssPath = path.join(OUT_DIR, "content.css");
if (!fs.existsSync(contentCssPath) && STYLE_SRC) {
  const css = fs.readFileSync(STYLE_SRC, "utf8");
  const targets = ["course-head", "depth", "textbook", "formula", "hw-box", "ans", "video-box", "v", "kw", "project-box", "pill", "warn", "h2", "h3"];
  const re = new RegExp("(\\.(?:" + targets.join("|") + ")\\b[^{]*\\{[^}]*\\})", "g");
  const rules = css.match(re) || [];
  const seen = new Set();
  const uniq = [];
  for (const r of rules) {
    const key = r.slice(0, 40);
    if (!seen.has(key)) { seen.add(key); uniq.push(r); }
  }
  fs.writeFileSync(contentCssPath, "/* 正文内容样式 */\n" + uniq.join("\n") + "\n", "utf8");
  console.log("content.css 已生成，规则数:", uniq.length);
}

console.log("构建完成。");
