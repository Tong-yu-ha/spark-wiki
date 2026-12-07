const fs = require("fs");
const dir = __dirname + "/courses-src";
const files = fs.readdirSync(dir).filter(f => f.endsWith(".html"));
console.log("已落盘文件数:", files.length);
for (const f of files.sort()) {
  const s = fs.readFileSync(dir + "/" + f, "utf8");
  const h2 = (s.match(/<h2>[^<]+<\/h2>/g) || []).length;
  const hasMain = s.includes("<main");
  const hasBody = s.includes("<body");
  const checks = ["textbook", "formula", "hw-box", "video-box", "warn", "project-box"];
  const miss = checks.filter(c => !s.includes('class="' + c + '"'));
  console.log(`${f} | 字符:${s.length} | H2:${h2} | 框架标签:${hasMain || hasBody} | 缺模块:${miss.length ? miss.join(",") : "无"}`);
}
