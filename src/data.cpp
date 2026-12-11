// data.cpp - JSON loading, validation, save file, Bug Backlog scheduling.
#include "data.h"
#include "engine.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdio>
#include <fstream>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <cstdlib>
// In the browser the save lives in localStorage (when the page allows it).
EM_JS(void, WebSavePut, (const char* s), { try { localStorage.setItem('novidia-save', UTF8ToString(s)); } catch (e) {} });
EM_JS(char*, WebSaveGet, (), {
  var v = null; try { v = localStorage.getItem('novidia-save'); } catch (e) {}
  if (!v) return 0;
  var n = lengthBytesUTF8(v) + 1; var p = _malloc(n); stringToUTF8(v, p, n); return p;
});
#endif

using json = nlohmann::json;
DB db;
Save save;

#ifndef NOVIDIA_SOURCE_DIR
#define NOVIDIA_SOURCE_DIR "."
#endif

static std::string S(const json& j, const char* key, const std::string& def = "") {
  if (!j.is_object() || !j.contains(key) || !j[key].is_string()) return def;
  return Ascii(j[key].get<std::string>());
}
static std::vector<std::string> SL(const json& j, const char* key) {
  std::vector<std::string> out;
  if (j.is_object() && j.contains(key) && j[key].is_array())
    for (auto& e : j[key]) if (e.is_string()) out.push_back(Ascii(e.get<std::string>()));
  return out;
}
static bool ReadJson(const std::string& path, json& out, bool required) {
  std::ifstream f(path);
  if (!f) { if (required) db.error = "Could not open " + path; return false; }
  try { out = json::parse(f, nullptr, true, true); }
  catch (std::exception& e) { db.error = "JSON error in " + path + ":\n" + e.what(); return false; }
  return true;
}
static std::string FindRoot() {
  std::vector<std::string> c;
  std::string wd = GetWorkingDirectory(), ad = GetApplicationDirectory();
  c.push_back(wd); c.push_back(ad); c.push_back(ad + ".."); c.push_back(ad + "../..");
  c.push_back(ad + "../../.."); c.push_back(wd + "/.."); c.push_back(NOVIDIA_SOURCE_DIR);
  for (auto& r : c) if (FileExists((r + "/data/questions.json").c_str())) return r;
  return "";
}

const LevelDef* DB::Level(int id) const { for (auto& l : levels) if (l.id == id) return &l; return nullptr; }
const Question* DB::Find(const std::string& id) const { for (auto& q : questions) if (q.id == id) return &q; return nullptr; }
std::vector<const Question*> DB::ForLevel(int level) const {
  std::vector<const Question*> v; for (auto& q : questions) if (q.level == level) v.push_back(&q); return v;
}
std::string DB::MiniTitle(const std::string& id) const {
  auto it = sorts.find(id); if (it != sorts.end()) return it->second.title;
  if (id == "fitts") return "Fitts Range";
  if (id == "hick") return "Hick Reaction";
  if (id == "deadline") return "Deadline Dash";
  if (id == "bughunt") return "Heuristic Bug Hunt";
  if (id == "memory") return "Memory Lab";
  if (id == "perception") return "Perception Lab";
  if (id == "contrast") return "Contrast Lab";
  if (id == "slips") return "Slip Test";
  if (id == "darkhunt") return "Dark Pattern Spotter";
  return id;
}

bool LoadAll() {
  db = DB();
  db.root = FindRoot();
  if (db.root.empty()) { db.error = "Could not find data/questions.json.\nRun the game from the project folder (the one that contains data/)."; return false; }
  json jq, js, jm, jc, ja;
  if (!ReadJson(db.root + "/data/questions.json", jq, true)) return false;
  if (!ReadJson(db.root + "/data/story.json", js, true)) return false;
  try {
    for (auto& e : jq) {
      Question q; q.id = S(e, "id"); q.lecture = S(e, "lecture"); q.prompt = S(e, "prompt"); q.explanation = S(e, "explanation");
      q.source = S(e, "source"); q.level = e.value("level", 0); q.options = SL(e, "options"); q.answer = e.value("answer", 0);
      q.uncertain = e.value("uncertain", false); q.shuffle = e.value("shuffle", true);
      if (q.id.empty()) q.id = "Q" + std::to_string(db.questions.size() + 1);
      if (q.options.size() < 2 || q.answer < 0 || q.answer >= (int)q.options.size()) { db.error = "questions.json: question " + q.id + " has a bad options/answer field."; return false; }
      db.questions.push_back(q);
    }
    db.interruptions = SL(js, "interruptions");
    for (auto& e : js["levels"]) {
      LevelDef l; l.id = e.value("id", 0); l.hour = S(e, "hour"); l.name = S(e, "name"); l.room = S(e, "room"); l.lectures = S(e, "lectures");
      l.topic = S(e, "topic"); l.doubleXp = e.value("doubleXp", false); l.minigames = SL(e, "minigames");
      if (e.contains("boss")) { auto& b = e["boss"]; l.bossName = S(b, "name"); l.bossStyle = S(b, "style"); l.bossTagline = S(b, "tagline"); l.taunts = SL(b, "taunts"); }
      for (const char* key : {"intro", "outro"}) if (e.contains(key)) for (auto& ln : e[key]) { Line x{S(ln, "who", "jensen"), S(ln, "text")}; (std::string(key) == "intro" ? l.intro : l.outro).push_back(x); }
      if (e.contains("npcs")) for (auto& n : e["npcs"]) {
        NpcDef d; d.id = S(n, "id"); d.name = S(n, "name"); d.role = S(n, "role"); d.look = S(n, "look", d.id); d.x = n.value("x", 400.0f); d.y = n.value("y", 400.0f); d.lines = SL(n, "lines");
        l.npcs.push_back(d);
      }
      db.levels.push_back(l);
    }
    if (ReadJson(db.root + "/data/minigames.json", jm, false)) {
      if (jm.contains("sorts")) for (auto& e : jm["sorts"]) {
        SortRound r; r.id = S(e, "id"); r.title = S(e, "title"); r.intro = S(e, "intro"); r.layout = S(e, "layout", "row"); r.bins = SL(e, "bins"); r.maxItems = e.value("maxItems", 12); r.keyStart = e.value("keyStart", 1);
        for (auto& it : e["items"]) { SortItem si; si.text = S(it, "text"); si.why = S(it, "why"); si.bin = it.value("bin", 0); if (si.bin < 0 || si.bin >= (int)r.bins.size()) { db.error = "minigames.json: bad bin in sort '" + r.id + "'"; return false; } r.items.push_back(si); }
        db.sortOrder.push_back(r.id); db.sorts[r.id] = r;
      }
      if (jm.contains("deadlines")) for (auto& e : jm["deadlines"]) {
        DeadlineCase d; d.button = S(e, "button"); d.story = S(e, "story"); d.answer = S(e, "answer"); d.why = S(e, "why");
        d.ack = e.value("ack", 0.0f); d.busy = e.value("busy", -1.0f); d.done = e.value("done", 1.0f); d.hold = e.value("hold", 0.0f);
        db.deadlines.push_back(d);
      }
      db.heuristics = SL(jm, "heuristics");
      if (jm.contains("bughunt")) for (auto& e : jm["bughunt"]) {
        BugProblem b; b.id = S(e, "id"); b.spot = S(e, "spot"); b.title = S(e, "title"); b.detail = S(e, "detail"); b.reason = S(e, "reason"); b.fix = S(e, "fix");
        b.severity = e.value("severity", 0); b.estimate = e.value("estimate", false);
        b.freq = e.value("frequency", false); b.impact = e.value("impact", false); b.persist = e.value("persistence", false);
        if (e.contains("heuristics")) for (auto& h : e["heuristics"]) b.heuristics.push_back(h.get<int>());
        db.bugs.push_back(b);
      }
      if (jm.contains("texts") && jm["texts"].is_object()) for (auto it = jm["texts"].begin(); it != jm["texts"].end(); ++it) db.texts[it.key()] = SL(jm["texts"], it.key().c_str());
    } else if (!db.error.empty()) return false;
    if (ReadJson(db.root + "/data/cram.json", jc, false)) {
      for (auto& e : jc) { CramSection c; c.title = S(e, "title"); c.lecture = S(e, "lecture"); c.facts = SL(e, "facts"); db.cram.push_back(c); }
    } else if (!db.error.empty()) return false;
    if (ReadJson(db.root + "/data/short_answers.json", ja, false)) {
      for (auto& e : ja) { ShortAnswer a; a.id = S(e, "id"); a.lecture = S(e, "lecture"); a.title = S(e, "title"); a.prompt = S(e, "prompt"); a.note = S(e, "note"); a.model = SL(e, "model"); db.shortAnswers.push_back(a); }
    } else if (!db.error.empty()) return false;
  } catch (std::exception& e) { db.error = std::string("Problem reading the data files:\n") + e.what(); return false; }
  if (db.levels.empty()) { db.error = "story.json has no levels."; return false; }
  return true;
}

int ValidateAndReport() {
  int problems = 0; std::map<int, int> per, unc; std::set<std::string> ids;
  for (auto& q : db.questions) {
    per[q.level]++; if (q.uncertain) unc[q.level]++;
    if (!ids.insert(q.id).second) { printf("DUPLICATE id %s\n", q.id.c_str()); problems++; }
    if (q.prompt.empty() || q.explanation.empty()) { printf("EMPTY prompt/explanation in %s\n", q.id.c_str()); problems++; }
    if (!db.Level(q.level)) { printf("UNKNOWN level %d in %s\n", q.level, q.id.c_str()); problems++; }
  }
  printf("Questions per lesson (total %d):\n", (int)db.questions.size());
  for (auto& l : db.levels) {
    if (l.id == 12) continue;
    printf("  Level %2d  %-5s %-24s %-7s %3d questions%s\n", l.id, l.hour.c_str(), l.name.c_str(), l.lectures.c_str(), per[l.id], unc[l.id] ? Fmt("  (%d uncertain)", unc[l.id]).c_str() : "");
    if (per[l.id] < 10) { printf("    ^ fewer than 10 questions\n"); problems++; }
    for (auto& m : l.minigames) if (!db.sorts.count(m) && m != "fitts" && m != "hick" && m != "deadline" && m != "bughunt" && m != "memory" && m != "perception" && m != "contrast" && m != "slips" && m != "darkhunt") { printf("    ^ unknown mini-game '%s'\n", m.c_str()); problems++; }
  }
  printf("Sorting rounds: %d, deadline cases: %d, bug-hunt problems: %d, short answers: %d, cram sections: %d\n",
         (int)db.sorts.size(), (int)db.deadlines.size(), (int)db.bugs.size(), (int)db.shortAnswers.size(), (int)db.cram.size());
  printf(problems ? "%d problem(s) found.\n" : "All data files OK.\n", problems);
  return problems;
}

// ---------------------------------------------------------------- save file --
static std::string SavePath() { return (db.root.empty() ? std::string(".") : db.root) + "/save.json"; }
void Save::Reset() { float v = volume; bool h = hum; *this = Save(); volume = v; hum = h; Store(); }
void Save::Load() {
#ifdef __EMSCRIPTEN__
  char* web = WebSaveGet(); if (!web) return;
  std::string f(web); free(web);
#else
  std::ifstream f(SavePath()); if (!f) return;
#endif
  try {
    json j = json::parse(f);
    session = j.value("session", 0); xp = j.value("xp", 0L);
    if (j.contains("stars")) for (auto it = j["stars"].begin(); it != j["stars"].end(); ++it) stars[atoi(it.key().c_str())] = it.value().get<int>();
    if (j.contains("best")) for (auto it = j["best"].begin(); it != j["best"].end(); ++it) best[atoi(it.key().c_str())] = it.value().get<int>();
    if (j.contains("talked")) for (auto it = j["talked"].begin(); it != j["talked"].end(); ++it) talked[atoi(it.key().c_str())] = it.value().get<int>();
    if (j.contains("questions")) for (auto it = j["questions"].begin(); it != j["questions"].end(); ++it) { QStat s; s.seen = it.value().at(0).get<int>(); s.right = it.value().at(1).get<int>(); q[it.key()] = s; }
    if (j.contains("backlog")) for (auto it = j["backlog"].begin(); it != j["backlog"].end(); ++it) { BacklogItem b; b.due = it.value().value("due", 0); b.rights = it.value().value("rights", 0); b.misses = it.value().value("misses", 1); backlog[it.key()] = b; }
    if (j.contains("minigames")) for (auto it = j["minigames"].begin(); it != j["minigames"].end(); ++it) mini[it.key()] = it.value().get<float>();
    if (j.contains("overtime")) { overtimeBestStreak = j["overtime"].value("bestStreak", 0); overtimeBestScore = j["overtime"].value("bestScore", 0); }
    if (j.contains("exam")) { examBest = j["exam"].value("best", -1); examRuns = j["exam"].value("runs", 0); examBestShort = j["exam"].value("bestShort", -1); }
    if (j.contains("settings")) { volume = j["settings"].value("volume", 0.8f); hum = j["settings"].value("hum", true); }
  } catch (std::exception&) { /* a corrupt save should never stop you studying; start fresh */ }
}
void Save::Store() {
  if (db.root.empty()) return;
  json j; j["version"] = 1; j["session"] = session; j["xp"] = xp;
  j["stars"] = json::object(); for (auto& kv : stars) j["stars"][std::to_string(kv.first)] = kv.second;
  j["best"] = json::object(); for (auto& kv : best) j["best"][std::to_string(kv.first)] = kv.second;
  j["talked"] = json::object(); for (auto& kv : talked) j["talked"][std::to_string(kv.first)] = kv.second;
  j["questions"] = json::object(); for (auto& kv : q) j["questions"][kv.first] = {kv.second.seen, kv.second.right};
  j["backlog"] = json::object(); for (auto& kv : backlog) j["backlog"][kv.first] = {{"due", kv.second.due}, {"rights", kv.second.rights}, {"misses", kv.second.misses}};
  j["minigames"] = json::object(); for (auto& kv : mini) j["minigames"][kv.first] = kv.second;
  j["overtime"] = {{"bestStreak", overtimeBestStreak}, {"bestScore", overtimeBestScore}};
  j["exam"] = {{"best", examBest}, {"runs", examRuns}, {"bestShort", examBestShort}};
  j["settings"] = {{"volume", volume}, {"hum", hum}};
#ifdef __EMSCRIPTEN__
  WebSavePut(j.dump().c_str());
#else
  std::ofstream f(SavePath()); if (f) f << j.dump(1);
#endif
}

// -------------------------------------------------------------- Bug Backlog --
// A "session" is one quiz round (a Design Review, an Overtime shift, a backlog
// squash or a mock exam). A missed question comes back in the next session;
// once answered right it comes back again two sessions later; answered right a
// second time, the bug is closed. Missing it again resets the count.
int BeginSession() { save.session++; save.Store(); return save.session; }
void RecordAnswer(const Question& q, bool correct) {
  QStat& s = save.q[q.id]; s.seen++; if (correct) s.right++;
  auto it = save.backlog.find(q.id);
  if (!correct) {
    if (it == save.backlog.end()) save.backlog[q.id] = BacklogItem{save.session + 1, 0, 1};
    else { it->second.due = save.session + 1; it->second.rights = 0; it->second.misses++; }
  } else if (it != save.backlog.end() && it->second.due <= save.session) {
    it->second.rights++;
    if (it->second.rights >= 2) save.backlog.erase(it); else it->second.due = save.session + 2;
  }
  save.Store();
}
std::vector<const Question*> DueBacklog() {
  std::vector<const Question*> v;
  for (auto& kv : save.backlog) if (kv.second.due <= save.session) if (auto* q = db.Find(kv.first)) v.push_back(q);
  Shuffle(v); return v;
}
int BacklogSize() { int n = 0; for (auto& kv : save.backlog) if (db.Find(kv.first)) n++; return n; }
std::vector<const Question*> PickForLevel(int level, int n) {
  auto v = db.ForLevel(level); Shuffle(v);
  std::stable_sort(v.begin(), v.end(), [](const Question* a, const Question* b) {
    auto ia = save.q.find(a->id), ib = save.q.find(b->id);
    int sa = ia == save.q.end() ? 0 : ia->second.seen, sb = ib == save.q.end() ? 0 : ib->second.seen;
    return sa < sb;
  });
  if ((int)v.size() > n) v.resize(n);
  Shuffle(v); return v;
}
const char* RankTitle(long xp) {
  if (xp >= 60000) return "Person the Jacket Nods At";
  if (xp >= 40000) return "Keynote Opening Act";
  if (xp >= 25000) return "Senior Intern (has a chair)";
  if (xp >= 14000) return "Intern II (badge opens two fridges)";
  if (xp >= 6000) return "Intern (the jacket knows your name)";
  if (xp >= 1500) return "Junior Intern";
  return "Day-One Intern";
}
int TotalStars() { int n = 0; for (auto& kv : save.stars) n += kv.second; return n; }
