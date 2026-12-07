const fs = require("fs");
const vm = require("vm");
const dir = __dirname;
const code = fs.readFileSync(dir + "/data.js", "utf8");
const fn = new Function(code + "\nreturn { CATEGORIES, DOCS };");
const { CATEGORIES, DOCS } = fn();
const cats = CATEGORIES;
const docs = DOCS;
console.log("分类数:", cats.length, "| 篇目数:", Object.keys(docs).length);

const keys = ["教材依据", "理论精讲", "典型例题", "课后作业", "视频资源", "易错"];
let ok = 0;
const bad = [];
for (const [id, d] of Object.entries(docs)) {
  const missing = keys.filter(k => !d.html.includes(k));
  if (missing.length === 0) ok++;
  else bad.push(id + " " + d.title + " 缺: " + missing.join(","));
}
console.log("九模块完整:", ok + "/19");
if (bad.length) console.log("缺失明细:\n" + bad.join("\n"));

const css = fs.readFileSync(dir + "/content.css", "utf8");
console.log("content.css 覆盖: textbook=" + css.includes(".textbook") + " formula=" + css.includes(".formula") + " hw-box=" + css.includes(".hw-box") + " video-box=" + css.includes(".video-box") + " project-box=" + css.includes(".project-box"));

// 抽查 d1 正文首尾
const d1 = docs.d1;
console.log("\nd1 标题:", d1.num, d1.title, "| sub:", d1.sub);
console.log("d1 正文前 120 字:", d1.html.slice(0, 120).replace(/\s+/g, " "));
console.log("d1 正文后 120 字:", d1.html.slice(-120).replace(/\s+/g, " "));
