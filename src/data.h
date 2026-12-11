// data.h - content loaded from data/*.json, plus the save file and Bug Backlog.
#pragma once
#include <map>
#include <set>
#include <string>
#include <vector>

struct Question {
  std::string id, lecture, prompt, explanation, source;
  int level = 0;
  std::vector<std::string> options;
  int answer = 0;
  bool uncertain = false, shuffle = true;
};
struct ShortAnswer { std::string id, lecture, title, prompt, note; std::vector<std::string> model; };
struct Line { std::string who, text; };
struct NpcDef { std::string id, name, role, look; float x = 0, y = 0; std::vector<std::string> lines; };
struct LevelDef {
  int id = 0; std::string hour, name, room, lectures, topic; bool doubleXp = false;
  std::string bossName, bossStyle, bossTagline; std::vector<std::string> taunts;
  std::vector<std::string> minigames; std::vector<Line> intro, outro; std::vector<NpcDef> npcs;
};
struct SortItem { std::string text, why; int bin = 0; };
struct SortRound { std::string id, title, intro, layout; std::vector<std::string> bins; std::vector<SortItem> items; int maxItems = 12; int keyStart = 1; };   // keyStart: number on the first bin's key (0 when the bins are a 0-based scale)
struct DeadlineCase { std::string button, story, answer, why; float ack = 0, busy = -1, done = 1, hold = 0; };
struct BugProblem {
  std::string id, spot, title, detail, reason, fix; std::vector<int> heuristics; int severity = 0; bool estimate = false;
  bool freq = false, impact = false, persist = false;
};
struct CramSection { std::string title, lecture; std::vector<std::string> facts; };
struct MiniInfo { std::string id, title, lecture, blurb; };

struct DB {
  std::string root, error;
  std::vector<Question> questions; std::vector<LevelDef> levels; std::vector<ShortAnswer> shortAnswers;
  std::map<std::string, SortRound> sorts; std::vector<std::string> sortOrder;
  std::vector<DeadlineCase> deadlines; std::vector<BugProblem> bugs; std::vector<std::string> heuristics;
  std::vector<CramSection> cram; std::vector<std::string> interruptions;
  std::map<std::string, std::vector<std::string>> texts;   // misc mini-game copy, keyed by id
  const LevelDef* Level(int id) const;
  const Question* Find(const std::string& id) const;
  std::vector<const Question*> ForLevel(int level) const;
  std::string MiniTitle(const std::string& id) const;
};
extern DB db;
bool LoadAll();            // false -> db.error says why
int ValidateAndReport();   // prints counts per lesson; returns number of problems

struct QStat { int seen = 0, right = 0; };
struct BacklogItem { int due = 0, rights = 0, misses = 1; };
struct Save {
  int session = 0; long xp = 0;
  std::map<int, int> stars, best;
  std::map<std::string, QStat> q;
  std::map<std::string, BacklogItem> backlog;
  std::map<std::string, float> mini;        // best score per mini-game id (0..100)
  std::map<int, int> talked;                // bitmask of NPCs talked to, per level
  int overtimeBestStreak = 0, overtimeBestScore = 0;
  int examBest = -1, examRuns = 0, examBestShort = -1;
  float volume = 0.8f; bool hum = true;
  void Load(); void Store(); void Reset();
};
extern Save save;

int BeginSession();                                   // call at the start of every quiz round
void RecordAnswer(const Question& q, bool correct);   // stats + Bug Backlog spaced repetition
std::vector<const Question*> DueBacklog();            // backlog items due this session
int BacklogSize();
std::vector<const Question*> PickForLevel(int level, int n);   // least-seen first
const char* RankTitle(long xp);
int TotalStars();
